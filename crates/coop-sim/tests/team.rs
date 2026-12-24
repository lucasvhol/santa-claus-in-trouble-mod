//! v18: the Team style, played by two cores over a simulated network.

use scit_coop::{Rules, TwinState, Where};
use scit_coop_sim::{team_level, NetCfg, Sim};

const L: Where = Where { episode: 1, level: 2, hard: 0, run: 0 };

fn bad_net() -> NetCfg { NetCfg { latency: 0.09, jitter: 0.05, loss: 0.2, dup: 0.05, cut: false } }

fn team() -> Rules { Rules { team: true, ..Rules::default() } }

/// Connected in the same level, Alice (leader) with these rules, 5 lives.
fn play(cfg: NetCfg, r: Rules) -> Sim {
    let mut s = Sim::new(cfg);
    s.p[0].core.set_rules(r);
    for p in &mut s.p {
        p.lives = 5;
        p.load(team_level(L));
        p.feet = [20.0, 0.0, 0.0];
    }
    assert!(s.connect());
    s.run(1.0);
    s
}

fn down(s: &Sim, i: usize) -> bool { s.p[i].core.team_view().me_down }
fn lives(s: &Sim) -> (i32, i32) { (s.p[0].lives, s.p[1].lives) }

/// Player `i` walks to the partner's bubble.
fn rescue(s: &mut Sim, i: usize) -> bool {
    s.run(1.5);
    for _ in 0..600 {
        if let Some(v) = s.p[i].core.view() {
            let f = s.p[i].feet;
            let (dx, dz) = (v[0] - f[0], v[2] - f[2]);
            let h = (dx * dx + dz * dz).sqrt().max(0.01);
            let step = h.min(6.0 / 60.0);
            s.p[i].feet = [f[0] + dx / h * step, f[1], f[2] + dz / h * step];
        }
        s.step();
        if !down(s, 1 - i) {
            return true;
        }
    }
    false
}

#[test]
fn the_leaders_rules_count_for_both_also_when_changed() {
    let mut s = play(bad_net(), team());
    s.p[1].core.set_rules(Rules { team: false, bubble: 0, ..Rules::default() }); // Bob's own wishes don't matter
    s.run(0.5);
    assert_eq!(s.p[1].core.rules(), team());
    assert!(s.p[1].noticed("picked the Team style"));
    let other = Rules { bubble: 2, exit: false, ..team() };
    s.p[0].core.set_rules(other);
    s.run(0.5);
    assert_eq!(s.p[1].core.rules(), other);
    s.p[0].core.set_rules(Rules::default());
    s.run(0.5);
    assert!(!s.p[1].core.rules().team && s.p[1].noticed("picked the Standard style"));
}

#[test]
fn a_bubble_costs_nothing_and_the_partner_frees_it() {
    for (cfg, who) in [(NetCfg::default(), 0), (NetCfg::default(), 1), (bad_net(), 0), (bad_net(), 1)] {
        let mut s = play(cfg, team());
        s.p[who].feet = [35.0, -4.0, 0.0];
        assert!(s.p[who].fall());
        assert!(s.p[who].fall(), "hits in the bubble do nothing");
        s.run(0.5);
        assert!(down(&s, who) && s.p[1 - who].core.team_view().partner_down);
        // It waits a little away and doesn't come by itself.
        s.run(6.0);
        assert!(down(&s, who), "nobody came");
        assert!(rescue(&mut s, 1 - who), "freed");
        s.run(1.0);
        let (a, b) = (s.p[who].feet, s.p[1 - who].feet);
        assert!((a[0] - b[0]).abs() < 1.0 && (a[1] - b[1]).abs() < 0.5, "at the partner's side: {a:?} {b:?}");
        assert_eq!(lives(&s), (5, 5));
        assert!(!s.p[1 - who].core.team_view().partner_down);
        assert_eq!(s.p[0].core.team_view().left, 2);
        assert_eq!(s.p[1].core.team_view().left, 2);
    }
}

#[test]
fn a_jumping_partner_does_not_free() {
    let mut s = play(NetCfg::default(), team());
    assert!(s.p[1].fall());
    s.p[0].airborne = true;
    assert!(!rescue(&mut s, 0));
    s.p[0].airborne = false;
    assert!(rescue(&mut s, 0));
}

