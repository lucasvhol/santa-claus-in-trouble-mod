//! Online co-op for scit-hd-enhanced (v13), as a "sans-IO" core.
//!
//! The original game stays the engine: the C++ proxy reads the game (where Santa is, which level
//! elements are collected, lives, the exit) and hands a snapshot to [`Core::frame`] together with
//! the packets Steam delivered. The core never touches game memory or Steam; it answers with
//! [`Cmd`]s (send these bytes, collect that present, move the respawn point, ...) that the proxy
//! carries out. That split is what lets `coop-sim` run two cores over a fake network.

pub mod core;
pub mod ffi;
pub mod herd;
pub mod interp;
pub mod progress;
pub mod proto;
pub mod team;
pub mod together;

pub use crate::core::{plain_name, Cmd, Core, FrameIn, State, Status};
pub use crate::proto::{Beast, ElemKind, Piece, Tell, Walk, Where};
pub use crate::team::{Rules, TeamView, TwinState};
