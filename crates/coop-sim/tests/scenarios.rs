//! Two players over a simulated network: the co-op rules end to end.

use scit_coop::{State, Where};
use scit_coop_sim::{test_level, NetCfg, Sim};

const L12: Where = Where { episode: 1, level: 2, hard: 0, run: 0 };

#[test]
fn handshake_connects_and_inviter_leads() {
    let s = Sim::together(NetCfg::default());
    let (a, b) = (s.p[0].core.status(), s.p[1].core.status());
    assert!(a.leader && !b.leader);
    assert_eq!(a.name, "Bob");
    assert_eq!(b.name, "Alice");
    assert_eq!(s.p[0].presence, format!("with:{}", s.p[1].id));
    assert!(s.p[1].noticed("they lead"));
}

#[test]
fn different_mod_versions_refuse() {
    let mut s = Sim::new(NetCfg::default());
    s.p[1].hard_version = 3;
    s.p[0].core.set_version("1.0.0-beta.1");
    s.p[1].core.set_version("1.0.0-beta.2");
    assert!(!s.connect());
    assert_eq!(s.p[0].core.state(), State::Idle);
    assert_eq!(s.p[1].core.state(), State::Idle);
    s.run(1.0);
    // Both are told, each with both versions.
    assert!(s.p[0].noticed("same mod version (yours: 1.0.0-beta.1, Bob: 1.0.0-beta.2)"), "{:?}", s.p[0].notices);
    assert!(s.p[1].noticed("same mod version (yours: 1.0.0-beta.2, Alice: 1.0.0-beta.1)"), "{:?}", s.p[1].notices);
    assert_eq!(s.p[0].presence, "", "invite withdrawn");
}

#[test]
fn the_lobby_knows_who_the_partner_plays_before_any_level() {
    let mut s = Sim::new(NetCfg::default());
    s.p[1].levels.push(test_level(L12));
    s.p[0].pose = vec![101];
    s.p[1].pose = vec![103];
    assert!(s.connect());
    s.run(0.5);
    let (a, b) = (s.p[0].core.status(), s.p[1].core.status());
    let (theirs, mine) = (a.presence.expect("heard of in the lobby"), b.presence.expect("heard of in the lobby"));
    assert!(!theirs.in_level && theirs.tag == 103 && mine.tag == 101);
    assert!(s.p[0].core.view().is_none(), "nobody to draw in the menus");
    // The leader starts one, and the partner is taken along from the lobby.
    s.p[0].load(test_level(L12));
    s.run(1.0);
    assert_eq!(s.p[1].started, vec![L12]);
}

#[test]
fn partner_follows_the_leader_into_a_level() {
    let mut s = Sim::new(NetCfg::default());
    s.p[0].load(test_level(L12));
    s.p[1].levels.push(test_level(L12));
    assert!(s.connect());
    assert!(s.run_until(8.0, |s| s.p[1].level.as_ref().map(|l| l.at) == Some(L12)));
    // In the same level now: no more starts.
    s.run(10.0);
    assert_eq!(s.p[1].started, vec![L12]);
}

#[test]
fn follow_into_hard_but_not_random() {
    let hard = Where { episode: 6, level: 2, hard: 3, run: 0 };
    let mut s = Sim::new(NetCfg::default());
    s.p[0].load(test_level(hard));
    s.p[1].levels.push(test_level(hard));
    assert!(s.connect());
    assert!(s.run_until(8.0, |s| s.p[1].level.is_some()));
    assert_eq!(s.p[1].started, vec![hard]);

    let random = Where { episode: 6, level: 1, hard: 0, run: 0 };
    let mut s = Sim::new(NetCfg::default());
    s.p[0].load(test_level(random));
    assert!(s.connect());
    s.run(15.0);
    assert!(s.p[1].started.is_empty());
    assert!(s.p[1].log.iter().any(|l| l.contains("Random level")));
}

#[test]
fn presents_are_shared_and_never_counted_twice() {
    let mut s = Sim::together(NetCfg::default());
    s.p[0].take(5);
    s.run(0.5);
    assert_eq!(s.p[1].flag(5), 1);
    assert_eq!((s.p[0].presents, s.p[1].presents), (1, 1));
    // Both grab the same one in the same frame.
    s.p[0].take(7);
    s.p[1].take(7);
    s.run(0.5);
    assert_eq!((s.p[0].presents, s.p[1].presents), (2, 2));
    assert!(s.p[0].log.iter().any(|l| l.contains("taken here already")));
}

#[test]
fn checkpoints_move_respawn_only_forward() {
    let mut s = Sim::together(NetCfg::default());
    // Bob is ahead and reaches the second checkpoint: Alice's respawn goes there.
    s.p[1].feet = [101.0, 0.0, 1.0];
    s.p[1].take(13);
    s.run(0.5);
    assert_eq!(s.p[0].respawn, Some([101.0, 0.0, 1.0]));
    assert_eq!(s.p[0].flag(13), 1);
    assert!(s.p[0].noticed("reached a checkpoint"));
    // Alice then reaches the first: reached for Bob too, but his respawn stays ahead.
    s.p[0].feet = [50.0, 0.0, 0.0];
    s.p[0].take(12);
    s.run(0.5);
    assert_eq!(s.p[1].flag(12), 1);
    assert_eq!(s.p[1].respawn, Some([101.0, 0.0, 1.0]));
    assert!(s.p[1].log.iter().any(|l| l.contains("behind mine")));
}