#[test]
fn the_limit_is_shared_and_then_a_fall_costs_a_life() {
    let mut s = play(bad_net(), team());
    for who in [0, 1, 1] {
        assert!(s.p[who].fall());
        assert!(rescue(&mut s, 1 - who));
        s.run(1.0);
    }
    assert_eq!((s.p[0].core.team_view().left, s.p[1].core.team_view().left), (0, 0));
    assert!(!s.p[0].fall(), "the fourth");
    s.run(3.0);
    assert_eq!(lives(&s), (4, 4));
    // A new level fills them up.
    for p in &mut s.p {
        p.load(team_level(Where { episode: 1, level: 3, hard: 0, run: 0 }));
    }
    s.run(1.0);
    assert_eq!((s.p[0].core.team_view().left, s.p[1].core.team_view().left), (3, 3));
    // No limit: as many as you like.
    s.p[0].core.set_rules(Rules { bubble: 2, ..team() });
    s.run(0.5);
    for _ in 0..5 {
        assert!(s.p[1].fall());
        assert!(rescue(&mut s, 0));
        s.run(1.0);
    }
    assert_eq!(lives(&s), (4, 4));
}

/// v125, Blizzard: frozen on the spot, thawed by a partner who stays beside them for 2 s.
#[test]
fn ice_is_thawed_by_standing_beside_it() {
    let ice = || Rules { bubble: 2, ice: 20, twins: false, bounce: false, ..team() };
    for (cfg, who) in [(NetCfg::default(), 0), (NetCfg::default(), 1), (bad_net(), 0), (bad_net(), 1)] {
        let mut s = play(cfg, ice());
        s.p[who].feet = [35.0, -4.0, 0.0];
        assert!(s.p[who].fall());
        let at = s.p[who].core.team_view().bubble;
        s.run(6.0);
        assert!(down(&s, who), "nobody came");
        assert_eq!(s.p[who].core.team_view().bubble, at, "ice stays where it is");
        // Beside them for a second only: not yet, and it freezes again.
        s.p[1 - who].feet = [at[0] + 1.5, at[1], at[2]];
        s.run(1.2);
        let (mine, theirs) = (s.p[1 - who].core.team_view().thaw, s.p[who].core.team_view().thaw);
        assert!(mine > 0.4 && mine < 0.7 && theirs > 0.2 && theirs < 0.7, "both see it: {mine} {theirs}");
        s.p[1 - who].feet = [at[0] + 12.0, at[1], at[2]];
        s.run(3.0);
        assert!(down(&s, who) && s.p[1 - who].core.team_view().thaw == 0.0);
        // In the air beside them: nothing.
        s.p[1 - who].feet = [at[0] + 1.5, at[1], at[2]];
        s.p[1 - who].airborne = true;
        s.run(3.0);
        assert!(down(&s, who));
        s.p[1 - who].airborne = false;
        s.run(1.7);
        assert!(down(&s, who), "2 s are not over");
        s.run(1.5);
        assert!(!down(&s, who), "thawed");
        let f = s.p[who].feet;
        assert!((f[0] - at[0]).abs() < 0.1 && (f[2] - at[2]).abs() < 0.1, "where they froze: {f:?} {at:?}");
        assert_eq!(lives(&s), (5, 5));
        assert!(!s.p[1 - who].core.team_view().partner_down);
    }
}

#[test]
fn both_frozen_go_back_once() {
    for first in [0, 1] {
        let mut s = play(bad_net(), Rules { bubble: 2, ice: 20, ..team() });
        assert!(s.p[first].fall());
        s.run(1.0);
        assert!(!s.p[1 - first].fall(), "the last one standing really dies");
        s.run(4.0);
        assert!(!down(&s, first) && !down(&s, 1 - first));
        assert_eq!(lives(&s), (4, 4), "one for both");
    }
}

