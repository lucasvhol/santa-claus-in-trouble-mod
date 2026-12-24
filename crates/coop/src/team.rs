//! v18: the Team style. Mechanics for two on top of the shared level, each with its own switch:
//!
//! - **Bubble**: a fall or a hit puts a player in a bubble instead of costing a life. It floats after the
//!   partner and stays a little away; touching it (on the ground) frees them. The rescuer's game decides.
//!   If the second one falls too, the team loses one life and both go back to the checkpoint.
//! - **Head bounce**: the proxy does it; here it's only allowed or not, and told to the partner.
//! - **Twin presents**: up to three per level that only open while both are near.
//! - **Exit**: closed until both are near it.
//! - **Ice** (v125, Blizzard; in place of the bubble): who has no health left freezes where they stand, or on the last solid ground
//!   after a fall. The partner thaws them by standing beside them for a while. Both frozen: back to the checkpoint, as with bubbles.
//!
//! Whoever leads sets the rules for both. Without a partner in the same level nothing is locked.

use crate::core::{Cmd, Core, State};
use crate::progress::{dist, Level};
use crate::proto::{Body, ElemKind};

/// Both within this of a twin present: it opens.
pub const TWIN_NEAR: f32 = 4.0;
/// Both within this of the exit: it opens. (The proxy stops a lone player up to 7 m from its centre.)
pub const EXIT_NEAR: f32 = 10.0;
pub const TWINS: usize = 3;
/// A twin is part of a trail (another present this close), so it's a place players get to...
const TRAIL: f32 = 6.0;
/// ...and this far from the start and the other twins.
const TWIN_APART: f32 = 15.0;
/// The bubble keeps this far from the partner: they have to come and get you.
pub const BUBBLE_KEEPS: f32 = 2.5;
const BUBBLE_RISE_SECS: f64 = 1.0;
/// The rescuer touches the bubble: this near, and not before it has been up this long.
const TOUCH: f32 = 1.3;
const TOUCH_HEIGHT: f32 = 2.2;
const TOUCH_AFTER: f64 = 1.2;
/// Ice: this near they thaw; what has thawed freezes again at half that pace when the partner steps away.
pub const THAW_NEAR: f32 = 2.6;
pub const GIVE_UP_SECS: f64 = 2.0;
/// No word from the partner this long: they can't help (the session itself ends later).
const HERE_SECS: f64 = 4.0;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Rules {
    /// false: the Standard style (everything below is off).
    pub team: bool,
    /// 0 off, 1 limited, 2 unlimited.
    pub bubble: u8,
    /// Limited: bubbles per level, for both together.
    pub limit: u8,
    pub bounce: bool,
    pub twins: bool,
    pub exit: bool,
    pub combo: bool,
    pub rank: bool,
    /// v123: how the creatures are (native/gameplay/herd_math.hpp; all 0: as the game made them).
    pub beasts: [u8; 16],
    /// v125 Blizzard: frozen instead of in a bubble, and thawed in so many tenths of a second. 0: bubbles.
    pub ice: u8,
}

impl Default for Rules {
    fn default() -> Self {
        Rules { team: false, bubble: 1, limit: 3, bounce: true, twins: true, exit: true, combo: true, rank: true, beasts: [0; 16], ice: 0 }
    }
}

impl Rules {
    pub fn bits(&self) -> u8 {
        self.team as u8
            | (self.bounce as u8) << 1
            | (self.twins as u8) << 2
            | (self.exit as u8) << 3
            | (self.combo as u8) << 4
            | (self.rank as u8) << 5
    }
    pub fn from_wire(bits: u8, bubble: u8, limit: u8) -> Option<Rules> {
        (bits < 64 && bubble <= 2).then_some(Rules {
            team: bits & 1 != 0,
            bubble,
            limit,
            bounce: bits & 2 != 0,
            twins: bits & 4 != 0,
            exit: bits & 8 != 0,
            combo: bits & 16 != 0,
            rank: bits & 32 != 0,
            beasts: [0; 16],
            ice: 0,
        })
    }
    pub fn with_beasts(self, beasts: [u8; 16]) -> Rules { Rules { beasts, ..self } }
    pub fn with_ice(self, ice: u8) -> Rules { Rules { ice: ice.min(100), ..self } }
}

