//! v122: two games of one level stay in step: starting again, pausing, catching up, moving pieces.

use scit_coop::{Piece, Where};
use scit_coop_sim::{test_level, NetCfg, Sim};

const L12: Where = Where { episode: 1, level: 2, hard: 0, run: 0 };

/// Both in the level for longer than "just started".
fn settled() -> Sim {
    let mut s = Sim::together(NetCfg::default());
    s.run(8.0);
    s
}

#[test]
fn the_leader_starts_again_and_the_partner_too() {
    let mut s = settled();
    s.p[1].take(5);
    s.run(0.5);
    s.p[0].press_restart();
    s.run(8.0);
    assert_eq!((s.p[0].restarts, s.p[1].restarts), (1, 1));
    assert!(s.p[1].noticed("started the level again"), "{:?}", s.p[1].notices);
    assert_eq!((s.p[0].flag(5), s.p[1].flag(5)), (0, 0), "nothing of the run before comes back");
    // And they still share.
    s.p[1].take(7);
    s.run(0.5);
    assert_eq!(s.p[0].flag(7), 1);
}

#[test]
fn the_partner_starts_again_and_the_leader_too() {
    let mut s = settled();
    s.p[0].take(5);
    s.run(0.5);
    s.p[1].press_restart();
    s.run(8.0);
    assert_eq!((s.p[0].restarts, s.p[1].restarts), (1, 1));
    assert!(s.p[0].noticed("starts the level again"), "{:?}", s.p[0].notices);
    assert!(!s.p[1].noticed("started the level again"), "who asked knows");
    assert_eq!((s.p[0].flag(5), s.p[1].flag(5)), (0, 0));
}

#[test]
fn restart_is_mine_alone_when_the_partner_is_elsewhere() {
    let mut s = settled();
    s.p[0].quit_to_menu();
    s.run(0.5);
    s.p[1].press_restart();
    s.run(1.0);
    assert_eq!((s.p[0].restarts, s.p[1].restarts), (0, 1));
}

#[test]
fn a_game_over_of_both_ends_in_one_run() {
    let mut s = settled();
    // Each game puts its own level back, the leader's two seconds later.
    s.p[1].restart();
    s.run(2.0);
    s.p[0].restart();
    s.run(8.0);
    assert_eq!((s.p[0].restarts, s.p[1].restarts), (1, 1), "nobody starts twice");
    s.p[0].take(3);
    s.run(0.5);
    assert_eq!(s.p[1].flag(3), 1);
}

#[test]
fn who_comes_later_gets_what_was_found() {
    let mut s = Sim::new(NetCfg::default());
    s.p[0].load(test_level(L12));
    s.p[0].feet = [50.0, 0.0, 0.0];
    s.run(1.0);
    for i in [3, 5, 12, 20] {
        s.p[0].take(i);
    }
    s.run(1.0);
    s.p[1].levels.push(test_level(L12));
    assert!(s.connect());
    assert!(s.run_until(10.0, |s| s.p[1].level.is_some()));
    s.run(1.0);
    assert_eq!([3, 5, 12, 20].map(|i| s.p[1].flag(i)), [1; 4]);
    assert_eq!((s.p[1].presents, s.p[1].quiet, s.p[0].presents), (2, 2, 2));
    assert_eq!(s.p[1].respawn, Some([50.0, 0.0, 0.0]), "the checkpoint counts as their own");
    assert!(s.p[1].noticed("already found 2 presents"));
}

#[test]
fn what_is_found_while_the_other_loads_is_not_lost() {
    let mut s = settled();
    s.p[0].restart();
    s.p[0].take(3); // before the partner's game has started again
    s.run(8.0);
    assert_eq!((s.p[1].restarts, s.p[1].flag(3), s.p[1].presents), (1, 1, 1));
}

#[test]
fn a_pause_holds_the_other() {
    let mut s = settled();
    s.p[1].paused = true;
    s.run(0.5);
    assert!(s.p[0].core.partner_paused() && !s.p[1].core.partner_paused());
    s.p[1].paused = false;
    s.run(0.5);
    assert!(!s.p[0].core.partner_paused());
    // Someone who pauses and drops out holds nobody.
    s.p[1].paused = true;
    s.run(0.5);
    s.net.cfg.cut = true;
    assert!(s.run_until(30.0, |s| !s.p[0].core.partner_paused()));
}

fn piece(index: u16, a: f32) -> Piece { Piece { index, a, v: 1.0, b: 0.0, phase: 2 } }

#[test]
fn moving_pieces_follow_the_leader_except_the_one_i_ride() {
    let mut s = Sim::together(NetCfg::default());
    s.p[0].pieces = vec![piece(60, 1.0), piece(61, 2.0), piece(62, 3.0)];
    s.p[1].pieces = vec![piece(60, 9.0), piece(61, 9.0), piece(62, 9.0)];
    s.p[1].board = Some((61, [0.0, 1.0, 0.0]));
    s.run(3.0);
    assert_eq!(s.p[1].pieces.iter().map(|p| p.a).collect::<Vec<_>>(), [1.0, 9.0, 3.0]);
    assert_eq!(s.p[0].pieces.iter().map(|p| p.a).collect::<Vec<_>>(), [1.0, 9.0, 3.0], "the rider's piece is the rider's");
    // Both on it: the leader's again.
    s.p[0].board = Some((61, [1.0, 1.0, 0.0]));
    s.p[0].pieces[1].a = 4.0;
    s.run(3.0);
    assert_eq!((s.p[0].pieces[1].a, s.p[1].pieces[1].a), (4.0, 4.0));
}

#[test]
fn a_big_level_goes_in_parts() {
    let mut s = Sim::together(NetCfg::default());
    s.p[0].pieces = (0..700).map(|i| piece(1000 + i, 5.0)).collect();
    s.p[1].pieces = (0..700).map(|i| piece(1000 + i, 0.0)).collect();
    s.run(3.0);
    assert!(s.p[1].pieces.iter().all(|p| p.a == 5.0));
}
