//! Two co-op cores over a simulated network, each driving a stand-in game that does what the proxy
//! does with the commands (collect, mark, respawn, teleport, set lives, start a level). Deterministic:
//! the network's randomness comes from a seeded xorshift.

use scit_coop::{Beast, Cmd, Core, ElemKind, FrameIn, Piece, State, Tell, Walk, Where};

pub const DT: f64 = 1.0 / 60.0;

// ---- network ----

pub struct NetCfg {
    pub latency: f64,
    pub jitter: f64,
    /// Unreliable packets only (Steam resends reliable ones).
    pub loss: f64,
    pub dup: f64,
    /// Nothing gets through at all (cable pulled).
    pub cut: bool,
}

impl Default for NetCfg {
    fn default() -> Self { NetCfg { latency: 0.06, jitter: 0.0, loss: 0.0, dup: 0.0, cut: false } }
}

struct Packet {
    at: f64,
    order: u64,
    to: usize,
    data: Vec<u8>,
}

pub struct Net {
    pub cfg: NetCfg,
    rng: u64,
    queue: Vec<Packet>,
    order: u64,
    last_reliable: [f64; 2],
    pub sent: usize,
}

impl Net {
    pub fn new(cfg: NetCfg, seed: u64) -> Net {
        Net { cfg, rng: seed | 1, queue: Vec::new(), order: 0, last_reliable: [0.0; 2], sent: 0 }
    }
    fn rand(&mut self) -> f64 {
        self.rng ^= self.rng << 13;
        self.rng ^= self.rng >> 7;
        self.rng ^= self.rng << 17;
        (self.rng >> 11) as f64 / (1u64 << 53) as f64
    }
    fn push(&mut self, now: f64, to: usize, data: Vec<u8>, reliable: bool) {
        self.sent += 1;
        if self.cfg.cut {
            return;
        }
        if reliable {
            // In order, never lost.
            let at = (now + self.cfg.latency).max(self.last_reliable[to]);
            self.last_reliable[to] = at;
            self.order += 1;
            self.queue.push(Packet { at, order: self.order, to, data });
            return;
        }
        if self.rand() < self.cfg.loss {
            return;
        }
        let copies = if self.rand() < self.cfg.dup { 2 } else { 1 };
        for _ in 0..copies {
            let at = now + self.cfg.latency + self.rand() * self.cfg.jitter;
            self.order += 1;
            self.queue.push(Packet { at, order: self.order, to, data: data.clone() });
        }
    }
    fn due(&mut self, now: f64, to: usize) -> Vec<Vec<u8>> {
        let mut due: Vec<Packet> = Vec::new();
        let mut keep = Vec::new();
        for p in self.queue.drain(..) {
            if p.to == to && p.at <= now {
                due.push(p);
            } else {
                keep.push(p);
            }
        }
        self.queue = keep;
        due.sort_by(|a, b| a.at.partial_cmp(&b.at).unwrap().then(a.order.cmp(&b.order)));
        due.into_iter().map(|p| p.data).collect()
    }
}

// ---- the stand-in game ----

#[derive(Clone)]
pub struct LevelDef {
    pub at: Where,
    pub start: [f32; 3],
    pub exit: [f32; 3],
    pub elems: Vec<(u32, ElemKind, [f32; 3])>,
}

/// A small level along +x: presents, three checkpoints, two creatures, an extra life, the exit at 200 m.
pub fn test_level(at: Where) -> LevelDef {
    LevelDef {
        at,
        start: [0.0; 3],
        exit: [200.0, 0.0, 0.0],
        elems: vec![
            (3, ElemKind::Present, [10.0, 0.0, 2.0]),
            (5, ElemKind::Present, [20.0, 0.0, 2.0]),
            (7, ElemKind::Present, [30.0, 0.0, 2.0]),
            (12, ElemKind::Checkpoint, [50.0, 0.0, 0.0]),
            (13, ElemKind::Checkpoint, [100.0, 0.0, 0.0]),
            (14, ElemKind::Checkpoint, [150.0, 0.0, 0.0]),
            (20, ElemKind::Creature, [60.0, 0.0, 5.0]),
            (21, ElemKind::Creature, [120.0, 0.0, 5.0]),
            (30, ElemKind::ExtraLife, [80.0, 0.0, 3.0]),
        ],
    }
}

/// v18: as `test_level`, with trails of presents for the twins at about 60, 120 and 180 m.
pub fn team_level(at: Where) -> LevelDef {
    let mut d = test_level(at);
    for (k, x) in [57.0f32, 60.0, 117.0, 120.0, 177.0, 180.0].iter().enumerate() {
        d.elems.push((40 + k as u32, ElemKind::Present, [*x, 0.0, 0.0]));
    }
    d
}

