//! The current level's shared elements (presents, checkpoints, creatures, extra lives), by element
//! index: both PCs load the same level file, so the same element has the same index on both.

use crate::proto::{ElemKind, Where};

#[derive(Clone, Debug)]
pub struct Tracked {
    pub index: u32,
    pub kind: ElemKind,
    /// Where the element was when the level was read (creatures walk away from it).
    pub pos: [f32; 3],
    /// Its "consumed" bit as last seen (or as we set it for the partner).
    pub had: bool,
    /// Checkpoints: the place on the route from the start (-1 for the others).
    pub order: i32,
}

#[derive(Clone, Debug)]
pub struct Level {
    pub at: Where,
    pub items: Vec<Tracked>,
    /// The furthest checkpoint (route order) that set my respawn point.
    pub my_furthest: i32,
    /// v122: that checkpoint, and where the one who reached it stood.
    pub stood: Option<(u32, [f32; 3], f32)>,
}

pub fn dist(a: [f32; 3], b: [f32; 3]) -> f32 {
    let d = [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
    (d[0] * d[0] + d[1] * d[1] + d[2] * d[2]).sqrt()
}

/// Checkpoints in route order: from the start, the nearest one not taken yet, then the nearest to
/// that, ... `order[i]` = the place of checkpoint `i` on that walk.
pub fn checkpoint_order(start: [f32; 3], cps: &[[f32; 3]]) -> Vec<i32> {
    let mut order = vec![-1; cps.len()];
    let mut at = start;
    for k in 0..cps.len() {
        let mut best: Option<(usize, f32)> = None;
        for (i, c) in cps.iter().enumerate() {
            if order[i] >= 0 {
                continue;
            }
            let d = dist(*c, at);
            if best.map_or(true, |(_, bd)| d < bd) {
                best = Some((i, d));
            }
        }
        let (b, _) = best.expect("one left");
        order[b] = k as i32;
        at = cps[b];
    }
    order
}

/// The partner reached a checkpoint: my respawn moves there only if it is further along than mine.
pub fn moves_respawn(partner_order: i32, my_furthest: i32) -> bool {
    partner_order > my_furthest
}

/// How far the partner's message may be from my copy of the element and still be the same one.
/// By index: creatures wander (generous); the others never move. Nearest-by-place fallback: tight.
fn reach(kind: ElemKind) -> (f32, f32) {
    match kind {
        ElemKind::Present | ElemKind::ExtraLife => (1.5, 1.5),
        ElemKind::Checkpoint => (12.0, 12.0), // a checkpoint message carries where the partner stood
        ElemKind::Creature => (60.0, 6.0),
    }
}

impl Level {
    pub fn new(at: Where, start: [f32; 3], elems: &[(u32, ElemKind, [f32; 3], bool)]) -> Level {
        let mut items: Vec<Tracked> =
            elems.iter().map(|&(index, kind, pos, had)| Tracked { index, kind, pos, had, order: -1 }).collect();
        let which: Vec<usize> = (0..items.len()).filter(|&k| items[k].kind == ElemKind::Checkpoint).collect();
        let cps: Vec<[f32; 3]> = which.iter().map(|&k| items[k].pos).collect();
        for (k, o) in which.iter().zip(checkpoint_order(start, &cps)) {
            items[*k].order = o;
        }
        let my_furthest =
            items.iter().filter(|t| t.kind == ElemKind::Checkpoint && t.had).map(|t| t.order).max().unwrap_or(-1);
        Level { at, items, my_furthest, stood: None }
    }

    /// The partner's element: by index, checked by where it is; else the nearest of that kind within
    /// reach (in case the game added elements of its own on one side, e.g. a creature's shots).
    pub fn find(&self, kind: ElemKind, index: u32, pos: [f32; 3]) -> Option<usize> {
        let (by_index, nearest) = reach(kind);
        if let Some(k) = self.items.iter().position(|t| t.index == index && t.kind == kind) {
            if dist(self.items[k].pos, pos) <= by_index {
                return Some(k);
            }
        }
        let mut best: Option<(usize, f32)> = None;
        for (k, t) in self.items.iter().enumerate() {
            if t.kind != kind {
                continue;
            }
            let d = dist(t.pos, pos);
            if d <= nearest && best.map_or(true, |(_, bd)| d < bd) {
                best = Some((k, d));
            }
        }
        best.map(|b| b.0)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn route_order_and_respawn_rule() {
        let order = checkpoint_order([0.0; 3], &[[100.0, 0.0, 0.0], [10.0, 0.0, 0.0], [50.0, 0.0, 0.0]]);
        assert_eq!(order, vec![2, 0, 1]);
        assert!(moves_respawn(2, 1) && !moves_respawn(0, 1) && moves_respawn(0, -1));
    }

    #[test]
    fn matching() {
        let at = Where { episode: 1, level: 1, ..Where::default() };
        let l = Level::new(
            at,
            [0.0; 3],
            &[
                (10, ElemKind::Present, [5.0, 0.0, 0.0], false),
                (11, ElemKind::Present, [6.0, 0.0, 0.0], false),
                (20, ElemKind::Checkpoint, [30.0, 0.0, 0.0], true),
                (21, ElemKind::Checkpoint, [60.0, 0.0, 0.0], false),
                (30, ElemKind::Creature, [0.0, 0.0, 50.0], false),
            ],
        );
        assert_eq!(l.my_furthest, 0);
        assert_eq!(l.items[3].order, 1);
        assert_eq!(l.find(ElemKind::Present, 11, [6.0, 0.0, 0.0]), Some(1));
        assert_eq!(l.find(ElemKind::Present, 99, [5.2, 0.0, 0.0]), Some(0), "unknown index: nearest");
        assert_eq!(l.find(ElemKind::Present, 10, [20.0, 0.0, 0.0]), None, "index elsewhere, nothing near");
        assert_eq!(l.find(ElemKind::Checkpoint, 21, [64.0, 1.0, 3.0]), Some(3), "partner stood beside it");
        assert_eq!(l.find(ElemKind::Creature, 30, [25.0, 0.0, 70.0]), Some(4), "a creature walked off");
        assert_eq!(l.find(ElemKind::Creature, 10, [5.0, 0.0, 0.0]), None, "a present's index isn't a creature");
    }
}