#[derive(Clone, Copy, Debug)]
pub struct Bubble {
    pub pos: [f32; 3],
    /// The last safe ground: where I come out if the partner is gone.
    safe: [f32; 3],
    since: f64,
    last: f64,
    held_since: Option<f64>,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum TwinState {
    #[default]
    None = 0,
    Locked = 1,
    Open = 2,
    Taken = 3,
}

/// What the proxy needs each frame.
#[derive(Clone, Copy, Debug)]
pub struct TeamView {
    pub rules: Rules,
    /// The partner is in my level and answering.
    pub partner_here: bool,
    pub me_down: bool,
    pub partner_down: bool,
    pub exit_closed: bool,
    pub bounce: bool,
    /// Bubbles left in this level (255: no limit).
    pub left: u8,
    /// Times both were down in this level.
    pub falls: u8,
    /// Holding jump to give up, 0..1.
    pub hold: f32,
    /// Ice: how far the frozen one is thawed, 0..1 (whichever of us that is).
    pub thaw: f32,
    pub bubble: [f32; 3],
    pub twins: [(u32, TwinState); TWINS],
}

#[derive(Clone, Debug, Default)]
pub struct Team {
    mine: Rules,
    theirs: Option<Rules>,
    sent: Option<Rules>,
    bubble: Option<Bubble>,
    /// Bubbles I used since I loaded this level; the partner's count comes with their presence.
    pub used: u8,
    falls: u8,
    /// I freed the partner: their presence may say "down" for a moment longer.
    freed_at: Option<f64>,
    partner_down_since: Option<f64>,
    thaw: f32,
    ticked: f64,
    was_dying: bool,
    /// The death under way was asked for by the rules: it isn't a new event.
    die_asked: bool,
    twins: Vec<u32>,
    twins_paid: bool,
}

/// The same on both PCs: presents on a trail, spread as far apart as they go.
pub fn pick_twins(start: [f32; 3], level: &Level) -> Vec<u32> {
    let presents: Vec<(u32, [f32; 3])> =
        level.items.iter().filter(|t| t.kind == ElemKind::Present).map(|t| (t.index, t.pos)).collect();
    let trail: Vec<(u32, [f32; 3])> = presents
        .iter()
        .filter(|(i, p)| presents.iter().any(|(j, q)| j != i && dist(*p, *q) < TRAIL))
        .copied()
        .collect();
    let mut taken = vec![start];
    let mut out = Vec::new();
    while out.len() < TWINS {
        let mut best: Option<(u32, [f32; 3], f32)> = None;
        for &(i, p) in &trail {
            let d = taken.iter().map(|q| dist(p, *q)).fold(f32::MAX, f32::min);
            if d >= TWIN_APART && best.map_or(true, |b| d > b.2) {
                best = Some((i, p, d));
            }
        }
        let Some((i, p, _)) = best else { break };
        out.push(i);
        taken.push(p);
    }
    out
}

/// The bubble's next place: up first, then after the partner, stopping a little short.
pub fn float(at: [f32; 3], partner: [f32; 3], age: f64, dt: f32) -> [f32; 3] {
    let (dx, dz) = (partner[0] - at[0], partner[2] - at[2]);
    let h = (dx * dx + dz * dz).sqrt();
    if age < BUBBLE_RISE_SECS {
        // Fallen right beside the partner: off to the side first, or it would free itself.
        let away = if h < BUBBLE_KEEPS { 3.0 * dt } else { 0.0 };
        let (ux, uz) = if h > 0.05 { (dx / h, dz / h) } else { (1.0, 0.0) };
        return [at[0] - ux * away, at[1] + 1.2 * dt, at[2] - uz * away];
    }
    let mut out = at;
    if h > BUBBLE_KEEPS {
        let step = (((h - BUBBLE_KEEPS) * 2.5).clamp(0.5, 20.0) * dt).min(h - BUBBLE_KEEPS);
        out[0] += dx / h * step;
        out[2] += dz / h * step;
    }
    let dy = partner[1] + 0.8 - at[1];
    let most = (dy.abs() * 3.0).clamp(0.3, 15.0) * dt;
    out[1] += dy.clamp(-most, most);
    out
}

/// Near enough to thaw somebody.
fn beside(a: [f32; 3], b: [f32; 3]) -> bool {
    ((a[0] - b[0]).powi(2) + (a[2] - b[2]).powi(2)).sqrt() < THAW_NEAR && (a[1] - b[1]).abs() < TOUCH_HEIGHT
}

impl Team {
    /// A new session, or none: nobody's rules but mine.
    pub fn new_session(&mut self) {
        self.theirs = None;
        self.sent = None;
        self.freed_at = None;
        self.partner_down_since = None;
    }
    pub fn new_level(&mut self, start: [f32; 3], level: Option<&Level>) {
        self.bubble = None;
        self.used = 0;
        self.falls = 0;
        self.thaw = 0.0;
        self.was_dying = false;
        self.die_asked = false;
        self.twins_paid = false;
        self.twins = level.map(|l| pick_twins(start, l)).unwrap_or_default();
    }
    pub fn down(&self) -> bool { self.bubble.is_some() }
    /// The level is over: no more bubble.
    pub fn level_over(&mut self) { self.bubble = None; }
    pub fn twins(&self) -> &[u32] { &self.twins }
}

impl Core {
    /// My own co-op settings (they count for both while I lead).
    pub fn set_rules(&mut self, r: Rules) { self.team.mine = r; }