/// v123: a creature as the game walks it: along +z at its speed, unless this player's game thinks for it (then it is where the test puts it).
#[derive(Clone, Copy, Debug)]
pub struct Creature {
    pub index: u16,
    pub pos: [f32; 3],
    pub speed: f32,
    /// This game thinks for it: it is after this player.
    pub after_me: bool,
    /// Shown as the other game says.
    pub puppet: bool,
}

pub struct Player {
    pub id: u64,
    pub name: String,
    pub core: Core,
    pub levels: Vec<LevelDef>,
    pub level: Option<LevelDef>,
    pub in_menus: bool,
    pub feet: [f32; 3],
    pub yaw: f32,
    pub lives: i32,
    pub flags: Vec<u8>,
    pub presents: u32,
    pub respawn: Option<[f32; 3]>,
    pub game_stamp: u32,
    pub hard_version: u32,
    pub loopback: bool,
    pub notices: Vec<String>,
    pub log: Vec<String>,
    pub presence: String,
    pub started: Vec<Where>,
    /// The packed pose this player's Santa shows (sent with presence).
    pub pose: Vec<u8>,
    /// v16: ids the core asked the name of (someone joined through Steam).
    pub asked: Vec<u64>,
    /// v34: the other player is on this one's friends list.
    pub friends: bool,
    /// v18
    pub airborne: bool,
    pub jump_held: bool,
    /// Seconds left of the game's own death.
    pub dying: f64,
    pub deaths: u32,
    pub bounced: u32,
    /// v122: in a menu; on a moving piece; how the level's moving pieces stand here; starts of a level.
    pub paused: bool,
    pub board: Option<(u16, [f32; 3])>,
    pub pieces: Vec<Piece>,
    pub restarts: u32,
    pub quiet: u32,
    /// v123
    pub creatures: Vec<Creature>,
    pub tells: Vec<Tell>,
}

impl Player {
    pub fn new(id: u64, name: &str) -> Player {
        Player {
            id,
            name: name.into(),
            core: Core::new(),
            levels: Vec::new(),
            level: None,
            in_menus: true,
            feet: [0.0; 3],
            yaw: 0.0,
            lives: 3,
            flags: Vec::new(),
            presents: 0,
            respawn: None,
            game_stamp: 1688678198,
            hard_version: 2,
            loopback: false,
            notices: Vec::new(),
            log: Vec::new(),
            presence: String::new(),
            started: Vec::new(),
            pose: Vec::new(),
            asked: Vec::new(),
            friends: true,
            airborne: false,
            jump_held: false,
            dying: 0.0,
            deaths: 0,
            bounced: 0,
            paused: false,
            board: None,
            pieces: Vec::new(),
            restarts: 0,
            quiet: 0,
            creatures: Vec::new(),
            tells: Vec::new(),
        }
    }

    pub fn load(&mut self, def: LevelDef) {
        self.flags = vec![0; def.elems.len()];
        self.feet = def.start;
        self.respawn = None;
        self.in_menus = false;
        let elems: Vec<_> = def.elems.iter().map(|&(i, k, p)| (i, k, p, false)).collect();
        self.core.set_level(def.at, def.start, &elems);
        self.level = Some(def);
    }

    /// The level from its start (what the game does for Restart).
    pub fn restart(&mut self) {
        self.restarts += 1;
        self.presents = 0;
        if let Some(def) = self.level.clone() {
            self.load(def);
        }
    }

    /// Restart in the pause menu, as the proxy handles it.
    pub fn press_restart(&mut self) {
        if !self.core.restart_asked() {
            self.restart();
        }
    }

    pub fn quit_to_menu(&mut self) {
        self.level = None;
        self.in_menus = true;
        self.core.clear_level();
    }

    fn slot(&self, index: u32) -> Option<usize> { self.level.as_ref()?.elems.iter().position(|e| e.0 == index) }

    /// The player takes element `index` themselves (walks into it, stomps it).
    pub fn take(&mut self, index: u32) {
        let k = self.slot(index).expect("element in this level");
        if self.flags[k] & 1 == 0 {
            self.flags[k] |= 1;
            let def = self.level.as_ref().unwrap();
            match def.elems[k].1 {
                ElemKind::Present => self.presents += 1,
                ElemKind::ExtraLife => self.lives += 1,
                ElemKind::Checkpoint => self.respawn = Some(self.feet),
                ElemKind::Creature => {}
            }
        }
    }

