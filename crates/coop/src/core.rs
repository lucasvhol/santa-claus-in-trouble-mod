//! The co-op session: handshake, presence, level follow, shared elements, the lives pool and the
//! shared level end. One `Core` per game; the proxy calls it from the game thread once a frame.
//!
//! Rules (docs/COOP.md):
//! - The inviter leads. The partner's game starts the leader's level when the partner is in the menus.
//! - A present / checkpoint / creature / extra life one player takes is taken for both. A partner's
//!   checkpoint moves my respawn point only if it is further along the route than mine.
//! - Lives are one pool held by the leader: the partner reports changes, the leader sends the count.
//!   Nobody is set below 1 by the pool (the game itself decides game over for whoever dies on 1).
//! - Whoever reaches the exit first pulls the other to it, so both games finish the level themselves.

use std::collections::VecDeque;

use crate::herd::Herd;
use crate::interp::{At, Sample, SeqFilter, Trail};
use crate::progress::{moves_respawn, Level};
use crate::proto::{self, Body, ElemKind, Message, Piece, Tell, Walk, Where, Why};
use crate::team::Team;
use crate::together::Together;

/// No word from the partner this long: gone.
pub const TIMEOUT: f64 = 12.0;
/// The partner is drawn this far in the past (smooth between samples).
pub const DRAW_DELAY: f64 = 0.12;
pub const PRESENCE_EVERY: f64 = 0.05;
/// Joining an invite nobody answers stops after this long (an invite itself waits).
pub const JOIN_GIVE_UP: f64 = 30.0;
/// The loopback partner's Steam id.
pub const ECHO_ID: u64 = 1;
/// Episode 6 holds the Random / Hard chapters.
pub const SPECIAL_EPISODE: i16 = 6;

/// What the proxy read from the game this frame.
#[derive(Clone, Debug, Default)]
pub struct FrameIn {
    pub now: f64,
    pub my_id: u64,
    pub at: Where,
    pub in_level: bool,
    /// In the game's own menus (where the partner may be sent into the leader's level).
    pub in_menus: bool,
    pub feet: [f32; 3],
    pub yaw: f32,
    pub airborne: bool,
    /// The session's lives now (-1: unknown).
    pub lives: i32,
    /// Santa stands in a level exit, and where it is.
    pub at_exit: bool,
    pub exit_pos: [f32; 3],
    /// v18: the level's exit nearest to Santa, near or not (None: not known).
    pub gate: Option<[f32; 3]>,
    /// v18: the game's own death is running.
    pub dying: bool,
    pub jump_held: bool,
    pub game_stamp: u32,
    pub hard_version: u32,
    /// Developer test: play with a delayed echo of yourself.
    pub loopback: bool,
    /// Santa's bone pose this frame, packed (native/anim/santa_skin); empty when he isn't drawn.
    pub pose: Vec<u8>,
    /// v122: a menu is open over the level.
    pub paused: bool,
    /// v122: the moving piece Santa stands on (its element) and where on it, in its own frame.
    pub board: Option<(u16, [f32; 3])>,
}

