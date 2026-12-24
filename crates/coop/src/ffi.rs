//! The C ABI the proxy calls (header: native/net/scit_coop.h; keep both in step, `scit_coop_abi`
//! checks the struct sizes at start). Every entry point catches panics: after one, the core is
//! poisoned and every call does nothing, so co-op stops but the game goes on.

use std::ffi::{c_char, CStr};
use std::panic::{catch_unwind, AssertUnwindSafe};

use crate::core::{Cmd, Core, FrameIn, State};
use crate::proto::{Beast, ElemKind, Piece, Tell, Walk, Where};
use crate::team::{Rules, TWINS};

#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct ScVec3 {
    pub x: f32,
    pub y: f32,
    pub z: f32,
}

#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct ScWhere {
    pub episode: i16,
    pub level: i16,
    pub hard: u8,
}

#[repr(C)]
pub struct ScFrameIn {
    pub now: f64,
    pub my_id: u64,
    pub at: ScWhere,
    pub in_level: u8,
    pub in_menus: u8,
    pub airborne: u8,
    pub at_exit: u8,
    pub loopback: u8,
    pub feet: ScVec3,
    pub yaw: f32,
    pub lives: i32,
    pub exit_pos: ScVec3,
    /// v18: the nearest exit, known or not; the game's death running; jump held.
    pub gate: ScVec3,
    pub has_gate: u8,
    pub dying: u8,
    pub jump_held: u8,
    pub game_stamp: u32,
    pub hard_version: u32,
    /// v14: my Santa's packed pose this frame (null / 0: none).
    pub pose: *const u8,
    pub pose_len: u32,
    /// v122: a menu is open over the level; the moving piece he stands on (u32::MAX: none) and where on it.
    pub paused: u8,
    pub board: u32,
    pub board_at: ScVec3,
}

/// v122: how a moving piece stands (`proto::Piece`).
#[repr(C)]
#[derive(Clone, Copy)]
pub struct ScPiece {
    pub index: u32,
    pub a: f32,
    pub v: f32,
    pub b: f32,
    pub phase: u32,
}

/// v123: a creature that is after its owner (`proto::Beast`).
#[repr(C)]
#[derive(Clone, Copy)]
pub struct ScBeast {
    pub index: u32,
    pub pos: ScVec3,
    pub yaw: f32,
    pub what: u32,
    pub rate: u32,
}

/// v123: how a creature goes along its path (`proto::Walk`).
#[repr(C)]
#[derive(Clone, Copy)]
pub struct ScWalk {
    pub index: u32,
    pub pos: ScVec3,
    pub from: ScVec3,
    pub to: ScVec3,
    pub speed: f32,
    pub yaw: f32,
    pub phase: u32,
}

/// v123: `proto::Tell`.
#[repr(C)]
#[derive(Clone, Copy)]
pub struct ScTell {
    pub kind: u32,
    pub index: u32,
    pub pos: ScVec3,
    pub a: [f32; 6],
}

#[repr(C)]
pub struct ScElem {
    pub index: u32,
    pub kind: u8,
    pub had: u8,
    pub pos: ScVec3,
}

pub const CMD_SEND: u32 = 1;
pub const CMD_SET_PRESENCE: u32 = 2;
pub const CMD_ACCEPT: u32 = 3;
pub const CMD_CLOSE: u32 = 4;
pub const CMD_COLLECT_PRESENT: u32 = 5;
pub const CMD_MARK_ELEMENT: u32 = 6;
pub const CMD_SET_RESPAWN: u32 = 7;
pub const CMD_START_LEVEL: u32 = 8;
pub const CMD_TELEPORT: u32 = 9;
pub const CMD_SET_LIVES: u32 = 10;
pub const CMD_SOUND: u32 = 11;
pub const CMD_NOTIFY: u32 = 12;
pub const CMD_LOG: u32 = 13;
pub const CMD_WHO_IS: u32 = 14;
pub const CMD_UNBUBBLE: u32 = 15;
pub const CMD_DIE: u32 = 16;
pub const CMD_RESPAWN: u32 = 17;
pub const CMD_BOUNCED: u32 = 18;
pub const CMD_RESTART: u32 = 19;
pub const CMD_READ_MOVING: u32 = 20;
pub const CMD_MOVING: u32 = 21;
pub const CMD_READ_WALKS: u32 = 22;
pub const CMD_WALKS: u32 = 23;
pub const CMD_TELL: u32 = 24;