#[test]
fn creatures_defeated_for_both_and_respawn_restores_only_locally() {
    let mut s = Sim::together(NetCfg::default());
    s.p[0].take(20);
    s.run(0.5);
    assert_eq!(s.p[1].flag(20), 1);
    s.p[1].die(); // Bob's game brings its creatures back
    s.run(0.5);
    assert_eq!(s.p[1].flag(20), 0);
    assert_eq!(s.p[0].flag(20), 1, "Alice's stays defeated: a restore is nothing to tell");
}

#[test]
fn lives_are_one_pool() {
    let mut s = Sim::new(NetCfg { latency: 0.08, ..NetCfg::default() });
    s.p[0].lives = 5;
    s.p[1].lives = 3;
    s.p[0].load(test_level(L12));
    s.p[1].load(test_level(L12));
    assert!(s.connect());
    s.run(1.0);
    assert_eq!((s.p[0].lives, s.p[1].lives), (5, 5), "the pool starts from the leader's");

    s.p[1].die();
    s.run(1.0);
    assert_eq!((s.p[0].lives, s.p[1].lives), (4, 4));
    s.p[0].die();
    s.run(1.0);
    assert_eq!((s.p[0].lives, s.p[1].lives), (3, 3));
    // Both fall in the same frame.
    s.p[0].die();
    s.p[1].die();
    s.run(1.0);
    assert_eq!((s.p[0].lives, s.p[1].lives), (1, 1));
    // An extra life counts once, for both.
    s.p[1].take(30);
    s.run(1.0);
    assert_eq!((s.p[0].lives, s.p[1].lives), (2, 2));
    assert_eq!(s.p[0].flag(30), 1);
    s.p[0].die();
    s.run(1.0);
    assert_eq!((s.p[0].lives, s.p[1].lives), (1, 1));
    // Bob dies on the last one: his game is over; Alice keeps her last life and is told.
    s.p[1].die();
    s.run(1.0);
    assert_eq!((s.p[0].lives, s.p[1].lives), (1, 0), "nobody is raised from a game over");
    assert!(s.p[0].noticed("No lives left"));
}

#[test]
fn reaching_the_exit_pulls_the_partner() {
    let mut s = Sim::together(NetCfg::default());
    s.p[1].feet = [40.0, 0.0, 0.0];
    s.p[0].feet = [200.0, 0.0, 0.0];
    s.run(0.5);
    let f = s.p[1].feet;
    assert!((f[0] - 200.0).abs() < 0.01 && f[1] > 0.0, "{f:?}");
    assert!(s.p[1].noticed("reached the exit"));
    // Bob arriving there doesn't bounce a level end back.
    s.run(1.0);
    assert!(!s.p[0].log.iter().any(|l| l.contains("pulled there")));
}

#[test]
fn another_level_is_left_alone() {
    let mut s = Sim::new(NetCfg::default());
    s.p[0].load(test_level(L12));
    s.p[1].load(test_level(Where { episode: 1, level: 3, hard: 0, run: 0 }));
    assert!(s.connect());
    s.p[0].take(5);
    s.p[0].feet = [200.0, 0.0, 0.0];
    s.run(1.0);
    assert_eq!(s.p[1].flag(5), 0);
    assert_eq!(s.p[1].feet, [0.0; 3]);
    assert!(s.p[1].core.view().is_none());
    assert!(s.p[1].noticed("is in level 1-2"));
}

#[test]
fn timeout_then_rejoin() {
    let mut s = Sim::together(NetCfg::default());
    s.net.cfg.cut = true;
    s.run(13.0);
    assert_eq!(s.p[0].core.state(), State::Idle);
    assert_eq!(s.p[1].core.state(), State::Idle);
    assert!(s.p[0].noticed("Lost the connection"));
    s.net.cfg.cut = false;
    assert!(s.connect(), "can play together again");
}

#[test]
fn leaving_says_bye() {
    let mut s = Sim::together(NetCfg::default());
    s.p[1].core.leave();
    s.run(0.5);
    assert_eq!(s.p[0].core.state(), State::Idle);
    assert!(s.p[0].noticed("left the game together"));
    assert_eq!(s.p[1].presence, "");
}