/// What the proxy must do.
#[derive(Clone, Debug, PartialEq)]
pub enum Cmd {
    Send { to: u64, reliable: bool, data: Vec<u8> },
    SetPresence(String),
    Accept(u64),
    Close(u64),
    /// A present the partner took: collect and count it here too (sparkle and sound included).
    /// `quiet`: one of many they had before (catching up).
    CollectPresent { index: u32, quiet: bool },
    /// Set these bits in the element's flags (bit 0: collected / defeated / reached).
    MarkElement { index: u32, bits: u32 },
    SetRespawn { pos: [f32; 3], yaw: f32 },
    StartLevel { at: Where },
    Teleport { pos: [f32; 3] },
    SetLives(i32),
    Sound { name: &'static str, pos: [f32; 3] },
    Notify { text: String, secs: f32 },
    Log(String),
    /// v16: someone joined through Steam: the proxy tells the core their name (`set_name`).
    WhoIs { id: u64 },
    /// v18: out of the bubble, standing here (safe for a moment).
    Unbubble { pos: [f32; 3], yaw: f32 },
    /// v18: run the game's own death (a life, the checkpoint).
    Die,
    /// v18: back to the checkpoint without losing a life.
    Respawn,
    /// v18: the partner bounced off my head.
    Bounced,
    /// v122: start this level again.
    Restart,
    /// v122: tell `Core::moving` how the moving pieces stand (all, or this one).
    ReadMoving { only: Option<u16> },
    /// v122: how they stand in the partner's game: bring mine in step.
    Moving(Vec<Piece>),
    /// v123: tell `Core::walks` how the creatures on their paths walk (all that are nobody's, or this one I let go).
    ReadWalks { only: Option<u16> },
    /// v123: how they walk in the partner's game: bring mine in step. `freed`: its owner gave it back, it goes on from there.
    Walks { list: Vec<Walk>, freed: bool },
    /// v123: something was done to a creature in the partner's game, or one of theirs does something.
    Tell(Tell),
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum State {
    Idle = 0,
    Inviting = 1,
    Joining = 2,
    Connected = 3,
}

#[derive(Clone, Debug)]
pub struct PartnerPresence {
    pub at: Where,
    pub in_level: bool,
    pub pos: [f32; 3],
    pub yaw: f32,
    pub airborne: bool,
    /// v18: in a bubble; dying; bubbles used in this level.
    pub down: bool,
    pub dying: bool,
    pub used: u8,
    /// v122: in a menu; on this moving piece.
    pub paused: bool,
    pub board: Option<(u16, [f32; 3])>,
    /// The last byte of the pose they sent (the Definitive edition: who they play as), 255: none.
    pub tag: u8,
}

#[derive(Clone, Debug)]
pub struct Status {
    pub state: State,
    pub leader: bool,
    pub partner: u64,
    pub name: String,
    pub presence: Option<PartnerPresence>,
}

/// Names in the game font: Latin letters only, at most 20.
pub fn plain_name(utf8: &str) -> String {
    let mut out = String::new();
    for &ch in utf8.as_bytes() {
        if out.len() >= 20 {
            break;
        }
        if (0x20..0x7F).contains(&ch) {
            out.push(ch as char);
        } else if ch >= 0xC0 {
            out.push('?'); // the start of a multi-byte letter
        }
    }
    if out.trim().is_empty() {
        "Friend".to_string()
    } else {
        out
    }
}

pub struct Core {
    pub(crate) state: State,
    partner: u64,
    pub(crate) name: String,
    pub(crate) leader: bool,
    pub(crate) inp: FrameIn,
    pub(crate) last_heard: f64,
    last_hello: f64,
    joined_at: f64,
    pub(crate) last_presence: f64,
    seq: u32,
    seq_in: SeqFilter,
    trail: Trail,
    pub(crate) partner_last: Option<PartnerPresence>,
    loopback_was: bool,
    echo: VecDeque<(f64, Vec<u8>)>,
    inbox: VecDeque<(u64, bool, Vec<u8>)>,
    /// v34: this mod's version, shown when the other side has another one.
    version: String,
    pub(crate) level: Option<Level>,
    pub(crate) out: VecDeque<Cmd>,
    pub(crate) team: Team,
    pub(crate) together: Together,
    pub(crate) herd: Herd,
    last_follow: f64,
    last_elsewhere: f64,
    // lives
    lives_seen: i32,
    pending_count: Option<i32>,
    pub(crate) pending_delta: i32,
    // level end
    exit_sent: bool,
    was_at_exit: bool,
    // v16: friends may join me through Steam while I play alone
    open: bool,
    greet_when_named: bool,
}

impl Default for Core {
    fn default() -> Self { Self::new() }
}

impl Core {
    pub fn new() -> Core {
        Core {
            state: State::Idle,
            partner: 0,
            name: String::new(),
            leader: false,
            inp: FrameIn { lives: -1, ..FrameIn::default() },
            last_heard: 0.0,
            last_hello: -10.0,
            joined_at: 0.0,
            last_presence: -10.0,
            seq: 0,
            seq_in: SeqFilter::default(),
            trail: Trail::default(),
            partner_last: None,
            loopback_was: false,
            echo: VecDeque::new(),
            inbox: VecDeque::new(),
            version: String::new(),
            level: None,
            out: VecDeque::new(),
            team: Team::default(),
            together: Together::default(),
            herd: Herd::default(),
            last_follow: -100.0,
            last_elsewhere: -100.0,
            lives_seen: -1,
            pending_count: None,
            pending_delta: 0,
            exit_sent: false,
            was_at_exit: false,
            open: true,
            greet_when_named: false,
        }
    }

    // ---- what the proxy reads back ----

    pub fn next_cmd(&mut self) -> Option<Cmd> { self.out.pop_front() }
    pub fn state(&self) -> State { self.state }
    pub fn active(&self) -> bool { self.state == State::Connected }
    pub fn level(&self) -> Option<&Level> { self.level.as_ref() }

    pub fn status(&self) -> Status {
        Status {
            state: self.state,
            leader: self.leader,
            partner: self.partner,
            name: self.name.clone(),
            presence: if self.active() { self.partner_last.clone() } else { None },
        }
    }

    /// Where to draw the partner now: same level, in it, with a trail.
    pub fn view(&self) -> Option<[f32; 3]> { self.partner_at().map(|a| a.pos) }

    /// The partner now (drawn DRAW_DELAY in the past): place, facing and pose.
    pub fn partner_at(&self) -> Option<At<'_>> {
        let p = self.partner_last.as_ref()?;
        if !self.active() || !self.inp.in_level || !p.in_level || p.at != self.inp.at {
            return None;
        }
        self.trail.sample(self.inp.now - DRAW_DELAY)
    }

    // ---- the Co-op page ----

    pub fn invite(&mut self, id: u64, name: &str) { self.start(id, name, true); }
    pub fn join(&mut self, id: u64, name: &str) { self.start(id, name, false); }

    fn start(&mut self, id: u64, name: &str, lead: bool) {
        if self.state == State::Connected || self.inp.loopback || (self.partner == id && self.state != State::Idle) {
            return;
        }
        self.reset("a new choice");
        self.partner = id;
        self.name = plain_name(name);
        self.last_hello = -10.0;
        self.leader = lead;
        if lead {
            self.state = State::Inviting;
            self.presence(format!("invite:{id}"));
            self.log(format!("inviting {}", self.name));
        } else {
            self.state = State::Joining;
            self.joined_at = self.inp.now;
            self.out.push_back(Cmd::Accept(id));
            self.presence(format!("joining:{id}"));
            self.log(format!("joining {}", self.name));
        }
    }

    /// v16: whether a friend may join me ("Join Game" in Steam, or my Steam invite) while I play alone.
    pub fn set_open(&mut self, open: bool) { self.open = open; }
    pub fn is_open(&self) -> bool { self.open }

    /// v16: the name of whoever joined me (answer to `Cmd::WhoIs`).
    pub fn set_name(&mut self, id: u64, name: &str) {
        if id != self.partner || id == 0 {
            return;
        }
        self.name = plain_name(name);
        if self.greet_when_named && self.state == State::Connected {
            self.greet_when_named = false;
            self.notify(format!("{} joined you - you lead", self.name), 6.0);
        }
    }

    pub fn leave(&mut self) {
        if self.state == State::Connected {
            self.send(Body::Bye);
        }
        self.reset("left");
    }

    // ---- the level ----

    /// A new level was read (or the same one started again). `elems`: index, kind, place, consumed.
    pub fn set_level(&mut self, at: Where, start: [f32; 3], elems: &[(u32, ElemKind, [f32; 3], bool)]) {
        let l = Level::new(at, start, elems);
        self.log(format!(
            "{}: {} shared elements tracked",
            at.label(),
            l.items.len()
        ));
        self.team.new_level(start, Some(&l));
        if !self.team.twins().is_empty() {
            let places: Vec<String> = l.items.iter().filter(|t| self.team.twins().contains(&t.index)).map(|t| format!("#{} ({:.0} {:.0} {:.0})", t.index, t.pos[0], t.pos[1], t.pos[2])).collect();
            self.log(format!("twin presents: {}", places.join(", ")));
        }
        self.level = Some(l);
        self.herd.clear();
        self.new_run();
        self.exit_sent = false;
        self.was_at_exit = false;
        self.lives_seen = -1; // a new level may come with a new session: read lives afresh
    }

    pub fn clear_level(&mut self) {
        self.level = None;
        self.herd.clear();
        self.team.new_level([0.0; 3], None);
        self.lives_seen = -1;
    }

    pub fn set_version(&mut self, v: &str) { self.version = v.into(); }

    /// A packet Steam delivered (handled in the next frame). v34: `from` is who Steam says sent it,
    /// `is_friend` whether they're on my friends list (only friends may join me).
    pub fn packet(&mut self, from: u64, is_friend: bool, data: &[u8]) {
        if self.inbox.len() < 256 {
            self.inbox.push_back((from, is_friend, data.to_vec()));
        }
    }

    /// Once a frame. `flags[k]`: bit 0 of the k-th element given to `set_level`, as read now.
    pub fn frame(&mut self, inp: &FrameIn, flags: &[u8]) {
        let now = inp.now;
        self.inp = inp.clone();
        self.inp.at.run = if inp.in_level { self.together.run } else { 0 };

        if inp.loopback != self.loopback_was {
            self.reset("loopback switched");
            self.loopback_was = inp.loopback;
            if inp.loopback {
                self.state = State::Connected;
                self.partner = ECHO_ID;
                self.name = "Echo".into();
                self.leader = true;
                self.last_heard = now;
                self.runs_begin();
                self.log("loopback on: playing with your own echo".into());
            }
        }

        // Received (and, in loopback, our own echo coming back).
        while let Some((from, is_friend, data)) = self.inbox.pop_front() {
            match proto::decode(&data) {
                Some(m) if from == 0 || m.sender != from => self.log("dropped a message with a false sender".into()),
                Some(m) if m.sender != inp.my_id => self.handle(m, is_friend),
                Some(_) => {}
                None if proto::other_protocol(&data) => self.other_mod(from, is_friend),
                None => self.log(format!("dropped a packet that isn't ours ({} bytes)", data.len())),
            }
        }
        while matches!(self.echo.front(), Some(&(t, _)) if t <= now) {
            let (_, data) = self.echo.pop_front().unwrap();
            if let Some(m) = proto::decode(&data) {
                if !matches!(m.body, Body::Hello { .. }) {
                    self.handle(m, true);
                }
            }
        }

        // Handshake: Hellos every second until both sides have one.
        if self.state == State::Joining && now - self.joined_at > JOIN_GIVE_UP {
            self.notify(format!("{} didn't answer", self.name), 6.0);
            self.reset("no answer to joining");
        }
        if matches!(self.state, State::Inviting | State::Joining) && now - self.last_hello > 1.0 {
            self.last_hello = now;
            if self.state == State::Joining {
                self.out.push_back(Cmd::Accept(self.partner));
            }
            self.send_hello(false);
        }
        if self.state == State::Connected {
            if inp.loopback {
                self.last_heard = now;
            } else if now - self.last_heard > TIMEOUT {
                self.notify(format!("Lost the connection to {}", self.name), 8.0);
                self.reset("timeout");
            }
        }

        self.watch(flags);
        self.team_tick();
        if self.state != State::Connected {
            return;
        }
        if now - self.last_presence >= PRESENCE_EVERY {
            self.last_presence = now;
            self.seq = self.seq.wrapping_add(1);
            let body = Body::Presence {
                seq: self.seq,
                at: if inp.in_level { self.inp.at } else { Where::default() },
                in_level: inp.in_level,
                pos: if inp.in_level { inp.feet } else { [0.0; 3] },
                yaw: inp.yaw,
                airborne: inp.airborne,
                down: self.team.down(),
                dying: inp.in_level && inp.dying,
                paused: inp.in_level && inp.paused,
                used: self.team.used,
                board: if inp.in_level { inp.board } else { None },
                pose: inp.pose.clone(),
            };
            self.send(body);
        }
        self.follow();
        self.lives();
        self.level_end();
        self.together_tick();
        self.herd_tick();
    }

    // ---- internals ----

    pub(crate) fn log(&mut self, s: String) { self.out.push_back(Cmd::Log(s)); }
    pub(crate) fn notify(&mut self, text: String, secs: f32) { self.out.push_back(Cmd::Notify { text, secs }); }
    fn presence(&mut self, v: String) {
        if !self.inp.loopback {
            self.out.push_back(Cmd::SetPresence(v));
        }
    }

    pub(crate) fn send(&mut self, body: Body) {
        let reliable = body.reliable();
        if self.inp.loopback {
            let mut body = body;
            if let Body::Presence { pos, down, dying, used, paused, board, .. } = &mut body {
                pos[0] += 2.0; // beside you, so you can see it
                (*down, *dying, *used) = (false, false, 0); // the echo itself never falls
                (*paused, *board) = (false, None); // and never holds you up
            }
            let data = proto::encode(&Message { sender: ECHO_ID, body });
            self.echo.push_back((self.inp.now + 1.0, data));
            return;
        }
        let data = proto::encode(&Message { sender: self.inp.my_id, body });
        self.out.push_back(Cmd::Send { to: self.partner, reliable, data });
    }

    fn send_hello(&mut self, reply: bool) {
        let body = Body::Hello {
            game_stamp: self.inp.game_stamp,
            hard_version: self.inp.hard_version,
            rules_version: proto::RULES_VERSION,
            leader: self.leader,
            reply,
            version: self.version.clone(),
        };
        self.send(body);
    }

    fn reset(&mut self, why: &str) {
        if self.state != State::Idle {
            self.log(format!("session ended: {why}"));
        }
        if self.partner != 0 && self.partner != ECHO_ID {
            self.out.push_back(Cmd::Close(self.partner));
        }
        let was_active = self.state != State::Idle || self.partner != 0;
        self.state = State::Idle;
        self.partner = 0;
        self.leader = false;
        self.greet_when_named = false;
        self.name.clear();
        self.trail.clear();
        self.seq_in = SeqFilter::default();
        self.partner_last = None;
        self.herd_reset();
        self.team.new_session();
        self.echo.clear();
        self.pending_count = None;
        self.pending_delta = 0;
        if was_active {
            self.presence(String::new());
        }
    }

    fn refuse(&mut self, to: u64, why: Why) {
        let body = Body::Refuse { why, version: self.version.clone() };
        let data = proto::encode(&Message { sender: self.inp.my_id, body });
        self.out.push_back(Cmd::Send { to, reliable: true, data });
    }

    /// What the player reads when it can't work out.
    fn say_why(&mut self, why: Why, theirs: &str) {
        let who = if self.name.is_empty() { "your friend".to_string() } else { self.name.clone() };
        let text = match why {
            Why::Busy => format!("{who} is already playing with someone"),
            Why::Closed => format!("{who} isn't letting friends join right now"),
            Why::GameVersion => format!("Can't play with {who}: you have different versions of the game"),
            Why::ModVersion if theirs.is_empty() || theirs == self.version => format!("Can't play with {who}: you both need the same mod version (yours: {})", self.version),
            Why::ModVersion => format!("You both need the same mod version (yours: {}, {who}: {theirs})", self.version),
        };
        self.notify(text, 10.0);
    }

    /// v34: a message of another protocol: the one I'm connecting to has an older or newer mod.
    fn other_mod(&mut self, from: u64, is_friend: bool) {
        if from != 0 && from == self.partner && self.state != State::Idle {
            self.say_why(Why::ModVersion, "");
            self.reset("another co-op protocol");
        } else if is_friend {
            self.log("a friend's game speaks another co-op protocol (a different mod version)".into());
        }
    }

    fn handle(&mut self, m: Message, is_friend: bool) {
        let now = self.inp.now;
        if let Body::Hello { game_stamp, hard_version, rules_version, reply, leader: they_lead, ref version } = m.body {
            // v16: someone joining me that I didn't choose: through Steam ("Join Game", or my Steam invite).
            if !they_lead && !reply && m.sender != self.partner && m.sender != 0 && !self.inp.loopback {
                if !is_friend {
                    self.log("join request from someone who isn't a friend: ignored".into());
                    return;
                }
                if self.state == State::Idle && self.open {
                    self.partner = m.sender;
                    self.leader = true;
                    self.name = String::new();
                    self.greet_when_named = true;
                    self.state = State::Inviting;
                    self.out.push_back(Cmd::Accept(m.sender));
                    self.out.push_back(Cmd::WhoIs { id: m.sender });
                    self.log(format!("join request from {}: accepted", m.sender));
                } else {
                    self.log(format!("join request from {}: refused ({})", m.sender, if self.open { "busy" } else { "closed" }));
                    self.refuse(m.sender, if self.open { Why::Busy } else { Why::Closed });
                    return;
                }
            }
            // Invites are seen through rich presence; a Hello only counts from the one we chose.
            if self.state == State::Idle || m.sender != self.partner {
                return;
            }
            let mine = (self.inp.game_stamp, self.inp.hard_version, proto::RULES_VERSION);
            if let Some(why) = proto::incompatible(mine, (game_stamp, hard_version, rules_version)) {
                self.say_why(why, version);
                self.refuse(m.sender, why);
                self.reset(if why == Why::GameVersion { "different game version" } else { "different mod version" });
                return;
            }
            self.last_heard = now;
            if self.state != State::Connected {
                self.state = State::Connected;
                self.runs_begin();
                self.presence(format!("with:{}", self.partner));
                let who = if self.leader { "you lead" } else { "they lead" };
                if self.name.is_empty() {
                    self.greet_when_named = true; // "<name> joined you" once the name is known
                } else {
                    self.notify(format!("Playing together with {} - {who}", self.name), 6.0);
                }
                self.log(format!("connected to {} ({})", self.name, if self.leader { "leader" } else { "partner" }));
                self.lives_seen = -1; // the pool starts from the leader's lives
                if !reply {
                    self.send_hello(true);
                }
            }
            return;
        }
        if m.sender != self.partner || self.state == State::Idle {
            return;
        }
        if self.state != State::Connected {
            // Still shaking hands: only a refusal counts (the other side found us incompatible).
            if let Body::Refuse { why, ref version } = m.body {
                self.say_why(why, version);
                self.reset("refused by the partner");
            }
            return;
        }
        self.last_heard = now;
        let here = self.inp.at;
        let in_level = self.inp.in_level;
        match m.body {
            Body::Presence { seq, at, in_level: their_in, pos, yaw, airborne, down, dying, paused, used, board, pose } => {
                if !self.seq_in.accept(seq) {
                    return;
                }
                let moved = self.partner_last.as_ref().map_or(true, |p| p.at != at || p.in_level != their_in);
                if moved {
                    self.trail.clear();
                    // The partner went into a level: they get the pool from the leader there.
                    if self.leader && their_in && self.lives_seen > 0 {
                        self.send(Body::LifeCount { count: self.lives_seen as i16 });
                    }
                }
                self.partner_last = Some(PartnerPresence { at, in_level: their_in, pos, yaw, airborne, down, dying, used, paused, board, tag: pose.last().copied().unwrap_or(255) });
                if their_in {
                    self.trail.add_sample(Sample { t: now, pos, yaw, pose, board });
                }
                self.meet();
            }
            Body::Element { kind, at, index, pos, yaw } => {
                if in_level && at == here {
                    self.apply_element(kind, index, pos, yaw);
                }
            }
            Body::LifeDelta { delta } => {
                if self.leader {
                    self.pending_delta += delta as i32;
                    self.lives();
                }
            }
            Body::LifeCount { count } => {
                if !self.leader {
                    self.pending_count = Some(count as i32);
                    self.lives();
                }
            }
            Body::LevelEnd { at, pos } => {
                if in_level && at == here && !self.exit_sent && !self.inp.at_exit {
                    self.exit_sent = true;
                    self.team.level_over();
                    self.out.push_back(Cmd::Teleport { pos: [pos[0], pos[1] + 0.3, pos[2]] });
                    self.notify(format!("{} reached the exit!", self.name), 5.0);
                    self.log("partner reached the exit: pulled there".into());
                }
            }
            Body::Bye => {
                self.notify(format!("{} left the game together", self.name), 6.0);
                self.reset("the partner left");
            }
            b @ Body::Rules(_) => self.team_message(b),
            Body::Free { at, .. } | Body::BothDown { at } | Body::Bounce { at } => {
                if in_level && at == here && !self.inp.loopback {
                    self.team_message(m.body);
                }
            }
            Body::AskRestart { at } | Body::Taken { at, .. } | Body::Moving { at, .. } => {
                if in_level && at == here && !self.inp.loopback {
                    self.together_message(m.body);
                }
            }
            Body::Herd { at, .. } | Body::Walks { at, .. } | Body::Tell { at, .. } => {
                if in_level && at == here && !self.inp.loopback {
                    self.herd_message(m.body);
                }
            }
            Body::Refuse { .. } => {} // too late: already playing together
            Body::Hello { .. } => unreachable!(),
        }
    }

    /// My own pickups, checkpoints, kills, sent to the partner (only rising edges: the game restores
    /// some bits on a respawn, which is nothing to tell).
    fn watch(&mut self, flags: &[u8]) {
        let Some(level) = self.level.as_mut() else { return };
        if !self.inp.in_level || !level.at.same_place(self.inp.at) {
            return;
        }
        let mut events = Vec::new();
        for (k, t) in level.items.iter_mut().enumerate() {
            let Some(&f) = flags.get(k) else { break };
            let now = f & 1 != 0;
            if now && !t.had {
                if t.kind == ElemKind::Checkpoint {
                    if t.order >= level.my_furthest {
                        level.my_furthest = t.order;
                        level.stood = Some((t.index, self.inp.feet, self.inp.yaw));
                    }
                }
                events.push((t.kind, t.index, t.pos, t.order));
            }
            t.had = now;
        }
        if self.state != State::Connected {
            return;
        }
        for (kind, index, pos, order) in events {
            if kind == ElemKind::Creature {
                self.herd_gone(index);
            }
            let (pos, yaw) = if kind == ElemKind::Checkpoint { (self.inp.feet, self.inp.yaw) } else { (pos, 0.0) };
            self.send(Body::Element { kind, at: self.inp.at, index, pos, yaw });
            self.log(format!("{kind:?} #{index}{} taken here: sent", if order >= 0 { format!(" (route place {order})") } else { String::new() }));
        }
    }

    fn apply_element(&mut self, kind: ElemKind, index: u32, pos: [f32; 3], yaw: f32) {
        let name = self.name.clone();
        let Some(level) = self.level.as_mut() else { return };
        let Some(k) = level.find(kind, index, pos) else {
            self.log(format!("partner's {kind:?} #{index}: not this level's (ignored)"));
            return;
        };
        let t = &mut level.items[k];
        let (my_index, had, epos, order) = (t.index, t.had, t.pos, t.order);
        t.had = true;
        let mut cmds = Vec::new();
        let mut notice = None;
        let mut beaten = None;
        let what = match kind {
            ElemKind::Present if had => "taken here already",
            ElemKind::Present => {
                cmds.push(Cmd::CollectPresent { index: my_index, quiet: false });
                "collected here"
            }
            ElemKind::Creature | ElemKind::ExtraLife if had => "gone here already",
            ElemKind::Creature => {
                cmds.push(Cmd::MarkElement { index: my_index, bits: 1 });
                beaten = Some(my_index);
                "defeated here"
            }
            ElemKind::ExtraLife => {
                cmds.push(Cmd::MarkElement { index: my_index, bits: 1 });
                "taken here (the life comes through the pool)"
            }
            ElemKind::Checkpoint => {
                // Respawn first, so checkpoint travel takes the new respawn point as this checkpoint's place.
                let moves = moves_respawn(order, level.my_furthest);
                if moves {
                    cmds.push(Cmd::SetRespawn { pos, yaw });
                    level.my_furthest = order;
                    level.stood = Some((my_index, pos, yaw));
                    notice = Some(format!("{name} reached a checkpoint - you'll come back there"));
                }
                if !had {
                    cmds.push(Cmd::MarkElement { index: my_index, bits: 1 });
                    cmds.push(Cmd::Sound { name: "Waypoint_Reached", pos: epos });
                }
                if moves { "my respawn moves there" } else { "behind mine, respawn kept" }
            }
        };
        self.out.extend(cmds);
        self.log(format!("partner's {kind:?} #{index}: {what}"));
        if let Some(i) = beaten {
            self.herd_gone(i);
        }
        if let Some(n) = notice {
            self.notify(n, 4.0);
        }
    }

    fn follow(&mut self) {
        let now = self.inp.now;
        let Some(p) = self.partner_last.clone() else { return };
        if self.leader || !p.in_level {
            return;
        }
        let lead = p.at;
        if self.inp.in_level {
            if !self.inp.at.same_place(lead) && now - self.last_elsewhere > 20.0 {
                self.last_elsewhere = now;
                self.notify(format!("{} is in {} - quit to the menu to join", self.name, lead.label()), 6.0);
            }
            return;
        }
        if !self.inp.in_menus || now - self.last_follow < 6.0 {
            return;
        }
        self.last_follow = now;
        if lead.episode == SPECIAL_EPISODE && lead.hard == 0 {
            self.log("leader is in a Random level: can't follow".into());
            return;
        }
        if !(1..=SPECIAL_EPISODE).contains(&lead.episode) || !(1..=9).contains(&lead.level) {
            return;
        }
        self.log(format!("following {} into {}", self.name, lead.label()));
        self.out.push_back(Cmd::StartLevel { at: Where { run: 0, ..lead } });
    }

    /// The lives pool. Only while both know their lives (in a level, a session running).
    fn lives(&mut self) {
        let lives = self.inp.lives;
        if self.state != State::Connected || !self.inp.in_level || lives < 0 {
            return;
        }
        if self.leader {
            if self.lives_seen < 0 {
                self.lives_seen = lives; // the pool starts from my lives
                self.send(Body::LifeCount { count: lives as i16 });
            } else if lives != self.lives_seen {
                self.lives_seen = lives;
                self.send(Body::LifeCount { count: lives as i16 });
            }
            if self.pending_delta != 0 {
                let want = self.lives_seen + self.pending_delta;
                self.pending_delta = 0;
                let set = want.clamp(1, 99);
                if want < 1 {
                    self.notify("No lives left together - this one is the last!".into(), 6.0);
                }
                if set != self.lives_seen && self.lives_seen > 0 {
                    self.set_lives(set);
                }
                self.log(format!("lives pool: {set}"));
                self.send(Body::LifeCount { count: set as i16 });
            }
        } else {
            if self.lives_seen >= 0 && lives != self.lives_seen {
                let delta = (lives - self.lives_seen).clamp(-99, 99);
                self.send(Body::LifeDelta { delta: delta as i8 });
            }
            self.lives_seen = lives;
            if let Some(count) = self.pending_count.take() {
                let set = count.clamp(1, 99);
                if count < 1 {
                    self.notify("No lives left together - this one is the last!".into(), 6.0);
                }
                // Never raise a game that is already over (it lost its last life itself).
                if set != lives && lives > 0 {
                    self.set_lives(set);
                }
            }
        }
    }

    /// The game takes it after this frame: from here on, that's what it has.
    fn set_lives(&mut self, n: i32) {
        self.out.push_back(Cmd::SetLives(n));
        self.lives_seen = n;
        self.inp.lives = n;
    }

    fn level_end(&mut self) {
        let at_exit = self.inp.in_level && self.inp.at_exit;
        if at_exit && !self.was_at_exit && !self.exit_sent {
            self.exit_sent = true;
            self.send(Body::LevelEnd { at: self.inp.at, pos: self.inp.exit_pos });
            self.log("reached the exit: partner pulled along".into());
        }
        self.was_at_exit = at_exit;
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn names() {
        assert_eq!(plain_name("Bob"), "Bob");
        assert_eq!(plain_name("Zoë"), "Zo?");
        assert_eq!(plain_name(""), "Friend");
        assert_eq!(plain_name("   "), "Friend");
        assert_eq!(plain_name("abcdefghijklmnopqrstuvwxyz").len(), 20);
    }

    // v16: a third friend joining while I play together is refused with a Bye, and nothing changes here.
    #[test]
    fn a_join_while_busy_is_refused() {
        let mut c = Core::new();
        let mut inp = FrameIn { now: 0.0, my_id: 10, in_menus: true, lives: -1, game_stamp: 1, hard_version: 2, ..FrameIn::default() };
        c.frame(&inp, &[]);
        c.invite(20, "Bob");
        let hello = |from: u64, leader: bool, reply: bool| {
            proto::encode(&Message {
                sender: from,
                body: Body::Hello { game_stamp: 1, hard_version: 2, rules_version: proto::RULES_VERSION, leader, reply, version: String::new() },
            })
        };
        c.packet(20, true, &hello(20, false, false));
        inp.now = 0.1;
        c.frame(&inp, &[]);
        assert!(c.active());
        while c.next_cmd().is_some() {}
        c.packet(30, true, &hello(30, false, false));
        inp.now = 0.2;
        c.frame(&inp, &[]);
        assert!(c.active() && c.status().partner == 20);
        let mut refused = false;
        while let Some(cmd) = c.next_cmd() {
            if let Cmd::Send { to: 30, data, .. } = cmd {
                refused |= proto::decode(&data).map(|m| matches!(m.body, Body::Refuse { why: Why::Busy, .. })).unwrap_or(false);
            }
        }
        assert!(refused);
    }

    #[test]
    fn loopback_connects_and_echoes() {
        let mut c = Core::new();
        let at = Where { episode: 1, level: 2, ..Where::default() };
        c.set_level(at, [0.0; 3], &[]);
        let mut inp = FrameIn { now: 0.0, my_id: 99, at, in_level: true, lives: 3, loopback: true, ..FrameIn::default() };
        for i in 0..60 {
            inp.now = i as f64 / 30.0;
            inp.feet = [inp.now as f32, 0.0, 0.0];
            c.frame(&inp, &[]);
        }
        assert!(c.active());
        let v = c.view().expect("echo visible");
        assert!((v[0] - (inp.feet[0] - 1.0 - DRAW_DELAY as f32 + 2.0)).abs() < 0.1, "{v:?}");
        while let Some(cmd) = c.next_cmd() {
            assert!(!matches!(cmd, Cmd::Send { .. } | Cmd::SetPresence(_)), "loopback never touches Steam: {cmd:?}");
        }
    }
}