/// One command. `data` / `len`: the bytes to send, or UTF-8 text (presence, notice, log, sound
/// name), not NUL-terminated; valid until the next `scit_coop_next` call.
#[repr(C)]
pub struct ScCmd {
    pub kind: u32,
    pub index: u32,
    pub peer: u64,
    pub at: ScWhere,
    pub reliable: u8,
    pub bits: u32,
    pub value: i32,
    pub pos: ScVec3,
    pub yaw: f32,
    pub secs: f32,
    pub data: *const u8,
    pub len: u32,
}

#[repr(C)]
pub struct ScStatus {
    pub state: u32,
    pub leader: u8,
    pub partner_known: u8,
    pub partner_in_level: u8,
    /// The last byte of the partner's pose (255: none).
    pub partner_tag: u8,
    pub partner_at: ScWhere,
    pub partner: u64,
    pub partner_pos: ScVec3,
    /// v122: they are in my run of my level; and in a menu there.
    pub partner_here: u8,
    pub partner_paused: u8,
    /// The moving piece they stand on (u32::MAX: none).
    pub partner_board: u32,
    /// NUL-terminated, the game font's letters only.
    pub name: [c_char; 32],
}

/// v14: the partner now: place, facing and the two poses to blend (valid until the next frame call).
#[repr(C)]
pub struct ScPartner {
    pub pos: ScVec3,
    pub yaw: f32,
    pub f: f32,
    pub pose_a: *const u8,
    pub pose_a_len: u32,
    pub pose_b: *const u8,
    pub pose_b_len: u32,
    /// v122: the moving piece they are on (u32::MAX: none) and where on it.
    pub board: u32,
    pub board_at: ScVec3,
}

/// v18: the co-op rules (team.rs).
#[repr(C)]
#[derive(Clone, Copy)]
pub struct ScRules {
    pub team: u8,
    pub bubble: u8,
    pub limit: u8,
    pub bounce: u8,
    pub twins: u8,
    pub exit: u8,
    pub combo: u8,
    pub rank: u8,
    /// v123: how the creatures are (the proxy's own coding).
    pub beasts: [u8; 16],
    /// v125: frozen instead of in a bubble; tenths of a second to thaw.
    pub ice: u8,
}

/// v18: the Team style now.
#[repr(C)]
pub struct ScTeam {
    pub rules: ScRules,
    pub partner_here: u8,
    pub me_down: u8,
    pub partner_down: u8,
    pub exit_closed: u8,
    pub bounce: u8,
    pub left: u8,
    pub falls: u8,
    pub hold: f32,
    pub thaw: f32,
    pub bubble: ScVec3,
    pub twin: [u32; TWINS],
    pub twin_state: [u8; TWINS],
}

pub struct Handle {
    core: Core,
    data: Vec<u8>,
    pose_a: Vec<u8>,
    pose_b: Vec<u8>,
    poisoned: bool,
}

fn w(a: ScWhere) -> Where { Where { episode: a.episode, level: a.level, hard: a.hard, run: 0 } }
fn sw(a: Where) -> ScWhere { ScWhere { episode: a.episode, level: a.level, hard: a.hard } }
fn v(a: ScVec3) -> [f32; 3] { [a.x, a.y, a.z] }
fn sv(a: [f32; 3]) -> ScVec3 { ScVec3 { x: a[0], y: a[1], z: a[2] } }
/// A `repr(C)` struct of 4-byte numbers, appended as the bytes the proxy copies out.
fn put<T: Copy>(data: &mut Vec<u8>, t: &T) {
    // SAFETY: only ScPiece, ScWalk and ScTell: u32, i32 and f32 without a gap.
    data.extend_from_slice(unsafe { std::slice::from_raw_parts((t as *const T).cast::<u8>(), std::mem::size_of::<T>()) });
}

