//! v123: the creatures of a level, shared.
//!
//! - **On its path** a creature goes by "state + time" in both games. The leader's are the measure: once a second they are told, and
//!   the proxy brings the other game's in step (`Walk`).
//! - **After a player** (off its path, diving, sliding at them) it belongs to that player's game, which thinks for it. That game
//!   tells where it is, twenty times a second (`Beast`); the other game shows it as a puppet, a little in the past like the partner.
//!   Both want the same one: the leader's word counts.
//! - **Given back**: when it is on its path again its owner tells how it goes on, and both games walk it by themselves again.
//! - What is done to one (a hit, a parry) and what it does (an attack on the ground, a snowball) travels as a `Tell`, which only the
//!   proxies understand.

use std::collections::BTreeMap;
use std::collections::VecDeque;

use crate::core::{Cmd, Core, DRAW_DELAY};
use crate::interp::{mix_yaw, SeqFilter};
use crate::proto::{Beast, Body, Tell, Walk, MAX_BEASTS, MAX_WALKS};

pub const HERD_EVERY: f64 = 0.05;
/// The walkers are compared this often.
pub const WALKS_EVERY: f64 = 1.0;
/// Not a word about a puppet for this long: its owner is gone, it goes back to its path.
const SILENT: f64 = 1.5;
/// Further than this between two samples it was put there: no sliding through.
const JUMP: f32 = 6.0;

#[derive(Clone, Debug, Default)]
struct Puppet {
    heard: f64,
    trail: VecDeque<(f64, Beast)>,
    /// Its owner gave it back: from then on it walks by itself.
    over: Option<(f64, Walk)>,
}

#[derive(Clone, Debug, Default)]
pub struct Herd {
    mine: Vec<Beast>,
    theirs: BTreeMap<u16, Puppet>,
    /// Given back in their message number so: older ones about it come too late.
    closed: BTreeMap<u16, u32>,
    seq: u32,
    seq_in: SeqFilter,
    sent_at: f64,
    walks_at: f64,
    /// Those I told of last, to see which I let go.
    told: Vec<u16>,
}

impl Herd {
    pub(crate) fn clear(&mut self) {
        let (seq, seq_in) = (self.seq, std::mem::take(&mut self.seq_in));
        *self = Herd { seq, seq_in, sent_at: -100.0, walks_at: -100.0, ..Herd::default() };
    }
    pub fn owns(&self, index: u16) -> bool { self.mine.iter().any(|b| b.index == index) }
    pub fn puppet(&self, index: u16) -> bool { self.theirs.contains_key(&index) }
}

impl Puppet {
    fn at(&self, t: f64) -> Option<Beast> {
        let first = self.trail.front()?;
        if t <= first.0 {
            return Some(first.1);
        }
        for w in 1..self.trail.len() {
            let (tb, b) = self.trail[w];
            if t > tb {
                continue;
            }
            let (ta, a) = self.trail[w - 1];
            let f = ((t - ta) / (tb - ta).max(1e-6)) as f32;
            let d = [0, 1, 2].map(|k| b.pos[k] - a.pos[k]);
            if d.iter().map(|x| x * x).sum::<f32>() > JUMP * JUMP {
                return Some(if f < 0.5 { a } else { b });
            }
            return Some(Beast { pos: [0, 1, 2].map(|k| a.pos[k] + d[k] * f), yaw: mix_yaw(a.yaw, b.yaw, f).rem_euclid(360.0), ..a });
        }
        self.trail.back().map(|x| x.1)
    }
}

impl Core {
    /// The creatures this game thinks for now. Before `frame`.
    pub fn set_herd(&mut self, mine: &[Beast]) {
        self.herd.mine.clear();
        self.herd.mine.extend_from_slice(&mine[..mine.len().min(MAX_BEASTS)]);
    }

    /// The partner's creatures now, to be shown here.
    pub fn puppets(&self) -> Vec<Beast> {
        if !self.partner_here() {
            return Vec::new();
        }
        let t = self.inp.now - DRAW_DELAY;
        self.herd.theirs.values().filter_map(|p| p.at(t)).collect()
    }

    fn beaten(&self, index: u16) -> bool { self.level.as_ref().is_some_and(|l| l.items.iter().any(|t| t.index == u32::from(index) && t.had)) }

    /// Something was done to a creature here, or one did something: the partner's game hears of it.
    pub fn tell(&mut self, t: Tell) {
        if self.partner_here() && !self.inp.loopback {
            let at = self.inp.at;
            self.send(Body::Tell { at, tell: t });
        }
    }

    /// The answer to `Cmd::ReadWalks`: `freed` = this one goes back to its path, else how all of them walk.
    pub fn walks(&mut self, list: &[Walk], freed: bool) {
        if !self.partner_here() || self.inp.loopback {
            return;
        }
        let (at, seq) = (self.inp.at, self.herd.seq);
        for part in list.chunks(MAX_WALKS) {
            self.send(Body::Walks { at, seq, freed, list: part.to_vec() });
        }
    }