    /// The rules in force.
    pub fn rules(&self) -> Rules {
        if self.state != State::Connected {
            Rules::default()
        } else if self.leader {
            self.team.mine
        } else {
            self.team.theirs.unwrap_or_default()
        }
    }

    /// The partner is in my level, playing.
    pub(crate) fn partner_here(&self) -> bool {
        self.state == State::Connected
            && self.inp.in_level
            && self.inp.now - self.last_heard < HERE_SECS
            && self.partner_last.as_ref().is_some_and(|p| p.in_level && p.at == self.inp.at)
    }

    fn partner_down(&self) -> bool {
        self.partner_here() && self.team.freed_at.is_none() && self.partner_last.as_ref().is_some_and(|p| p.down)
    }

    fn bubbles_left(&self, r: &Rules) -> u8 {
        if r.bubble == 2 {
            return 255;
        }
        let theirs = if self.partner_here() { self.partner_last.as_ref().map_or(0, |p| p.used) } else { 0 };
        r.limit.saturating_sub(self.team.used.saturating_add(theirs))
    }

    /// Santa is about to die (a hit, a pit). true: a bubble takes him instead. `safe`: solid ground nearby.
    pub fn fell(&mut self, safe: [f32; 3]) -> bool {
        if self.team.down() {
            return true;
        }
        let r = self.rules();
        let dying = self.partner_last.as_ref().is_some_and(|p| p.dying);
        if !r.team || r.bubble == 0 || !self.partner_here() || self.partner_down() || dying || self.inp.dying || self.bubbles_left(&r) == 0 {
            return false;
        }
        let now = self.inp.now;
        self.team.used = self.team.used.saturating_add(1);
        self.team.thaw = 0.0;
        let up = if r.ice > 0 { 0.0 } else { 0.5 };
        self.team.bubble = Some(Bubble { pos: [safe[0], safe[1] + up, safe[2]], safe, since: now, last: now, held_since: None });
        self.last_presence = -10.0; // tell the partner at once
        let left = self.bubbles_left(&r);
        self.log(format!("{} ({})", if r.ice > 0 { "frozen" } else { "in a bubble" }, if left == 255 { "no limit".into() } else { format!("{left} left") }));
        true
    }