/// Runs `f` on a live handle; nothing after a panic.
fn with<R>(h: *mut Handle, none: R, f: impl FnOnce(&mut Handle) -> R) -> R {
    if h.is_null() {
        return none;
    }
    // SAFETY: the proxy passes back the pointer scit_coop_new gave it, from one thread.
    let h = unsafe { &mut *h };
    if h.poisoned {
        return none;
    }
    match catch_unwind(AssertUnwindSafe(|| f(h))) {
        Ok(r) => r,
        Err(_) => {
            h.poisoned = true;
            none
        }
    }
}

unsafe fn text(p: *const c_char) -> String {
    if p.is_null() {
        String::new()
    } else {
        CStr::from_ptr(p).to_string_lossy().into_owned()
    }
}

/// 1 when the proxy's structs are the ones this library was built with.
#[no_mangle]
#[allow(clippy::too_many_arguments)]
pub extern "C" fn scit_coop_abi(frame: u32, elem: u32, cmd: u32, status: u32, partner: u32, team: u32, piece: u32, beast: u32, walk: u32, tell: u32) -> i32 {
    use std::mem::size_of;
    (partner as usize == size_of::<ScPartner>()
        && piece as usize == size_of::<ScPiece>()
        && beast as usize == size_of::<ScBeast>()
        && walk as usize == size_of::<ScWalk>()
        && tell as usize == size_of::<ScTell>()
        && team as usize == size_of::<ScTeam>()
        && frame as usize == size_of::<ScFrameIn>()
        && elem as usize == size_of::<ScElem>()
        && cmd as usize == size_of::<ScCmd>()
        && status as usize == size_of::<ScStatus>()) as i32
}

#[no_mangle]
pub extern "C" fn scit_coop_new() -> *mut Handle {
    catch_unwind(|| Box::into_raw(Box::new(Handle { core: Core::new(), data: Vec::new(), pose_a: Vec::new(), pose_b: Vec::new(), poisoned: false })))
        .unwrap_or(std::ptr::null_mut())
}

/// # Safety
/// `h` from `scit_coop_new`, not used afterwards.
#[no_mangle]
pub unsafe extern "C" fn scit_coop_free(h: *mut Handle) {
    if !h.is_null() {
        let _ = catch_unwind(AssertUnwindSafe(|| drop(Box::from_raw(h))));
    }
}

/// 1 if a panic stopped co-op.
#[no_mangle]
pub extern "C" fn scit_coop_poisoned(h: *mut Handle) -> i32 {
    if h.is_null() {
        return 1;
    }
    // SAFETY: see `with`.
    unsafe { (*h).poisoned as i32 }
}

/// # Safety
/// `elems` points to `n` elements (or `n` is 0).
#[no_mangle]
pub unsafe extern "C" fn scit_coop_set_level(h: *mut Handle, at: ScWhere, start: ScVec3, elems: *const ScElem, n: u32) {
    let list: Vec<(u32, ElemKind, [f32; 3], bool)> = if elems.is_null() || n == 0 {
        Vec::new()
    } else {
        std::slice::from_raw_parts(elems, n as usize)
            .iter()
            .filter_map(|e| Some((e.index, ElemKind::from_u8(e.kind)?, v(e.pos), e.had != 0)))
            .collect()
    };
    with(h, (), |h| h.core.set_level(w(at), v(start), &list));
}

#[no_mangle]
pub extern "C" fn scit_coop_clear_level(h: *mut Handle) {
    with(h, (), |h| h.core.clear_level());
}

/// # Safety
/// `data` points to `len` bytes.
#[no_mangle]
pub unsafe extern "C" fn scit_coop_packet(h: *mut Handle, from: u64, is_friend: u8, data: *const u8, len: u32) {
    if data.is_null() || len == 0 || len > 4096 {
        return;
    }
    let bytes = std::slice::from_raw_parts(data, len as usize);
    with(h, (), |h| h.core.packet(from, is_friend != 0, bytes));
}

/// v34: this mod's version, as the other player reads it.
/// # Safety
/// `version` is NUL-terminated (or null).
#[no_mangle]
pub unsafe extern "C" fn scit_coop_set_version(h: *mut Handle, version: *const c_char) {
    let v = text(version);
    with(h, (), |h| h.core.set_version(&v));
}