    /// Once a frame, while connected.
    pub(crate) fn herd_tick(&mut self) {
        let now = self.inp.now;
        if self.inp.loopback {
            return;
        }
        if !self.partner_here() {
            if !self.herd.theirs.is_empty() || !self.herd.told.is_empty() {
                self.herd.clear();
            }
            return;
        }
        // Theirs: gone quiet, or walking by itself again (as seen a little in the past, so it doesn't jump).
        let mut freed = Vec::new();
        let mut lost = Vec::new();
        self.herd.theirs.retain(|&i, p| {
            if let Some((t, w)) = p.over {
                if now - DRAW_DELAY >= t {
                    freed.push(w);
                    return false;
                }
                return true;
            }
            if now - p.heard > SILENT {
                lost.push(i);
                return false;
            }
            true
        });
        if !freed.is_empty() {
            self.out.push_back(Cmd::Walks { list: freed, freed: true });
        }
        for i in lost {
            self.log(format!("creature #{i}: nothing heard of it any more, back to its path"));
        }
        // Mine, but not one the leader has as well.
        if !self.leader {
            let h = &mut self.herd;
            h.mine.retain(|b| !h.theirs.contains_key(&b.index));
        }
        if now - self.herd.sent_at >= HERD_EVERY {
            let list = self.herd.mine.clone();
            let gone: Vec<u16> = self.herd.told.iter().copied().filter(|i| !list.iter().any(|b| b.index == *i) && !self.herd.theirs.contains_key(i)).collect();
            if !list.is_empty() {
                self.herd.sent_at = now;
                self.herd.seq = self.herd.seq.wrapping_add(1);
                let (at, seq) = (self.inp.at, self.herd.seq);
                self.herd.told = list.iter().map(|b| b.index).collect();
                self.send(Body::Herd { at, seq, list });
            } else {
                self.herd.told.clear();
            }
            for i in gone {
                self.out.push_back(Cmd::ReadWalks { only: Some(i) });
            }
        }
        if self.leader && !self.inp.paused && !self.partner_paused() && now - self.herd.walks_at >= WALKS_EVERY {
            self.herd.walks_at = now;
            self.out.push_back(Cmd::ReadWalks { only: None });
        }
    }

    /// The level and the run were checked.
    pub(crate) fn herd_message(&mut self, body: Body) {
        let now = self.inp.now;
        match body {
            Body::Herd { seq, list, .. } => {
                if !self.herd.seq_in.accept(seq) {
                    return;
                }
                for b in list {
                    if self.leader && self.herd.owns(b.index) {
                        continue; // both noticed their player at the same moment: they will hear that I have it
                    }
                    if self.beaten(b.index) {
                        continue; // they haven't heard yet
                    }
                    if self.herd.closed.get(&b.index).is_some_and(|&c| (seq.wrapping_sub(c) as i32) <= 0) {
                        continue;
                    }
                    self.herd.closed.remove(&b.index);
                    let p = self.herd.theirs.entry(b.index).or_default();
                    p.heard = now;
                    p.over = None;
                    if p.trail.back().map_or(true, |x| now > x.0) {
                        p.trail.push_back((now, b));
                    }
                    while p.trail.len() > 16 {
                        p.trail.pop_front();
                    }
                }
            }
            Body::Walks { seq, freed, list, .. } => {
                if freed {
                    for w in list {
                        self.herd.closed.insert(w.index, seq);
                        if let Some(p) = self.herd.theirs.get_mut(&w.index) {
                            p.over = Some((now, w));
                        } else if !self.herd.owns(w.index) {
                            self.out.push_back(Cmd::Walks { list: vec![w], freed: true });
                        }
                    }
                } else if !self.leader {
                    let list: Vec<Walk> = list.into_iter().filter(|w| !self.herd.owns(w.index) && !self.herd.puppet(w.index)).collect();
                    if !list.is_empty() {
                        self.out.push_back(Cmd::Walks { list, freed: false });
                    }
                }
            }
            Body::Tell { tell, .. } => self.out.push_back(Cmd::Tell(tell)),
            _ => {}
        }
    }

    /// Beaten (by either): nobody's any more.
    pub(crate) fn herd_gone(&mut self, index: u32) {
        if let Ok(i) = u16::try_from(index) {
            self.herd.theirs.remove(&i);
            self.herd.told.retain(|&x| x != i);
        }
    }

    pub fn herd(&self) -> &Herd { &self.herd }
    pub(crate) fn herd_reset(&mut self) {
        self.herd = Herd::default();
        self.herd.clear();
    }
}