    /// Loses a life and respawns (the game restores creatures on a respawn).
    pub fn die(&mut self) {
        self.lives -= 1;
        if let Some(def) = &self.level {
            for (k, e) in def.elems.iter().enumerate() {
                if e.1 == ElemKind::Creature {
                    self.flags[k] = 0;
                }
            }
            self.feet = self.respawn.unwrap_or(def.start);
        }
    }

    /// v18: a hit or a pit, as the proxy handles it: a bubble, or the game's own death.
    pub fn fall(&mut self) -> bool {
        let took = self.core.fell(self.feet);
        if !took {
            self.dying = 1.0;
        }
        took
    }

    fn frame_in(&self, now: f64) -> FrameIn {
        let (at, at_exit, exit_pos) = match &self.level {
            Some(d) => {
                let dx = self.feet[0] - d.exit[0];
                let dz = self.feet[2] - d.exit[2];
                (d.at, dx * dx + dz * dz < 4.0, d.exit)
            }
            None => (Where::default(), false, [0.0; 3]),
        };
        FrameIn {
            now,
            my_id: self.id,
            at,
            in_level: self.level.is_some(),
            in_menus: self.in_menus,
            feet: self.feet,
            yaw: self.yaw,
            airborne: self.airborne,
            lives: if self.level.is_some() { self.lives } else { -1 },
            at_exit,
            exit_pos,
            gate: self.level.as_ref().map(|d| d.exit),
            dying: self.dying > 0.0,
            jump_held: self.jump_held,
            game_stamp: self.game_stamp,
            hard_version: self.hard_version,
            loopback: self.loopback,
            pose: self.pose.clone(),
            paused: self.paused,
            board: self.board,
        }
    }

    fn apply(&mut self, cmd: Cmd, now: f64, net: &mut Net, me: usize) {
        match cmd {
            Cmd::Send { reliable, data, .. } => net.push(now, 1 - me, data, reliable),
            Cmd::SetPresence(s) => self.presence = s,
            Cmd::Accept(_) | Cmd::Close(_) => {}
            Cmd::CollectPresent { index, quiet } => {
                self.quiet += quiet as u32;
                if let Some(k) = self.slot(index) {
                    if self.flags[k] & 1 == 0 {
                        self.flags[k] |= 1;
                        self.presents += 1;
                    }
                }
            }
            Cmd::MarkElement { index, bits } => {
                if let Some(k) = self.slot(index) {
                    self.flags[k] |= bits as u8;
                }
            }
            Cmd::SetRespawn { pos, .. } => self.respawn = Some(pos),
            Cmd::StartLevel { at } => {
                self.started.push(at);
                if let Some(def) = self.levels.iter().find(|d| d.at == at).cloned() {
                    self.load(def);
                }
            }
            Cmd::Teleport { pos } => self.feet = pos,
            Cmd::SetLives(n) => self.lives = n,
            Cmd::Sound { .. } => {}
            Cmd::Notify { text, .. } => self.notices.push(text),
            Cmd::Log(s) => self.log.push(format!("{now:7.2}  {s}")),
            Cmd::WhoIs { id } => self.asked.push(id),
            Cmd::Unbubble { pos, yaw } => {
                self.feet = pos;
                self.yaw = yaw;
            }
            Cmd::Die => self.dying = 1.0,
            Cmd::Respawn => self.feet = self.respawn.unwrap_or([0.0; 3]),
            Cmd::Bounced => self.bounced += 1,
            Cmd::Restart => self.restart(),
            Cmd::ReadMoving { only } => {
                let list: Vec<Piece> = self.pieces.iter().filter(|p| only.is_none_or(|i| i == p.index)).copied().collect();
                self.core.moving(&list);
            }
            Cmd::ReadWalks { only } => {
                let list: Vec<Walk> = self
                    .creatures
                    .iter()
                    .filter(|c| only.map_or(!c.after_me && !c.puppet, |i| i == c.index) && self.alive(c.index))
                    .map(|c| Walk { index: c.index, pos: c.pos, speed: c.speed, ..Walk::default() })
                    .collect();
                self.core.walks(&list, only.is_some());
            }
            Cmd::Walks { list, .. } => {
                for w in list {
                    if let Some(c) = self.creatures.iter_mut().find(|c| c.index == w.index && !c.after_me) {
                        c.pos = w.pos;
                        c.speed = w.speed;
                    }
                }
            }
            Cmd::Tell(t) => self.tells.push(t),
            Cmd::Moving(list) => {
                for p in list {
                    if let Some(m) = self.pieces.iter_mut().find(|m| m.index == p.index) {
                        *m = p;
                    }
                }
            }
        }
    }