/// # Safety
/// `name` is NUL-terminated UTF-8 (or null).
#[no_mangle]
pub unsafe extern "C" fn scit_coop_invite(h: *mut Handle, id: u64, name: *const c_char) {
    let name = text(name);
    with(h, (), |h| h.core.invite(id, &name));
}

/// # Safety
/// As `scit_coop_invite`.
#[no_mangle]
pub unsafe extern "C" fn scit_coop_join(h: *mut Handle, id: u64, name: *const c_char) {
    let name = text(name);
    with(h, (), |h| h.core.join(id, &name));
}

/// v16: may friends join me through Steam while I play alone (default yes).
#[no_mangle]
pub extern "C" fn scit_coop_set_open(h: *mut Handle, open: u8) {
    with(h, (), |h| h.core.set_open(open != 0));
}

/// # Safety
/// `name` is NUL-terminated UTF-8 (or null).
#[no_mangle]
pub unsafe extern "C" fn scit_coop_set_name(h: *mut Handle, id: u64, name: *const c_char) {
    let name = text(name);
    with(h, (), |h| h.core.set_name(id, &name));
}

/// v18: my co-op settings (they count for both while I lead).
#[no_mangle]
pub extern "C" fn scit_coop_set_rules(h: *mut Handle, r: ScRules) {
    let rules = Rules {
        team: r.team != 0,
        bubble: r.bubble.min(2),
        limit: r.limit,
        bounce: r.bounce != 0,
        twins: r.twins != 0,
        exit: r.exit != 0,
        combo: r.combo != 0,
        rank: r.rank != 0,
        beasts: r.beasts,
        ice: r.ice.min(100),
    };
    with(h, (), |h| h.core.set_rules(rules));
}

/// v18: Santa is about to die: 1 = a bubble takes him instead. `safe`: solid ground nearby.
#[no_mangle]
pub extern "C" fn scit_coop_fell(h: *mut Handle, safe: ScVec3) -> i32 { with(h, 0, |h| h.core.fell(v(safe)) as i32) }

#[no_mangle]
pub extern "C" fn scit_coop_bounced(h: *mut Handle) { with(h, (), |h| h.core.bounced()); }

/// v18: the Team style now (1 and `out`, or 0).
///
/// # Safety
/// `out` valid.
#[no_mangle]
pub unsafe extern "C" fn scit_coop_team(h: *mut Handle, out: *mut ScTeam) -> i32 {
    if out.is_null() {
        return 0;
    }
    let Some(t) = with(h, None, |h| Some(h.core.team_view())) else { return 0 };
    let r = t.rules;
    *out = ScTeam {
        rules: ScRules {
            team: r.team as u8,
            bubble: r.bubble,
            limit: r.limit,
            bounce: r.bounce as u8,
            twins: r.twins as u8,
            exit: r.exit as u8,
            combo: r.combo as u8,
            rank: r.rank as u8,
            beasts: r.beasts,
            ice: r.ice,
        },
        partner_here: t.partner_here as u8,
        me_down: t.me_down as u8,
        partner_down: t.partner_down as u8,
        exit_closed: t.exit_closed as u8,
        bounce: t.bounce as u8,
        left: t.left,
        falls: t.falls,
        hold: t.hold,
        thaw: t.thaw,
        bubble: sv(t.bubble),
        twin: t.twins.map(|x| x.0),
        twin_state: t.twins.map(|x| x.1 as u8),
    };
    1
}

/// v122: Restart was chosen: 1 = the leader's game was asked and this one follows; 0 = start it again here.
#[no_mangle]
pub extern "C" fn scit_coop_restart(h: *mut Handle) -> i32 { with(h, 0, |h| h.core.restart_asked() as i32) }

/// v122: the answer to CMD_READ_MOVING.
/// # Safety
/// `list` points to `n` pieces (or `n` is 0).
#[no_mangle]
pub unsafe extern "C" fn scit_coop_moving(h: *mut Handle, list: *const ScPiece, n: u32) {
    if list.is_null() || n == 0 {
        return;
    }
    let pieces: Vec<Piece> = std::slice::from_raw_parts(list, n as usize)
        .iter()
        .filter_map(|p| Some(Piece { index: u16::try_from(p.index).ok()?, a: p.a, v: p.v, b: p.b, phase: p.phase as u8 }))
        .collect();
    with(h, (), |h| h.core.moving(&pieces));
}

