"""Writes the mod's own soundtracks: every piece of tools/scores, checked and brought to one loudness.

    python tools/make_music.py <out folder> [--fmod <fmod.dll>] [--render <render_music.exe>] [--wav] [--only text] [--part 1/4] [--jobs 3]
    python tools/make_music.py . --similar            what sounds too much alike
    python tools/make_music.py <out folder> --assets  the finished pieces into assets/carols and the installer's list
With --fmod and --render every piece is recorded with the game's own player (no sound, no game), measured, and levelled to TARGET.
Needs numpy for that; without them the pieces are written as they are. --wav keeps the recordings.
"""
import argparse
import concurrent.futures as cf
import importlib
import json
import os
import re
import subprocess
import sys
import time
import wave
from pathlib import Path

HERE = Path(__file__).parent
sys.path[:0] = [str(HERE), str(HERE / "scores")]
SETS = ["santa", "home", "advent", "rosso", "extra"]   # each with a score for Starlight, Nocturne and Fireside; samples.py has the first nine pieces
GAIN, HALL, TARGET = 4.0, 0.7, -14.0   # the player's gain and hall for these pieces (music_player.cpp), and their loudness in LUFS
STATE = HERE / "scores" / "levels.json"


def loudness(path):
    """(LUFS with the usual gate, peak, share of the energy above 4 kHz in dB, loudest second in LUFS)"""
    import numpy as np
    w = wave.open(str(path))
    sr, n = w.getframerate(), w.getnframes()
    hop, size = sr // 10, 1 << 19
    before = sr   # a second of what came before, for the filter to settle: a piece is measured in stretches, not all in memory at once
    step = (size - before) // hop * hop
    f = np.fft.rfftfreq(size, 1 / sr)
    z = np.exp(-2j * np.pi * f / sr)
    h = (1.53512485958697 - 2.69169618940638 * z + 1.19839281085285 * z ** 2) / (1 - 1.69065929318241 * z + 0.73248077421585 * z ** 2)
    h = h * (1 - 2 * z + z ** 2) / (1 - 1.99004745483398 * z + 0.99007225036621 * z ** 2)
    tail, blocks, peak, e, eh = np.zeros((before, 2)), [], 0.0, 0.0, 0.0
    for _ in range(0, n, step):
        x = np.frombuffer(w.readframes(step), "<i2").reshape(-1, 2) / 32768
        k = len(x) // hop * hop
        peak = max(peak, float(np.abs(x).max()))
        part = np.zeros((size, 2))
        part[:before] = tail
        part[before:before + len(x)] = x
        X = np.fft.rfft(part, axis=0)
        y = (np.fft.irfft(X * h[:, None], size, axis=0)[before:before + k] ** 2).sum(1)
        blocks.append(y.reshape(-1, hop).mean(1))
        q = (np.abs(X) ** 2).sum(1)
        e, eh = e + q.sum(), eh + q[f > 4000].sum()
        if len(x) == step:
            tail = x[-before:]
    b = np.concatenate(blocks)
    m = np.convolve(b, np.ones(4) / 4, "valid")
    lk = -0.691 + 10 * np.log10(np.maximum(m, 1e-12))
    g = m[lk > -70]
    r = -0.691 + 10 * np.log10(g.mean()) - 10
    g = m[lk > max(r, -70)]
    s = np.convolve(b, np.ones(10) / 10, "valid")
    return -0.691 + 10 * np.log10(g.mean()), peak, 10 * np.log10(eh / e), -0.691 + 10 * np.log10(s.max())


def record(a, mid, wav, gain=GAIN, hall=HALL):
    r = subprocess.run([a.render, a.fmod, str(mid), str(wav), str(gain), str(hall)], capture_output=True, text=True)
    assert "loudest" in r.stdout, r.stdout + r.stderr


def one(args):
    a, piece, trim = args
    out = Path(a.out)
    mid = out / f"{piece.name}.mid"
    mid.write_bytes(piece.midi(trim))
    if not a.fmod:
        return piece.name, trim, None
    wav = mid.with_suffix(".wav")
    for _ in range(3):
        record(a, mid, wav)
        l = loudness(wav)
        if abs(l[0] - TARGET) < 0.25:
            break
        trim += TARGET - l[0]
        mid.write_bytes(piece.midi(trim))
    if not a.wav:
        wav.unlink()
    save({piece.name: round(trim, 2)})
    return piece.name, round(trim, 2), l


def save(mine):
    """Adds these trims to the file; several runs over different pieces may end at the same time."""
    lock = STATE.with_suffix(".lock")
    for _ in range(200):
        try:
            os.close(os.open(lock, os.O_CREAT | os.O_EXCL))
            break
        except OSError:
            time.sleep(0.05)
    else:
        raise SystemExit(f"{lock} is in the way")
    try:
        every = json.loads(STATE.read_text()) if STATE.exists() else {}
        STATE.write_text(json.dumps(dict(sorted({**every, **mine}.items())), indent=1))
    finally:
        lock.unlink()


def pieces(only=""):
    import compose
    files = [HERE / "scores" / f"{s}_{k}.txt" for s in SETS for k in ("starlight", "nocturne", "fireside")]
    every = importlib.import_module("samples").PIECES + [p for f in files if f.exists() for p in compose.load(f)]
    return [p for p in every if re.search(only, p.name, re.I)]


