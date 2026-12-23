//! v122: what keeps two games of the same level in step.
//!
//! - **Runs**: every start of a level is a run with its own number, given by the leader. The other game takes the
//!   leader's number when both are in the same level. If the leader starts the level again, the number changes and the
//!   other game starts it again too; messages of the run before count for nothing any more.
//! - **Catching up**: when two players meet in a level, each tells the other what is taken already (one of them loaded
//!   it a few seconds later, or joined in the middle).
//! - **Pause**: while one is in a menu, the other one's game stands still as well.
//! - **Moving pieces**: the leader's platforms and traps are the measure, except for the one the other player rides.

use crate::core::{Cmd, Core, State};
use crate::proto::{Body, ElemKind, Piece, MAX_LIST};

/// The moving pieces are compared this often.
pub const MOVING_EVERY: f64 = 1.0;
/// A game asked to start the level again gets this long before it is asked once more.
const RESTART_AGAIN: f64 = 5.0;
/// A level I started this short a while ago isn't started again for the leader's new number (a game over sends both back).
const JUST_STARTED: f64 = 6.0;

#[derive(Clone, Debug)]
pub struct Together {
    /// This level's run (0: none yet: the leader isn't here).
    pub(crate) run: u16,
    counter: u16,
    was_here: bool,
    moving_at: f64,
    restart_at: f64,
    began_at: f64,
    asked_at: f64,
}

impl Default for Together {
    fn default() -> Self { Together { run: 0, counter: 0, was_here: false, moving_at: -100.0, restart_at: -100.0, began_at: -100.0, asked_at: -100.0 } }
}

impl Together {
    fn next(&mut self) -> u16 {
        self.counter = self.counter.wrapping_add(1).max(1);
        self.counter
    }
}

impl Core {
    /// A level was loaded, or put back to its start.
    pub(crate) fn new_run(&mut self) {
        self.together.was_here = false;
        self.together.began_at = self.inp.now;
        self.together.run = if self.state == State::Connected && !self.leader {
            let here = self.level.as_ref().map(|l| l.at).unwrap_or_default();
            self.partner_last.as_ref().filter(|p| p.in_level && p.at.same_place(here)).map_or(0, |p| p.at.run)
        } else {
            self.together.next()
        };
        self.inp.at.run = self.together.run;
    }

    /// Playing together from now on: the leader's runs count.
    pub(crate) fn runs_begin(&mut self) {
        self.together.was_here = false;
        self.together.run = if self.leader { self.together.next() } else { 0 };
        self.inp.at.run = if self.inp.in_level { self.together.run } else { 0 };
    }

    /// The leader is in my level: their run is mine; if we shared one before, they have started again.
    pub(crate) fn meet(&mut self) {
        let Some(at) = self.partner_last.as_ref().filter(|p| p.in_level).map(|p| p.at) else { return };
        if self.leader || !self.inp.in_level || !at.same_place(self.inp.at) || at.run == 0 || at.run == self.together.run {
            return;
        }
        if self.together.run == 0 || self.inp.now - self.together.began_at < JUST_STARTED {
            self.together.was_here = false;
            self.together.run = at.run;
            self.inp.at.run = at.run;
            self.log(format!("in {}'s run {} of {}", self.name, at.run, at.label()));
        } else if self.inp.now - self.together.restart_at > RESTART_AGAIN {
            self.together.restart_at = self.inp.now;
            if self.inp.now - self.together.asked_at > RESTART_AGAIN {
                self.notify(format!("{} started the level again", self.name), 5.0);
            }
            self.log(format!("run {} is over, {}'s is {}: starting again", self.together.run, self.name, at.run));
            self.out.push_back(Cmd::Restart);
        }
    }

    /// Restart was chosen here. true: the leader's game was asked, and this one follows it.
    pub fn restart_asked(&mut self) -> bool {
        if self.leader || self.inp.loopback || !self.partner_here() {
            return false;
        }
        let at = self.inp.at;
        self.together.asked_at = self.inp.now;
        self.send(Body::AskRestart { at });
        self.log("asked the leader's game to start the level again".into());
        true
    }

    /// The partner is in a menu: this game waits for them (unless it is in one itself).
    pub fn partner_paused(&self) -> bool { self.partner_here() && self.partner_last.as_ref().is_some_and(|p| p.paused) }