#[test]
fn both_down_costs_one_life() {
    for (first, cfg) in [(0, NetCfg::default()), (1, NetCfg::default()), (0, bad_net()), (1, bad_net())] {
        let mut s = play(cfg, team());
        s.p[0].respawn = Some([50.0, 0.0, 0.0]);
        s.p[1].respawn = Some([50.0, 0.0, 0.0]);
        assert!(s.p[first].fall());
        s.run(2.0);
        assert!(!s.p[1 - first].fall(), "nobody left to help");
        s.run(3.0);
        assert!(!down(&s, 0) && !down(&s, 1));
        assert_eq!(lives(&s), (4, 4), "first {first}");
        assert_eq!(s.p[0].feet[0], 50.0);
        assert_eq!(s.p[1].feet[0], 50.0);
        assert_eq!((s.p[0].core.team_view().falls, s.p[1].core.team_view().falls), (1, 1));
        s.run(1.0);
        assert!(s.p[first].fall(), "and on it goes");
    }
}

#[test]
fn falling_at_the_same_moment_costs_one_life() {
    for (cfg, gap) in [(NetCfg::default(), 0.0), (NetCfg::default(), 0.05), (bad_net(), 0.0), (bad_net(), 0.08)] {
        for first in 0..2 {
            let mut s = play(NetCfg { ..cfg_copy(&cfg) }, team());
            assert!(s.p[first].fall());
            s.run(gap);
            let took = s.p[1 - first].fall();
            s.run(4.0);
            assert!(!down(&s, 0) && !down(&s, 1), "gap {gap} first {first} took {took}");
            assert_eq!(lives(&s), (4, 4), "gap {gap} first {first} took {took}");
            assert_eq!(s.p[0].deaths + s.p[1].deaths, 1);
            assert_eq!((s.p[0].core.team_view().falls, s.p[1].core.team_view().falls), (1, 1));
        }
    }
}
fn cfg_copy(c: &NetCfg) -> NetCfg { NetCfg { latency: c.latency, jitter: c.jitter, loss: c.loss, dup: c.dup, cut: c.cut } }

#[test]
fn giving_up_costs_one_life() {
    let mut s = play(NetCfg::default(), team());
    assert!(s.p[1].fall());
    s.run(1.0);
    s.p[1].jump_held = true;
    s.run(1.0);
    assert!(down(&s, 1) && s.p[1].core.team_view().hold > 0.3);
    s.p[1].jump_held = false; // let go: nothing happens
    s.run(2.0);
    assert!(down(&s, 1) && s.p[1].core.team_view().hold == 0.0);
    s.p[1].jump_held = true;
    s.run(5.0);
    assert!(!down(&s, 1));
    assert_eq!(lives(&s), (4, 4));
    assert_eq!(s.p[0].deaths, 0);
}

#[test]
fn a_bubble_ends_when_the_partner_is_gone() {
    // Left, lost, or off to the menu: back on safe ground, no life lost.
    for how in 0..3 {
        let mut s = play(NetCfg::default(), team());
        s.p[1].feet = [35.0, 1.0, 0.0];
        assert!(s.p[1].fall());
        s.run(2.0);
        match how {
            0 => s.p[0].core.leave(),
            1 => s.net.cfg.cut = true,
            _ => s.p[0].quit_to_menu(),
        }
        s.run(6.0);
        assert!(!down(&s, 1), "how {how}");
        assert_eq!(s.p[1].feet, [35.0, 1.0, 0.0]);
        assert_eq!(s.p[1].lives, 5);
        assert!(!s.p[1].core.team_view().exit_closed);
        assert!(!s.p[1].fall(), "alone, a fall is the game's own");
    }
}