/// v123: the creatures this game thinks for now, before `scit_coop_frame`.
/// # Safety
/// `list` points to `n` creatures (or `n` is 0).
#[no_mangle]
pub unsafe extern "C" fn scit_coop_herd(h: *mut Handle, list: *const ScBeast, n: u32) {
    let beasts: Vec<Beast> = if list.is_null() || n == 0 {
        Vec::new()
    } else {
        std::slice::from_raw_parts(list, n as usize)
            .iter()
            .filter(|b| [b.pos.x, b.pos.y, b.pos.z, b.yaw].iter().all(|x| x.is_finite()))
            .filter_map(|b| Some(Beast { index: u16::try_from(b.index).ok()?, pos: v(b.pos), yaw: b.yaw, what: b.what as u16, rate: b.rate.min(255) as u8 }))
            .collect()
    };
    with(h, (), |h| h.core.set_herd(&beasts));
}

/// v123: the partner's creatures as they are to be shown now: how many of them are in `out`.
/// # Safety
/// `out` has room for `most`.
#[no_mangle]
pub unsafe extern "C" fn scit_coop_puppets(h: *mut Handle, out: *mut ScBeast, most: u32) -> u32 {
    if out.is_null() {
        return 0;
    }
    let list = with(h, Vec::new(), |h| h.core.puppets());
    let n = list.len().min(most as usize);
    for (k, b) in list.iter().take(n).enumerate() {
        *out.add(k) = ScBeast { index: u32::from(b.index), pos: sv(b.pos), yaw: b.yaw, what: u32::from(b.what), rate: u32::from(b.rate) };
    }
    n as u32
}

/// v123: the answer to CMD_READ_WALKS (`freed`: it asked for one).
/// # Safety
/// `list` points to `n` walkers (or `n` is 0).
#[no_mangle]
pub unsafe extern "C" fn scit_coop_walks(h: *mut Handle, list: *const ScWalk, n: u32, freed: u8) {
    if list.is_null() || n == 0 {
        return;
    }
    let walks: Vec<Walk> = std::slice::from_raw_parts(list, n as usize)
        .iter()
        .filter_map(|k| Some(Walk { index: u16::try_from(k.index).ok()?, pos: v(k.pos), from: v(k.from), to: v(k.to), speed: k.speed, yaw: k.yaw, phase: k.phase as u8 }))
        .collect();
    with(h, (), |h| h.core.walks(&walks, freed != 0));
}

/// v123: the partner's game is to hear of this.
#[no_mangle]
pub extern "C" fn scit_coop_tell(h: *mut Handle, t: ScTell) {
    with(h, (), |h| h.core.tell(Tell { kind: t.kind as u8, index: u16::try_from(t.index).unwrap_or(u16::MAX), pos: v(t.pos), a: t.a }));
}

#[no_mangle]
pub extern "C" fn scit_coop_leave(h: *mut Handle) {
    with(h, (), |h| h.core.leave());
}

/// # Safety
/// `inp` valid; `flags` points to `n` bytes (bit 0 of each element given to set_level, in order).
#[no_mangle]
pub unsafe extern "C" fn scit_coop_frame(h: *mut Handle, inp: *const ScFrameIn, flags: *const u8, n: u32) {
    if inp.is_null() {
        return;
    }
    let i = &*inp;
    let fin = FrameIn {
        now: i.now,
        my_id: i.my_id,
        at: w(i.at),
        in_level: i.in_level != 0,
        in_menus: i.in_menus != 0,
        feet: v(i.feet),
        yaw: i.yaw,
        airborne: i.airborne != 0,
        lives: i.lives,
        at_exit: i.at_exit != 0,
        exit_pos: v(i.exit_pos),
        gate: (i.has_gate != 0).then(|| v(i.gate)),
        dying: i.dying != 0,
        jump_held: i.jump_held != 0,
        game_stamp: i.game_stamp,
        hard_version: i.hard_version,
        loopback: i.loopback != 0,
        pose: if i.pose.is_null() || i.pose_len == 0 || i.pose_len as usize > crate::proto::MAX_POSE {
            Vec::new()
        } else {
            std::slice::from_raw_parts(i.pose, i.pose_len as usize).to_vec()
        },
        paused: i.paused != 0,
        board: u16::try_from(i.board).ok().map(|b| (b, v(i.board_at))),
    };
    let fl: &[u8] = if flags.is_null() || n == 0 { &[] } else { std::slice::from_raw_parts(flags, n as usize) };
    with(h, (), |h| h.core.frame(&fin, fl));
}