    /// Once a frame, while connected.
    pub(crate) fn together_tick(&mut self) {
        let here = self.partner_here();
        if here && !self.together.was_here {
            self.send_taken(true);
            self.together.moving_at = -100.0;
        }
        self.together.was_here = here;
        if !here || self.inp.loopback || self.inp.paused || self.inp.dying || self.partner_paused() || self.inp.now - self.together.moving_at < MOVING_EVERY {
            return;
        }
        let only = if self.leader { None } else { self.inp.board.map(|b| b.0) };
        if self.leader || only.is_some() {
            self.together.moving_at = self.inp.now;
            self.out.push_back(Cmd::ReadMoving { only });
        }
    }

    /// The answer to `Cmd::ReadMoving`.
    pub fn moving(&mut self, list: &[Piece]) {
        if self.state != State::Connected || self.inp.loopback || !self.inp.in_level {
            return;
        }
        let at = self.inp.at;
        for part in list.chunks(MAX_LIST) {
            self.send(Body::Moving { at, list: part.to_vec() });
        }
    }

    pub(crate) fn together_message(&mut self, body: Body) {
        match body {
            Body::AskRestart { .. } => {
                if self.leader && self.inp.now - self.together.restart_at > 2.0 {
                    self.together.restart_at = self.inp.now;
                    self.notify(format!("{} starts the level again", self.name), 5.0);
                    self.log("the partner asked for a new start".into());
                    self.out.push_back(Cmd::Restart);
                }
            }
            Body::Taken { ask, list, .. } => {
                self.apply_taken(&list);
                if ask {
                    self.send_taken(false);
                }
            }
            Body::Moving { list, .. } => {
                let mine = self.inp.board.map(|b| b.0);
                let theirs = self.partner_last.as_ref().and_then(|p| p.board).map(|b| b.0);
                let list: Vec<Piece> = list
                    .into_iter()
                    .filter(|p| {
                        let (me, them) = (Some(p.index) == mine, Some(p.index) == theirs);
                        if self.leader { them && !me } else { !me || them }
                    })
                    .collect();
                if !list.is_empty() {
                    self.out.push_back(Cmd::Moving(list));
                }
            }
            _ => {}
        }
    }

    /// What is taken here. `ask`: I have just come into this run (or they have, as I see it): tell me yours too.
    fn send_taken(&mut self, ask: bool) {
        let Some(level) = self.level.as_ref() else { return };
        let last = level.stood;
        let list: Vec<u16> =
            level.items.iter().filter(|t| t.had && Some(t.index) != last.map(|s| s.0)).filter_map(|t| u16::try_from(t.index).ok()).collect();
        let at = self.inp.at;
        if !list.is_empty() {
            self.log(format!("{} things taken here already: told", list.len()));
        }
        let mut parts: Vec<Vec<u16>> = list.chunks(MAX_LIST).map(|p| p.to_vec()).collect();
        if parts.is_empty() && ask {
            parts.push(Vec::new());
        }
        for (k, list) in parts.into_iter().enumerate() {
            self.send(Body::Taken { at, ask: ask && k == 0, list });
        }
        if let Some((index, pos, yaw)) = last {
            self.send(Body::Element { kind: ElemKind::Checkpoint, at, index, pos, yaw });
        }
    }

    fn apply_taken(&mut self, list: &[u16]) {
        let Some(level) = self.level.as_mut() else { return };
        let (mut presents, mut others) = (0, 0);
        for &i in list {
            let Some(t) = level.items.iter_mut().find(|t| t.index == i as u32 && !t.had) else { continue };
            t.had = true;
            if t.kind == ElemKind::Present {
                presents += 1;
                self.out.push_back(Cmd::CollectPresent { index: t.index, quiet: true });
            } else {
                others += 1;
                self.out.push_back(Cmd::MarkElement { index: t.index, bits: 1 });
            }
        }
        if presents + others > 0 {
            self.log(format!("caught up: {presents} presents and {others} other things"));
        }
        if presents > 0 {
            let many = if presents == 1 { "present" } else { "presents" };
            self.notify(format!("{} had already found {presents} {many}", self.name), 4.0);
        }
    }
}