    /// I bounced off the partner's head.
    pub fn bounced(&mut self) {
        if self.state == State::Connected && !self.inp.loopback {
            let at = self.inp.at;
            self.send(Body::Bounce { at });
        }
    }

    pub fn team_view(&self) -> TeamView {
        let r = self.rules();
        let here = self.partner_here();
        let pdown = self.partner_down();
        let me = self.inp.feet;
        let them = self.partner_last.as_ref().map_or([f32::MAX; 3], |p| p.pos);
        let both = here && !pdown && !self.team.down();
        let mut twins = [(u32::MAX, TwinState::None); TWINS];
        if r.team && r.twins {
            for (out, &i) in twins.iter_mut().zip(&self.team.twins) {
                let Some(t) = self.level.as_ref().and_then(|l| l.items.iter().find(|t| t.index == i)) else { continue };
                let close = both && dist(me, t.pos) < TWIN_NEAR && dist(them, t.pos) < TWIN_NEAR;
                *out = (i, if t.had { TwinState::Taken } else if close || !here { TwinState::Open } else { TwinState::Locked });
            }
        }
        let at_gate = self.inp.gate.is_some_and(|g| both && dist(me, g) < EXIT_NEAR && dist(them, g) < EXIT_NEAR);
        TeamView {
            rules: r,
            partner_here: here,
            me_down: self.team.down(),
            partner_down: pdown,
            exit_closed: r.team && r.exit && here && self.inp.gate.is_some() && !at_gate,
            bounce: r.team && r.bounce && here && !pdown && !self.team.down(),
            left: self.bubbles_left(&r),
            falls: self.team.falls,
            hold: self
                .team
                .bubble
                .and_then(|b| b.held_since)
                .map_or(0.0, |t| ((self.inp.now - t) / GIVE_UP_SECS).clamp(0.0, 1.0) as f32),
            thaw: if self.team.down() || pdown { self.team.thaw } else { 0.0 },
            bubble: self.team.bubble.map_or([0.0; 3], |b| b.pos),
            twins,
        }
    }

