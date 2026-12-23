//! Prints both players' co-op logs for a scripted session (a debugging aid):
//! `coop-sim [loss 0..1] [latency s]`.

use scit_coop::Where;
use scit_coop_sim::{test_level, NetCfg, Sim};

fn main() {
    let args: Vec<f64> = std::env::args().skip(1).filter_map(|a| a.parse().ok()).collect();
    let cfg = NetCfg {
        loss: args.first().copied().unwrap_or(0.1),
        latency: args.get(1).copied().unwrap_or(0.08),
        jitter: 0.03,
        ..NetCfg::default()
    };
    let at = Where { episode: 1, level: 2, hard: 0, run: 0 };
    let mut s = Sim::new(cfg);
    s.p[0].load(test_level(at));
    s.p[1].levels.push(test_level(at));
    let ok = s.connect();
    s.run_until(10.0, |s| s.p[1].level.is_some());
    s.p[0].take(3);
    s.run(0.5);
    s.p[1].feet = [101.0, 0.0, 0.0];
    s.p[1].take(13);
    s.p[1].take(21);
    s.run(0.5);
    s.p[1].die();
    s.run(1.0);
    s.p[0].feet = [200.0, 0.0, 0.0];
    s.run(1.0);
    for p in &s.p {
        println!("== {} ({} presents, {} lives, respawn {:?})", p.name, p.presents, p.lives, p.respawn);
        for l in &p.log {
            println!("{l}");
        }
        for n in &p.notices {
            println!("   notice: {n}");
        }
    }
    println!("connected: {ok}, packets sent: {}", s.net.sent);
}