def similar(every):
    """What would sound the same: within a soundtrack, two levels in a row that share too much, and tunes that begin alike without meaning to."""
    out = []
    for style in ("Starlight", "Nocturne", "Fireside"):
        mine = [p for p in every if p.name.startswith(style + " ")]
        mine.sort(key=lambda p: (["", "Home", "Door", "Rosso"].index(tag(p.name)[0]) if tag(p.name)[1] else 9, tag(p.name)[1]))
        for p, q in zip(mine, mine[1:]):
            if tag(p.name)[0] != tag(q.name)[0] or not tag(q.name)[1]:
                continue
            same = [w for w, f in (("key", lambda x: x.key), ("beat", lambda x: x.bar), ("speed", lambda x: round(x.bpm / 4)), ("first instrument", lead), ("accompaniment", moves)) if f(p) == f(q)]
            if len(same) >= 3 or "key" in same and "first instrument" in same:
                out.append(f"{p.name} and {tag(q.name)[0]} {tag(q.name)[1]} share {', '.join(same)}")
        seen = {}
        for p in mine:
            o = opening(p)
            if o and o in seen and not any(w in p.name + seen[o] for w in ("Menu", "Results", "Ending", "Home", "Memory")):
                out.append(f"{p.name} begins like {seen[o]}")
            seen.setdefault(o, p.name)
    return out


def tag(name):
    m = re.match(r"\w+ (?:(Home|Door|Rosso) )?(\d\d) - ", name)
    return (m[1] or "", int(m[2])) if m else (name, 0)


def lead(p):
    return p.secs[1].mel[0].split(":", 1)[0].split("@")[0] if p.secs[1].mel else ""


def moves(p):
    return " ".join(sorted(w.split("@")[0].split("/")[0] for w in p.secs[1].lay.split() if w.split(":")[0] not in ("pad", "bass", "drone")))


def opening(p):
    """the steps of the first six notes, with their lengths"""
    lead = next((v for k, v in p.voices.items() if k[0] == "lead" and len(v.notes) >= 6), None)
    n = sorted((n.t, n.p, n.len) for n in lead.notes)[:6] if lead else []
    return tuple((round(b[0] - a[0], 1), b[1] - a[1]) for a, b in zip(n, n[1:]))


def assets(folder):
    """Puts the finished pieces into assets/carols, and their names into the installer's list (the order of CarolCatalog in carol_places.hpp)."""
    names = {p.name for p in pieces()}
    order = []
    for style in ("Starlight", "Nocturne", "Fireside"):
        of = lambda what: [n for n in sorted(names) if n.startswith(f"{style} {what}")]
        order += of("Menu -")
        for s, end in (("", "Santa"), ("Home ", "Home"), ("Door ", "Door"), ("Rosso ", "Rosso")):
            order += [n for n in of(s) if re.match(rf"{style} {s}\d\d - ", n)] + of(f"{end} Ending -")
        order += of("Night -") + of("Results -")
    assert len(order) == len(names) == 279 and set(order) == names
    to = HERE.parent / "assets" / "carols"
    for old in to.glob("*.mid"):
        if old.stem not in names:
            old.unlink()
    for n in order:
        (to / f"{n}.mid").write_bytes((Path(folder) / f"{n}.mid").read_bytes())
    rc = HERE.parent / "native" / "installer" / "setup.rc.in"
    keep = [l for l in rc.read_text(encoding="utf-8").splitlines() if "/assets/carols/" not in l]
    rc.write_text("\n".join(keep + [f'{110 + i} RCDATA "@CMAKE_CURRENT_SOURCE_DIR@/assets/carols/{n}.mid"' for i, n in enumerate(order)]) + "\n", encoding="utf-8", newline="\n")
    print(f"{len(order)} pieces in {to}, {sum(f.stat().st_size for f in to.glob('*.mid')) / 1e6:.1f} MB")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("--fmod")
    ap.add_argument("--render")
    ap.add_argument("--wav", action="store_true")
    ap.add_argument("--only", default="", help="a pattern the names must match")
    ap.add_argument("--part", default="1/1", help="2/4: only the second of four parts, to run several at the same time")
    ap.add_argument("--jobs", type=int, default=3)
    ap.add_argument("--similar", action="store_true", help="only look for pieces that are too much alike")
    ap.add_argument("--assets", action="store_true", help="only take the finished pieces of <out folder> into the mod")
    a = ap.parse_args()
    if a.similar:
        print("\n".join(similar(pieces(a.only)) or ["all different enough"]))
        return
    if a.assets:
        assets(a.out)
        return
    Path(a.out).mkdir(parents=True, exist_ok=True)
    trims = json.loads(STATE.read_text()) if STATE.exists() else {}
    k, n = map(int, a.part.split("/"))
    todo = pieces(a.only)[k - 1::n]
    bad = 0
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        for p, (name, trim, l) in zip(todo, ex.map(one, [(a, p, trims.get(p.name, 0.0)) for p in todo])):
            trims[name] = trim
            wrong = p.check()
            full = [f"{k[0]} {k[1]}" for k, v in p.voices.items() if getattr(v, "volume", 0) > 127.5]
            bad += len(wrong) + len(full)
            print(f"{name:52s} {p.seconds():4.0f} s  {len(p.voices):2d} voices  trim {trim:5.1f}" + (f"  {l[0]:5.1f} LUFS, loudest second {l[3]:5.1f}, peak {l[1]:.2f}, above 4 kHz {l[2]:5.1f} dB" if l else ""))
            for t in wrong + [f"{x} is at full volume" for x in full]:
                print("     !", t)
    print(f"{len(todo)} pieces, {bad} things to look at")


if __name__ == "__main__":
    main()