    /// Once a frame, after the messages were handled (also when not connected: a bubble must end).
    pub(crate) fn team_tick(&mut self) {
        let now = self.inp.now;
        let dt = (now - self.team.ticked).clamp(0.0, 0.1) as f32;
        self.team.ticked = now;
        let ice = self.rules().ice;
        if self.state == State::Connected && self.leader && self.team.sent != Some(self.team.mine) {
            let r = self.team.mine;
            self.team.sent = Some(r);
            if !self.inp.loopback {
                self.send(Body::Rules(r));
            }
        }
        if let Some(t) = self.team.freed_at {
            if now - t > 2.0 || self.partner_last.as_ref().map_or(true, |p| !p.down) {
                self.team.freed_at = None;
            }
        }
        let pdown = self.partner_down();
        if !pdown {
            self.team.partner_down_since = None;
        } else if self.team.partner_down_since.is_none() {
            self.team.partner_down_since = Some(now);
            let n = self.name.clone();
            self.team.thaw = 0.0;
            self.notify(if ice > 0 { format!("{n} is frozen - go and stand beside them!") } else { format!("{n} is in a bubble - go and touch it!") }, 4.0);
        }

        // My own death, seen from the game: with the partner in a bubble that was the team's last one standing.
        let dying = self.inp.in_level && self.inp.dying;
        if dying && !self.team.was_dying {
            if !self.team.die_asked && pdown {
                self.both_down();
                let at = self.inp.at;
                self.send(Body::BothDown { at });
            }
            self.team.die_asked = false;
            self.team.bubble = None;
        }
        self.team.was_dying = dying;

        if let Some(mut b) = self.team.bubble {
            let dt = ((now - b.last).clamp(0.0, 0.1)) as f32;
            b.last = now;
            let age = now - b.since;
            if !self.inp.in_level {
                self.team.bubble = None;
            } else if !self.partner_here() {
                self.team.bubble = None;
                self.out.push_back(Cmd::Unbubble { pos: b.safe, yaw: self.inp.yaw });
                self.log("the partner is gone: out of the bubble".into());
            } else if pdown {
                // Both fell at the same moment. One life, and the leader's game pays it.
                if self.leader {
                    self.team.bubble = None;
                    self.team.die_asked = true;
                    self.both_down();
                    let at = self.inp.at;
                    self.send(Body::BothDown { at });
                    self.out.push_back(Cmd::Die);
                } else {
                    self.team.bubble = Some(b);
                }
            } else {
                b.held_since = if self.inp.jump_held && age > 0.5 { b.held_since.or(Some(now)) } else { None };
                let them = self.partner_last.as_ref().map_or(b.pos, |p| p.pos);
                if ice > 0 {
                    // (Their own game decides; this is what I see of it.)
                    let near = self.partner_last.as_ref().is_some_and(|p| !p.airborne) && beside(b.pos, them);
                    self.thaw(near, ice, dt);
                    self.team.thaw = self.team.thaw.min(0.99);
                } else {
                    b.pos = float(b.pos, them, age, dt);
                }
                self.team.bubble = Some(b);
                if b.held_since.is_some_and(|t| now - t >= GIVE_UP_SECS) {
                    self.team.bubble = None;
                    self.team.die_asked = true;
                    self.out.push_back(Cmd::Die);
                    self.log("gave up in the bubble".into());
                } else if self.inp.loopback && age > 4.0 {
                    self.team.bubble = None; // playing with my own echo: nobody else can free me
                    self.out.push_back(Cmd::Unbubble { pos: b.safe, yaw: self.inp.yaw });
                }
            }
        } else if pdown && !dying && ice > 0 {
            let them = self.partner_last.as_ref().map_or([f32::MAX; 3], |p| p.pos);
            let near = !self.inp.airborne && beside(them, self.inp.feet);
            self.thaw(near, ice, dt);
            if self.team.thaw >= 1.0 {
                self.free_partner(them);
            }
        } else if pdown && !dying && !self.inp.airborne {
            // Touching the partner's bubble, as I see it.
            let long = self.team.partner_down_since.is_some_and(|t| now - t >= TOUCH_AFTER);
            if let (true, Some(p)) = (long, self.view()) {
                let me = self.inp.feet;
                let h = ((p[0] - me[0]).powi(2) + (p[2] - me[2]).powi(2)).sqrt();
                if h < TOUCH && (p[1] - me[1]).abs() < TOUCH_HEIGHT {
                    self.free_partner(p);
                }
            }
        }

        // All twin presents together: a life for the team (the leader holds the pool).
        let r = self.rules();
        if r.team && r.twins && !self.team.twins_paid && !self.team.twins.is_empty() && self.partner_here() {
            let all = self.level.as_ref().is_some_and(|l| {
                self.team.twins.iter().all(|i| l.items.iter().any(|t| t.index == *i && t.had))
            });
            if all {
                self.team.twins_paid = true;
                if self.leader {
                    self.pending_delta += 1;
                }
                self.notify("All twin presents found - an extra life!".into(), 5.0);
                let pos = self.inp.feet;
                self.out.push_back(Cmd::Sound { name: "Player_Extralife", pos });
            }
        }
    }

    fn thaw(&mut self, near: bool, ice: u8, dt: f32) {
        let step = dt * 10.0 / f32::from(ice.max(1));
        self.team.thaw = (self.team.thaw + if near { step } else { -0.5 * step }).clamp(0.0, 1.0);
    }

