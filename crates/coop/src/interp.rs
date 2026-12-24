//! The partner's movement: unreliable presence filtered by sequence and drawn a little in the past,
//! between the two samples around that time (ported from v11's `coop_proto.hpp`).

use std::collections::VecDeque;

/// Presence comes unreliably: anything not newer than the last one is dropped (sequence numbers wrap).
#[derive(Clone, Debug, Default)]
pub struct SeqFilter {
    last: Option<u32>,
}

impl SeqFilter {
    pub fn accept(&mut self, s: u32) -> bool {
        if let Some(last) = self.last {
            if (s.wrapping_sub(last) as i32) <= 0 {
                return false;
            }
        }
        self.last = Some(s);
        true
    }
}

/// A jump of more than 15 m between two samples is a teleport (respawn, travel): no sliding through.
const TELEPORT_SQ: f32 = 15.0 * 15.0;

#[derive(Clone, Debug, Default)]
pub struct Sample {
    pub t: f64,
    pub pos: [f32; 3],
    /// Degrees (forward = (sin yaw, cos yaw)).
    pub yaw: f32,
    /// The packed bone pose (empty: none).
    pub pose: Vec<u8>,
    /// v122: the moving piece they stand on, and where on it (in its own frame).
    pub board: Option<(u16, [f32; 3])>,
}

/// The partner at a moment: place and facing mixed between two samples, and both poses with the mix.
#[derive(Clone, Debug, PartialEq)]
pub struct At<'a> {
    pub pos: [f32; 3],
    pub yaw: f32,
    pub pose_a: &'a [u8],
    pub pose_b: &'a [u8],
    pub f: f32,
    pub board: Option<(u16, [f32; 3])>,
}

#[derive(Clone, Debug, Default)]
pub struct Trail {
    pts: VecDeque<Sample>,
}

fn one(s: &Sample) -> At<'_> { At { pos: s.pos, yaw: s.yaw, pose_a: &s.pose, pose_b: &s.pose, f: 0.0, board: s.board } }

pub(crate) fn mix_yaw(a: f32, b: f32, f: f32) -> f32 {
    let d = (b - a + 540.0).rem_euclid(360.0) - 180.0; // the short way round
    a + d * f
}

impl Trail {
    pub fn add(&mut self, t: f64, p: [f32; 3]) { self.add_sample(Sample { t, pos: p, ..Sample::default() }); }
    pub fn add_sample(&mut self, s: Sample) {
        if matches!(self.pts.back(), Some(b) if s.t <= b.t) {
            return;
        }
        self.pts.push_back(s);
        while self.pts.len() > 64 {
            self.pts.pop_front();
        }
    }
    pub fn clear(&mut self) { self.pts.clear(); }
    pub fn is_empty(&self) -> bool { self.pts.is_empty() }

    pub fn at(&self, t: f64) -> Option<[f32; 3]> { self.sample(t).map(|s| s.pos) }

    pub fn sample(&self, t: f64) -> Option<At<'_>> {
        let first = self.pts.front()?;
        if t <= first.t {
            return Some(one(first));
        }
        for w in 1..self.pts.len() {
            let b = &self.pts[w];
            if t > b.t {
                continue;
            }
            let a = &self.pts[w - 1];
            let f = ((t - a.t) / (b.t - a.t).max(1e-6)) as f32;
            let d = [b.pos[0] - a.pos[0], b.pos[1] - a.pos[1], b.pos[2] - a.pos[2]];
            if d[0] * d[0] + d[1] * d[1] + d[2] * d[2] > TELEPORT_SQ {
                return Some(one(if f < 0.5 { a } else { b }));
            }
            return Some(At {
                pos: [a.pos[0] + d[0] * f, a.pos[1] + d[1] * f, a.pos[2] + d[2] * f],
                yaw: mix_yaw(a.yaw, b.yaw, f),
                pose_a: &a.pose,
                pose_b: &b.pose,
                f,
                board: match (a.board, b.board) {
                    (Some((i, p)), Some((j, q))) if i == j => Some((i, [0, 1, 2].map(|k| p[k] + (q[k] - p[k]) * f))),
                    _ => None,
                },
            });
        }
        self.pts.back().map(one)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn seq_filter() {
        let mut f = SeqFilter::default();
        assert!(f.accept(5) && !f.accept(5) && !f.accept(3) && f.accept(6));
        let mut w = SeqFilter::default();
        w.accept(0xFFFF_FFFE);
        assert!(w.accept(1), "wraps");
    }

    #[test]
    fn trail_interpolates_but_not_through_teleports() {
        let mut t = Trail::default();
        t.add(1.0, [0.0; 3]);
        t.add(1.1, [1.0, 0.0, 0.0]);
        t.add(1.2, [40.0, 0.0, 0.0]);
        t.add(1.15, [9.0, 9.0, 9.0]); // older than the last: ignored
        assert!((t.at(1.05).unwrap()[0] - 0.5).abs() < 1e-4);
        assert_eq!(t.at(1.13).unwrap()[0], 1.0);
        assert_eq!(t.at(1.19).unwrap()[0], 40.0);
        assert_eq!(t.at(5.0).unwrap()[0], 40.0);
        assert_eq!(t.at(0.0).unwrap()[0], 0.0);
        assert!(Trail::default().at(1.0).is_none());
    }

    #[test]
    fn trail_mixes_yaw_the_short_way_and_hands_both_poses() {
        let mut t = Trail::default();
        t.add_sample(Sample { t: 0.0, pos: [0.0; 3], yaw: 350.0, pose: vec![1], board: Some((7, [0.0, 1.0, 0.0])) });
        t.add_sample(Sample { t: 1.0, pos: [1.0, 0.0, 0.0], yaw: 10.0, pose: vec![2], board: Some((7, [2.0, 1.0, 0.0])) });
        let s = t.sample(0.25).unwrap();
        assert!((s.yaw - 355.0).abs() < 1e-3, "{}", s.yaw);
        assert_eq!((s.pose_a, s.pose_b), (&[1u8][..], &[2u8][..]));
        assert!((s.f - 0.25).abs() < 1e-6);
        assert_eq!(s.board, Some((7, [0.5, 1.0, 0.0])), "on the same platform: mixed on it");
        assert_eq!(t.sample(5.0).unwrap().pose_a, &[2u8][..]);
    }
}