/// The next command into `out`: 1, or 0 when there are none left.
///
/// # Safety
/// `out` valid.
#[no_mangle]
pub unsafe extern "C" fn scit_coop_next(h: *mut Handle, out: *mut ScCmd) -> i32 {
    if out.is_null() {
        return 0;
    }
    let got = with(h, None, |h| {
        let cmd = h.core.next_cmd()?;
        let mut c = ScCmd {
            kind: 0,
            index: 0,
            peer: 0,
            at: ScWhere::default(),
            reliable: 0,
            bits: 0,
            value: 0,
            pos: ScVec3::default(),
            yaw: 0.0,
            secs: 0.0,
            data: std::ptr::null(),
            len: 0,
        };
        h.data.clear();
        match cmd {
            Cmd::Send { to, reliable, data } => {
                c.kind = CMD_SEND;
                c.peer = to;
                c.reliable = reliable as u8;
                h.data = data;
            }
            Cmd::SetPresence(s) => {
                c.kind = CMD_SET_PRESENCE;
                h.data = s.into_bytes();
            }
            Cmd::Accept(id) => {
                c.kind = CMD_ACCEPT;
                c.peer = id;
            }
            Cmd::Close(id) => {
                c.kind = CMD_CLOSE;
                c.peer = id;
            }
            Cmd::CollectPresent { index, quiet } => {
                c.kind = CMD_COLLECT_PRESENT;
                c.index = index;
                c.bits = quiet as u32;
            }
            Cmd::MarkElement { index, bits } => {
                c.kind = CMD_MARK_ELEMENT;
                c.index = index;
                c.bits = bits;
            }
            Cmd::SetRespawn { pos, yaw } => {
                c.kind = CMD_SET_RESPAWN;
                c.pos = sv(pos);
                c.yaw = yaw;
            }
            Cmd::StartLevel { at } => {
                c.kind = CMD_START_LEVEL;
                c.at = sw(at);
            }
            Cmd::Teleport { pos } => {
                c.kind = CMD_TELEPORT;
                c.pos = sv(pos);
            }
            Cmd::SetLives(n) => {
                c.kind = CMD_SET_LIVES;
                c.value = n;
            }
            Cmd::Sound { name, pos } => {
                c.kind = CMD_SOUND;
                c.pos = sv(pos);
                h.data = name.as_bytes().to_vec();
            }
            Cmd::Notify { text, secs } => {
                c.kind = CMD_NOTIFY;
                c.secs = secs;
                h.data = text.into_bytes();
            }
            Cmd::WhoIs { id } => {
                c.kind = CMD_WHO_IS;
                c.peer = id;
            }
            Cmd::Unbubble { pos, yaw } => {
                c.kind = CMD_UNBUBBLE;
                c.pos = sv(pos);
                c.yaw = yaw;
            }
            Cmd::Die => c.kind = CMD_DIE,
            Cmd::Respawn => c.kind = CMD_RESPAWN,
            Cmd::Bounced => c.kind = CMD_BOUNCED,
            Cmd::Restart => c.kind = CMD_RESTART,
            Cmd::ReadMoving { only } => {
                c.kind = CMD_READ_MOVING;
                c.index = only.map_or(u32::MAX, u32::from);
            }
            Cmd::Moving(list) => {
                c.kind = CMD_MOVING;
                c.index = list.len() as u32;
                for p in &list {
                    put(&mut h.data, &ScPiece { index: u32::from(p.index), a: p.a, v: p.v, b: p.b, phase: u32::from(p.phase) });
                }
            }
            Cmd::ReadWalks { only } => {
                c.kind = CMD_READ_WALKS;
                c.index = only.map_or(u32::MAX, u32::from);
            }
            Cmd::Walks { list, freed } => {
                c.kind = CMD_WALKS;
                c.index = list.len() as u32;
                c.bits = freed as u32;
                for k in &list {
                    put(&mut h.data, &ScWalk { index: u32::from(k.index), pos: sv(k.pos), from: sv(k.from), to: sv(k.to), speed: k.speed, yaw: k.yaw, phase: u32::from(k.phase) });
                }
            }
            Cmd::Tell(t) => {
                c.kind = CMD_TELL;
                put(&mut h.data, &ScTell { kind: u32::from(t.kind), index: if t.index == u16::MAX { u32::MAX } else { u32::from(t.index) }, pos: sv(t.pos), a: t.a });
            }
            Cmd::Log(s) => {
                c.kind = CMD_LOG;
                h.data = s.into_bytes();
            }
        }
        c.data = h.data.as_ptr();
        c.len = h.data.len() as u32;
        Some(c)
    });
    match got {
        Some(c) => {
            *out = c;
            1
        }
        None => 0,
    }
}

