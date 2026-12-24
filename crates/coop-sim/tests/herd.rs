//! v123: the creatures of a level belong to one game at a time, and look the same in both.

use scit_coop::{Rules, Tell, Where};
use scit_coop_sim::{test_level, Creature, NetCfg, Sim, DT};

const L12: Where = Where { episode: 1, level: 2, hard: 0, run: 0 };

fn some(from: f32) -> Vec<Creature> {
    [20u16, 21, 70, 71, 72].iter().map(|&i| Creature { index: i, pos: [i as f32, 0.0, from], speed: 2.0, after_me: false, puppet: false }).collect()
}
fn sim(net: NetCfg) -> Sim {
    let mut s = Sim::together(net);
    s.p[0].creatures = some(0.0);
    s.p[1].creatures = some(0.0);
    s.run(1.0);
    s
}
fn apart(s: &Sim, i: u16) -> f32 {
    let (a, b) = (s.p[0].creature(i).pos, s.p[1].creature(i).pos);
    ((a[0] - b[0]).powi(2) + (a[1] - b[1]).powi(2) + (a[2] - b[2]).powi(2)).sqrt()
}

#[test]
fn on_their_paths_the_leaders_are_the_measure() {
    let mut s = Sim::together(NetCfg::default());
    s.p[0].creatures = some(0.0);
    s.p[1].creatures = some(-30.0);
    s.run(1.5);
    for i in [20, 21, 70, 71, 72] {
        assert!(apart(&s, i) < 0.2, "{i}: {} m", apart(&s, i));
    }
    assert!(s.p[0].creature(20).pos[2] < 5.0, "the leader's went on as they were");
}

#[test]
fn one_that_is_after_a_player_is_a_puppet_in_the_other_game() {
    for owner in 0..2 {
        let mut s = sim(NetCfg::default());
        s.p[owner].notice(70);
        let mut worst = 0.0f32;
        for k in 0..240 {
            let c = s.p[owner].creatures.iter_mut().find(|c| c.index == 70).unwrap();
            c.pos[0] += 4.0 * DT as f32; // it runs at 4 m/s, off its path
            s.step();
            if k > 30 {
                worst = worst.max(apart(&s, 70));
            }
        }
        assert!(s.p[1 - owner].creature(70).puppet && !s.p[1 - owner].creature(70).after_me);
        assert!(worst > 0.3 && worst < 4.0 * (0.12 + 0.06 + 0.05) + 0.1, "a little in the past, no more: {worst}");
        // The others go on by themselves, in step.
        assert!(apart(&s, 71) < 0.2 && !s.p[1 - owner].creature(71).puppet);
        // Given back: it goes on from where its owner put it.
        s.p[owner].give_up(70);
        s.run(3.0);
        assert!(!s.p[1 - owner].creature(70).puppet);
        assert!(apart(&s, 70) < 0.4, "owner {owner}: {}", apart(&s, 70));
        // And may be after the other one next.
        s.p[1 - owner].notice(70);
        s.run(0.5);
        assert!(s.p[owner].creature(70).puppet);
    }
}

#[test]
fn both_notice_it_at_once_and_the_leaders_word_counts() {
    let mut s = sim(NetCfg::default());
    s.p[0].notice(70);
    s.p[1].notice(70);
    s.run(0.5);
    assert!(s.p[0].creature(70).after_me && !s.p[0].creature(70).puppet);
    assert!(!s.p[1].creature(70).after_me && s.p[1].creature(70).puppet);
}

#[test]
fn a_beaten_one_is_nobodys_and_does_not_come_back() {
    let mut s = sim(NetCfg { jitter: 0.1, ..NetCfg::default() });
    s.p[0].notice(20);
    s.run(0.5);
    assert!(s.p[1].creature(20).puppet);
    s.p[1].take(20); // the partner beats the one that is after the leader
    for _ in 0..90 {
        s.step();
        assert!(!s.p[1].creature(20).puppet, "late words about it count for nothing");
    }
    assert_eq!(s.p[0].flag(20), 1);
}