    /// A creature notices this player (only one that is nobody's yet, as the proxy does it).
    pub fn notice(&mut self, index: u16) {
        if let Some(c) = self.creatures.iter_mut().find(|c| c.index == index && !c.puppet) {
            c.after_me = true;
        }
    }
    pub fn give_up(&mut self, index: u16) {
        if let Some(c) = self.creatures.iter_mut().find(|c| c.index == index) {
            c.after_me = false;
        }
    }
    pub fn creature(&self, index: u16) -> Creature { *self.creatures.iter().find(|c| c.index == index).expect("a creature of this level") }

    fn alive(&self, index: u16) -> bool { self.slot(u32::from(index)).map_or(true, |k| self.flags[k] & 1 == 0) }

    /// What the proxy tells the core before each frame.
    fn herd_before(&mut self) {
        let mine: Vec<Beast> =
            self.creatures.iter().filter(|c| c.after_me && self.alive(c.index)).map(|c| Beast { index: c.index, pos: c.pos, yaw: 90.0, what: 1, rate: 32 }).collect();
        self.core.set_herd(&mine);
    }
    /// And does with what comes back.
    fn herd_after(&mut self) {
        let shown = self.core.puppets();
        let paused = self.paused || self.core.partner_paused();
        let alive: Vec<bool> = self.creatures.iter().map(|c| self.alive(c.index)).collect();
        for (c, alive) in self.creatures.iter_mut().zip(alive) {
            let p = shown.iter().find(|b| b.index == c.index);
            c.puppet = p.is_some();
            if let Some(p) = p {
                c.pos = p.pos;
                c.after_me = false;
            } else if alive && !c.after_me && !paused {
                c.pos[2] += c.speed * DT as f32;
            }
        }
    }

    pub fn noticed(&self, part: &str) -> bool { self.notices.iter().any(|n| n.contains(part)) }
    pub fn flag(&self, index: u32) -> u8 { self.slot(index).map_or(0, |k| self.flags[k]) }
}

pub struct Sim {
    pub now: f64,
    pub net: Net,
    pub p: [Player; 2],
}

impl Sim {
    pub fn new(cfg: NetCfg) -> Sim {
        Sim { now: 0.0, net: Net::new(cfg, 0x5EED_C0DE), p: [Player::new(76561198000000001, "Alice"), Player::new(76561198000000002, "Bob")] }
    }

    pub fn step(&mut self) {
        self.now += DT;
        for i in 0..2 {
            let (from, friend) = (self.p[1 - i].id, self.p[i].friends);
            for data in self.net.due(self.now, i) {
                self.p[i].core.packet(from, friend, &data);
            }
            let inp = self.p[i].frame_in(self.now);
            let flags = self.p[i].flags.clone();
            self.p[i].herd_before();
            self.p[i].core.frame(&inp, &flags);
            self.p[i].herd_after();
            // v18: in a bubble Santa is where the bubble is; the game's death takes a second.
            let t = self.p[i].core.team_view();
            if t.me_down {
                self.p[i].feet = t.bubble;
            }
            if self.p[i].dying > 0.0 {
                self.p[i].dying -= DT;
                if self.p[i].dying <= 0.0 {
                    self.p[i].deaths += 1;
                    self.p[i].die();
                }
            }
            while let Some(c) = self.p[i].core.next_cmd() {
                self.p[i].apply(c, self.now, &mut self.net, i);
            }
            // Like the proxy: a name asked for is answered at once (Steam's friend name).
            for id in std::mem::take(&mut self.p[i].asked) {
                let name = if id == self.p[1 - i].id { self.p[1 - i].name.clone() } else { "Stranger".into() };
                self.p[i].core.set_name(id, &name);
            }
        }
    }

    pub fn run(&mut self, secs: f64) {
        let end = self.now + secs;
        while self.now < end {
            self.step();
        }
    }

    pub fn run_until(&mut self, secs: f64, mut done: impl FnMut(&Sim) -> bool) -> bool {
        let end = self.now + secs;
        while self.now < end {
            self.step();
            if done(self) {
                return true;
            }
        }
        false
    }

    /// Alice invites Bob, Bob sees it and joins.
    pub fn connect(&mut self) -> bool {
        let (a, b) = (self.p[0].id, self.p[1].id);
        self.p[0].core.invite(b, "Bob");
        self.run(0.3);
        self.p[1].core.join(a, "Alice");
        self.run_until(5.0, |s| s.p[0].core.state() == State::Connected && s.p[1].core.state() == State::Connected)
    }

    /// Both in the same level, connected.
    pub fn together(cfg: NetCfg) -> Sim {
        let mut s = Sim::new(cfg);
        let at = Where { episode: 1, level: 2, ..Where::default() };
        s.p[0].load(test_level(at));
        s.p[1].load(test_level(at));
        assert!(s.connect(), "connects");
        s.run(0.5);
        s
    }
}