/// # Safety
/// `out` valid.
#[no_mangle]
pub unsafe extern "C" fn scit_coop_status(h: *mut Handle, out: *mut ScStatus) {
    if out.is_null() {
        return;
    }
    let mut s = ScStatus {
        state: State::Idle as u32,
        leader: 0,
        partner_known: 0,
        partner_in_level: 0,
        partner_tag: 255,
        partner_at: ScWhere::default(),
        partner: 0,
        partner_pos: ScVec3::default(),
        partner_here: 0,
        partner_paused: 0,
        partner_board: u32::MAX,
        name: [0; 32],
    };
    with(h, (), |h| {
        let st = h.core.status();
        s.state = st.state as u32;
        s.leader = st.leader as u8;
        s.partner = st.partner;
        for (d, b) in s.name.iter_mut().zip(st.name.bytes().take(31)) {
            *d = b as c_char;
        }
        if let Some(p) = st.presence {
            s.partner_known = 1;
            s.partner_in_level = p.in_level as u8;
            s.partner_tag = p.tag;
            s.partner_at = sw(p.at);
            s.partner_pos = sv(p.pos);
            s.partner_here = h.core.partner_here() as u8;
            s.partner_paused = h.core.partner_paused() as u8;
            s.partner_board = p.board.map_or(u32::MAX, |b| u32::from(b.0));
        }
    });
    *out = s;
}

/// Where to draw the partner now: 1 and `out`, or 0 (not in my level, nothing heard yet).
///
/// # Safety
/// `out` valid.
#[no_mangle]
pub unsafe extern "C" fn scit_coop_view(h: *mut Handle, out: *mut ScVec3) -> i32 {
    if out.is_null() {
        return 0;
    }
    match with(h, None, |h| h.core.view()) {
        Some(p) => {
            *out = sv(p);
            1
        }
        None => 0,
    }
}

/// The partner now, drawn a little in the past: 1 and `out`, or 0 (not in my level, nothing heard yet).
///
/// # Safety
/// `out` valid.
#[no_mangle]
pub unsafe extern "C" fn scit_coop_partner(h: *mut Handle, out: *mut ScPartner) -> i32 {
    if out.is_null() {
        return 0;
    }
    let got = with(h, None, |h| {
        let a = h.core.partner_at()?;
        let (pos, yaw, f, board) = (a.pos, a.yaw, a.f, a.board);
        let (pa, pb) = (a.pose_a.to_vec(), a.pose_b.to_vec());
        h.pose_a = pa;
        h.pose_b = pb;
        Some(ScPartner {
            pos: sv(pos),
            yaw,
            f,
            pose_a: h.pose_a.as_ptr(),
            pose_a_len: h.pose_a.len() as u32,
            pose_b: h.pose_b.as_ptr(),
            pose_b_len: h.pose_b.len() as u32,
            board: board.map_or(u32::MAX, |b| u32::from(b.0)),
            board_at: board.map_or(ScVec3::default(), |b| sv(b.1)),
        })
    });
    match got {
        Some(p) => {
            *out = p;
            1
        }
        None => 0,
    }
}