    /// I got the partner out (`p`: where they are).
    fn free_partner(&mut self, p: [f32; 3]) {
        self.team.freed_at = Some(self.inp.now);
        self.team.thaw = 0.0;
        let (at, yaw, pos) = (self.inp.at, self.inp.yaw, self.inp.feet);
        self.send(Body::Free { at, pos, yaw });
        self.out.push_back(Cmd::Sound { name: "Player_Respawn", pos: p });
        let n = self.name.clone();
        self.log(format!("freed {n}"));
    }

    fn both_down(&mut self) {
        self.team.falls = self.team.falls.saturating_add(1);
        self.notify("Both down - back to the checkpoint".into(), 4.0);
        self.log("both down: one life".into());
    }

    /// A Team message from the partner (the level was checked).
    pub(crate) fn team_message(&mut self, body: Body) {
        match body {
            Body::Rules(r) if !self.leader => {
                let was = self.rules().team;
                self.team.theirs = Some(r);
                self.log(format!("the leader's rules: {r:?}"));
                if r.team != was {
                    let n = self.name.clone();
                    self.notify(format!("{n} picked the {} style", if r.team { "Team" } else { "Standard" }), 5.0);
                }
            }
            Body::Free { pos, yaw, .. } => {
                if let Some(b) = self.team.bubble.take() {
                    // Out of a bubble where the partner stands; out of the ice where I froze, looking where I looked.
                    let ice = self.rules().ice > 0;
                    self.team.thaw = 0.0;
                    self.out.push_back(if ice { Cmd::Unbubble { pos: b.pos, yaw: self.inp.yaw } } else { Cmd::Unbubble { pos, yaw } });
                    let n = self.name.clone();
                    self.notify(format!("{n} got you out!"), 3.0);
                }
            }
            Body::BothDown { .. } => {
                if self.team.bubble.take().is_some() {
                    self.both_down();
                    self.out.push_back(Cmd::Respawn);
                }
            }
            Body::Bounce { .. } => self.out.push_back(Cmd::Bounced),
            _ => {}
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::proto::Where;

    #[test]
    fn rules_travel_as_bits() {
        for bits in 0..64u8 {
            for bubble in 0..3 {
                let r = Rules::from_wire(bits, bubble, 3).unwrap();
                assert_eq!(r.bits(), bits);
            }
        }
        assert!(Rules::from_wire(64, 0, 3).is_none() && Rules::from_wire(0, 3, 3).is_none());
        assert!(!Rules::default().team, "Standard unless picked");
    }

    #[test]
    fn twins_are_on_trails_and_far_apart() {
        let mut e = Vec::new();
        for (i, x) in [3.0f32, 6.0, 60.0, 63.0, 120.0, 123.0, 180.0, 183.0].iter().enumerate() {
            e.push((i as u32, ElemKind::Present, [*x, 0.0, 0.0], false));
        }
        e.push((50, ElemKind::Present, [300.0, 0.0, 0.0], false)); // alone: not on a trail
        let l = Level::new(Where::default(), [0.0; 3], &e);
        let t = pick_twins([0.0; 3], &l);
        assert_eq!(t.len(), 3);
        assert!(!t.contains(&50) && !t.contains(&0) && !t.contains(&1), "{t:?}");
        assert_eq!(t[0], 7, "the far end first");
        assert!(pick_twins([0.0; 3], &Level::new(Where::default(), [0.0; 3], &[])).is_empty());
    }

    #[test]
    fn the_bubble_comes_near_but_not_all_the_way() {
        let mut p = [0.0, -5.0, 0.0];
        for k in 0..600 {
            p = float(p, [30.0, 2.0, 10.0], k as f64 / 60.0, 1.0 / 60.0);
        }
        let h = ((p[0] - 30.0f32).powi(2) + (p[2] - 10.0f32).powi(2)).sqrt();
        assert!((h - BUBBLE_KEEPS).abs() < 0.1, "{h}");
        assert!((p[1] - 2.8).abs() < 0.1, "{}", p[1]);
    }
}