#[test]
fn twins_open_for_two_and_give_a_life() {
    let mut s = play(bad_net(), team());
    let (a, b) = (s.p[0].core.team_view().twins, s.p[1].core.team_view().twins);
    assert_eq!(a.map(|t| t.0), b.map(|t| t.0), "the same on both");
    assert!(a.iter().all(|t| t.1 == TwinState::Locked), "{a:?}");
    for (i, _) in a {
        let x = s.p[0].level.as_ref().unwrap().elems.iter().find(|e| e.0 == i).unwrap().2;
        s.p[0].feet = x;
        s.run(0.5);
        let state = |s: &Sim, p: usize| s.p[p].core.team_view().twins.iter().find(|t| t.0 == i).unwrap().1;
        assert_eq!(state(&s, 0), TwinState::Locked, "alone");
        s.p[1].feet = [x[0] - 2.0, x[1], x[2]];
        s.run(0.5);
        assert_eq!((state(&s, 0), state(&s, 1)), (TwinState::Open, TwinState::Open));
        s.p[1].take(i);
        s.run(0.5);
        assert_eq!((state(&s, 0), state(&s, 1)), (TwinState::Taken, TwinState::Taken));
        s.p[0].feet = [0.0; 3];
    }
    s.run(1.0);
    assert_eq!(lives(&s), (6, 6));
    assert!(s.p[0].noticed("extra life") && s.p[1].noticed("extra life"));
}

#[test]
fn the_exit_waits_for_both() {
    let mut s = play(NetCfg::default(), team());
    s.p[0].feet = [196.0, 0.0, 0.0];
    s.run(0.5);
    assert!(s.p[0].core.team_view().exit_closed);
    s.p[1].feet = [195.0, 0.0, 0.0];
    s.run(0.5);
    assert!(!s.p[0].core.team_view().exit_closed && !s.p[1].core.team_view().exit_closed);
    // A partner in a bubble has to be freed first.
    assert!(s.p[1].fall());
    s.run(0.5);
    assert!(s.p[0].core.team_view().exit_closed);
    assert!(rescue(&mut s, 0));
    s.p[0].feet = [200.0, 0.0, 0.0];
    s.run(1.0);
    assert_eq!(s.p[1].feet[0], 200.0, "then the first in pulls the other, as ever");
}

#[test]
fn the_level_can_end_with_one_in_a_bubble() {
    // Only with the exit rule off: the first one in ends it for both, also for a bubble.
    let mut s = play(NetCfg::default(), Rules { exit: false, ..team() });
    assert!(s.p[1].fall());
    s.run(1.0);
    s.p[0].feet = [200.0, 0.0, 0.0];
    s.run(1.0);
    assert!(!down(&s, 1));
    assert_eq!(s.p[1].feet[0], 200.0);
}

#[test]
fn each_rule_can_be_off() {
    let off = |f: fn(&mut Rules)| {
        let mut r = team();
        f(&mut r);
        play(NetCfg::default(), r)
    };
    let mut s = off(|r| r.bubble = 0);
    assert!(!s.p[0].fall() && s.p[0].core.team_view().exit_closed && s.p[0].core.team_view().bounce);
    let mut s = off(|r| r.bounce = false);
    assert!(!s.p[0].core.team_view().bounce && s.p[0].fall());
    let s = off(|r| r.twins = false);
    assert!(s.p[0].core.team_view().twins.iter().all(|t| t.1 == TwinState::None) && s.p[0].core.team_view().exit_closed);
    let s = off(|r| r.exit = false);
    assert!(!s.p[0].core.team_view().exit_closed);
}

#[test]
fn standard_has_none_of_it() {
    let mut s = play(NetCfg::default(), Rules::default());
    for p in &s.p {
        let t = p.core.team_view();
        assert!(!t.exit_closed && !t.bounce && t.twins.iter().all(|t| t.1 == TwinState::None));
    }
    assert!(!s.p[1].fall());
    s.run(2.0);
    assert_eq!(lives(&s), (4, 4));
    assert_eq!(s.p[0].core.team_view().falls, 0);
}

#[test]
fn switching_off_mid_bubble_lets_it_finish() {
    let mut s = play(NetCfg::default(), team());
    assert!(s.p[1].fall());
    s.run(0.5);
    s.p[0].core.set_rules(Rules { bubble: 0, ..team() });
    s.run(0.5);
    assert!(down(&s, 1));
    assert!(rescue(&mut s, 0));
    assert!(!s.p[1].fall());
}

#[test]
fn a_bounce_is_heard() {
    let mut s = play(NetCfg::default(), team());
    s.p[0].core.bounced();
    s.run(0.5);
    assert_eq!((s.p[0].bounced, s.p[1].bounced), (0, 1));
}