#[test]
fn without_word_from_the_owner_it_goes_home() {
    let mut s = sim(NetCfg::default());
    s.p[0].notice(70);
    s.run(0.5);
    s.net.cfg.cut = true;
    s.run(1.0);
    assert!(s.p[1].creature(70).puppet, "a second of silence is a bad line");
    s.run(1.0);
    assert!(!s.p[1].creature(70).puppet);
    // The owner leaves the level.
    let mut s = sim(NetCfg::default());
    s.p[0].notice(70);
    s.run(0.5);
    s.p[0].quit_to_menu();
    s.run(0.5);
    assert!(!s.p[1].creature(70).puppet);
}

#[test]
fn a_new_start_forgets_them() {
    let mut s = Sim::together(NetCfg::default());
    s.p[0].creatures = some(0.0);
    s.p[1].creatures = some(0.0);
    s.run(8.0);
    s.p[1].notice(70);
    s.run(0.5);
    s.p[1].give_up(70);
    s.p[0].press_restart();
    s.run(8.0);
    assert!(!s.p[0].creature(70).puppet && !s.p[1].creature(70).puppet);
    s.p[1].notice(70);
    s.run(0.5);
    assert!(s.p[0].creature(70).puppet, "and are shared in the new run as well");
}

#[test]
fn on_a_bad_line_each_still_has_one_owner() {
    let mut s = sim(NetCfg { latency: 0.09, jitter: 0.12, loss: 0.2, dup: 0.05, cut: false });
    let mut r = 0x1234_5678u32;
    for _ in 0..60 {
        for _ in 0..3 {
            r = r.wrapping_mul(1664525).wrapping_add(1013904223);
            let (who, i) = (((r >> 9) & 1) as usize, [20u16, 21, 70, 71, 72][((r >> 12) % 5) as usize]);
            if r >> 24 & 1 == 0 {
                s.p[who].notice(i);
            } else {
                s.p[who].give_up(i);
            }
            s.run(0.07);
        }
        s.run(1.0);
        for i in [20u16, 21, 70, 71, 72] {
            let (a, b) = (s.p[0].creature(i), s.p[1].creature(i));
            assert!(!(a.after_me && b.after_me), "#{i} has two owners at {:.2}", s.now);
            assert_eq!(a.after_me, b.puppet, "#{i} at {:.2}: the partner shows it", s.now);
            assert_eq!(b.after_me, a.puppet, "#{i} at {:.2}: the leader shows it", s.now);
        }
    }
}

#[test]
fn what_is_told_arrives_once_and_only_in_this_run() {
    let mut s = sim(NetCfg { loss: 0.3, dup: 0.3, ..NetCfg::default() });
    let t = |kind| Tell { kind, index: 70, pos: [1.0, 2.0, 3.0], a: [0.5; 6] };
    s.p[1].core.tell(t(1));
    s.p[1].core.tell(t(2));
    s.run(0.5);
    assert_eq!(s.p[0].tells, vec![t(1), t(2)]);
    s.p[1].quit_to_menu();
    s.run(0.2);
    s.p[1].core.tell(t(3));
    s.run(0.5);
    assert_eq!(s.p[0].tells.len(), 2, "nobody there to tell");
}

#[test]
fn the_leader_says_how_the_creatures_are() {
    let mut s = Sim::new(NetCfg::default());
    let mine = Rules { beasts: [7; 16], ..Rules::default() };
    s.p[0].core.set_rules(mine);
    s.p[1].core.set_rules(Rules { beasts: [1; 16], ..Rules::default() });
    s.p[0].load(test_level(L12));
    s.p[1].load(test_level(L12));
    assert!(s.connect());
    s.run(0.5);
    assert_eq!((s.p[0].core.rules().beasts, s.p[1].core.rules().beasts), ([7; 16], [7; 16]));
    s.p[0].core.set_rules(Rules { beasts: [9; 16], ..mine });
    s.run(0.5);
    assert_eq!(s.p[1].core.rules().beasts, [9; 16], "also in the middle of a level");
}