#[test]
fn presence_stays_smooth_over_a_bad_network() {
    let mut s = Sim::together(NetCfg { latency: 0.09, jitter: 0.05, loss: 0.2, dup: 0.05, cut: false });
    let (mut seen, mut frames, mut last_x, mut back) = (0, 0, f32::MIN, 0.0f32);
    for _ in 0..300 {
        s.p[0].feet[0] += 5.0 / 60.0; // Alice walks +x at 5 m/s
        s.step();
        frames += 1;
        if let Some(v) = s.p[1].core.view() {
            seen += 1;
            if last_x != f32::MIN {
                back = back.max(last_x - v[0]);
            }
            last_x = v[0];
        }
    }
    assert!(seen * 100 >= frames * 95, "visible {seen}/{frames}");
    assert!(back < 0.01, "drawn going backwards by {back}");
    let lag = s.p[0].feet[0] - last_x;
    assert!(lag > 0.0 && lag < 2.5, "lags {lag} m behind");
}

#[test]
fn the_pose_travels_with_presence() {
    let mut s = Sim::together(NetCfg { latency: 0.07, jitter: 0.02, loss: 0.1, ..NetCfg::default() });
    s.p[0].yaw = 90.0;
    for k in 0..120u8 {
        s.p[0].pose = vec![1, 48, k]; // a stand-in: what matters is that it arrives in order
        s.p[0].feet[0] += 0.05;
        s.step();
    }
    let a = s.p[1].core.partner_at().expect("partner visible");
    assert!(a.pose_a.len() == 3 && a.pose_b.len() == 3);
    assert!(a.pose_a[2] <= a.pose_b[2], "older first");
    assert!(a.pose_b[2] > 100, "recent: {}", a.pose_b[2]);
    assert!((a.yaw - 90.0).abs() < 1e-3);
    // Out of the level: no pose sent.
    s.p[0].quit_to_menu();
    s.run(1.0);
    assert!(s.p[1].core.partner_at().is_none());
}

#[test]
fn a_friend_joins_through_steam_while_i_play_a_level() {
    let mut s = Sim::new(NetCfg::default());
    s.p[0].load(test_level(L12));
    s.p[1].levels.push(test_level(L12));
    s.run(1.0);
    // Bob picks "Join Game" on Alice in Steam: only his side starts anything.
    let a = s.p[0].id;
    s.p[1].core.join(a, "Alice");
    assert!(s.run_until(5.0, |s| s.p[0].core.active() && s.p[1].core.active()));
    let st = s.p[0].core.status();
    assert!(st.leader && st.name == "Bob", "{st:?}");
    assert!(s.run_until(1.0, |s| s.p[0].noticed("Bob joined you")));
    // And he follows her into her level.
    assert!(s.run_until(8.0, |s| s.p[1].level.as_ref().map(|l| l.at) == Some(L12)));
}

#[test]
fn a_closed_game_refuses_a_join() {
    let mut s = Sim::new(NetCfg::default());
    s.p[0].core.set_open(false);
    let a = s.p[0].id;
    s.p[1].core.join(a, "Alice");
    assert!(s.run_until(5.0, |s| s.p[1].core.state() == State::Idle));
    assert_eq!(s.p[0].core.state(), State::Idle);
    assert!(s.p[1].noticed("isn't letting friends join"));
}

// v34
#[test]
fn a_stranger_cannot_join() {
    let mut s = Sim::new(NetCfg::default());
    s.p[0].friends = false; // Bob isn't on Alice's list (he found her id somewhere)
    let a = s.p[0].id;
    s.p[1].core.join(a, "Alice");
    s.run(5.0);
    assert_eq!(s.p[0].core.state(), State::Idle);
    assert!(s.p[0].notices.is_empty(), "{:?}", s.p[0].notices);
    assert!(s.run_until(40.0, |s| s.p[1].core.state() == State::Idle));
    assert!(s.p[1].noticed("didn't answer"));
}

#[test]
fn an_invited_player_is_let_in_even_if_the_friend_list_is_late() {
    let mut s = Sim::new(NetCfg::default());
    s.p[0].friends = false;
    assert!(s.connect(), "I chose them myself");
}

#[test]
fn a_false_sender_is_dropped() {
    let mut s = Sim::together(NetCfg::default());
    let bye = scit_coop::proto::encode(&scit_coop::proto::Message { sender: s.p[1].id, body: scit_coop::proto::Body::Bye });
    s.p[0].core.packet(76561198000000099, true, &bye); // someone else, posing as Bob
    s.p[0].core.packet(0, true, &bye); // Steam didn't say who
    s.run(1.0);
    assert!(s.p[0].core.active());
    let id = s.p[1].id;
    s.p[0].core.packet(id, true, &bye); // the real one
    s.run(0.1);
    assert!(!s.p[0].core.active());
}

#[test]
fn an_older_mod_is_named_as_the_reason() {
    let mut s = Sim::new(NetCfg::default());
    let b = s.p[1].id;
    s.p[0].core.set_version("1.0.0-beta.1");
    s.p[0].core.invite(b, "Bob");
    let mut old = scit_coop::proto::encode(&scit_coop::proto::Message { sender: b, body: scit_coop::proto::Body::Bye });
    old[4] -= 1;
    s.p[0].core.packet(b, true, &old);
    s.run(0.1);
    assert_eq!(s.p[0].core.state(), State::Idle);
    assert!(s.p[0].noticed("same mod version"));
}
