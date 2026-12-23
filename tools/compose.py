"""The composing engine of the mod's own soundtracks (Starlight, Nocturne, Fireside): turns a score (tools/scores/*.py: melodies,
chords, and which instruments do what) into a MIDI file for the game's own player (FMOD with Windows' gm.dls).

What was measured of that player (tools/render_music.cpp): no echo of its own (the mod adds a hall, native/audio/hall.hpp), velocity,
volume and expression each count 40*log10(v/127) dB, the sustain pedal and pan work. LOUD below: how loud each instrument is.

    piece(name, key, bpm, bar, sections, seed)    bar: length in eighths
    S(chords, mel=[...], lay="...", db=0, rit=0)  chords: "Dadd9|Gmaj7 A7sus|..."; mel: "flute@-2: z2A2d4|..." (ABC, unit an eighth)
    lay: kind:instrument[+octave][@dB][/parameter], see LAYERS
"""
import itertools
import math
import random
import re
import struct
from dataclasses import dataclass, field

TPQ, E8 = 480, 240
# program, holds its note, loudness (dB, K-weighted, velocity 127) at notes 30, 36, ... 96
INSTR = {
    "piano":      (  0, 0, [-21, -21, -20, -21, -19, -17, -18, -18, -17, -20, -19, -18]),
    "ep":         (  4, 0, [-16, -15, -15, -13, -13, -13, -13, -13, -13, -13, -12, -11]),
    "celesta":    (  8, 0, [-18, -16, -15, -15, -15, -15, -15, -16, -16, -15, -14, -13]),
    "glock":      (  9, 0, [-16, -17, -17, -17, -17, -16, -15, -15, -15, -15, -19, -23]),
    "musicbox":   ( 10, 0, [-16, -14, -14, -13, -13, -15, -14, -14, -14, -14, -13, -12]),
    "vibes":      ( 11, 0, [-18, -17, -17, -16, -16, -16, -16, -14, -15, -9, -8, -13]),
    "marimba":    ( 12, 0, [-18, -18, -18, -18, -18, -18, -18, -18, -19, -15, -14, -13]),
    "tubular":    ( 14, 0, [-18, -17, -17, -17, -17, -17, -17, -16, -15, -14, -17, -17]),
    "organ":      ( 19, 1, [-18, -18, -17, -17, -17, -17, -16, -15, -17, -17, -17, -16]),
    "nylon":      ( 24, 0, [-17, -16, -16, -16, -16, -16, -17, -14, -14, -14, -15, -16]),
    "bass":       ( 32, 0, [-15, -14, -13, -13, -12, -12, -12, -13, -14, -13, -20, -20]),
    "fretless":   ( 35, 0, [-15, -14, -14, -13, -13, -13, -12, -14, -13, -14, -16, -16]),
    "viola":      ( 41, 1, [-16, -14, -13, -12, -12, -12, -11, -13, -9, -8, -7, -6]),
    "cello":      ( 42, 1, [-15, -16, -16, -14, -14, -14, -13, -13, -12, -11, -11, -8]),
    "contra":     ( 43, 1, [-14, -13, -14, -14, -14, -12, -12, -11, -10, -9, -13, -12]),
    "trem":       ( 44, 1, [-20, -19, -18, -18, -17, -17, -17, -17, -17, -20, -19, -19]),
    "pizz":       ( 45, 0, [-15, -14, -13, -12, -13, -13, -14, -14, -14, -15, -15, -15]),
    "harp":       ( 46, 0, [-13, -12, -12, -12, -12, -12, -14, -14, -13, -13, -16, -15]),
    "timp":       ( 47, 0, [-13, -13, -13, -14, -16, -18, -22, -25, -32, -44, -55, -90]),
    "strings":    ( 48, 1, [-18, -17, -16, -15, -14, -15, -14, -14, -14, -17, -17, -16]),
    "slow":       ( 49, 1, [-16, -15, -16, -14, -14, -16, -14, -15, -14, -17, -16, -16]),
    "synstr":     ( 50, 1, [-18, -16, -15, -15, -14, -14, -14, -14, -14, -13, -12, -11]),
    "choir":      ( 52, 1, [-14, -14, -13, -13, -13, -13, -12, -12, -11, -10, -8, -12]),
    "ooh":        ( 53, 1, [-18, -16, -15, -14, -14, -14, -13, -12, -12, -11, -10, -8]),
    "synvox":     ( 54, 1, [-13, -11, -10, -9, -9, -11, -10, -10, -10, -10, -11, -9]),
    "horn":       ( 60, 1, [-15, -14, -14, -14, -14, -16, -15, -12, -11, -16, -15, -14]),
    "oboe":       ( 68, 1, [-13, -12, -12, -12, -12, -11, -12, -11, -10, -10, -7, -7]),
    "english":    ( 69, 1, [-14, -13, -13, -13, -13, -14, -15, -15, -12, -11, -9, -7]),
    "clarinet":   ( 71, 1, [-14, -14, -14, -13, -13, -13, -12, -11, -11, -7, -11, -10]),
    "flute":      ( 73, 1, [-13, -12, -12, -12, -12, -12, -12, -11, -7, -7, -7, -5]),
    "recorder":   ( 74, 1, [-17, -15, -14, -13, -12, -12, -12, -12, -12, -11, -14, -10]),
    "pan":        ( 75, 1, [-14, -12, -11, -11, -10, -12, -12, -12, -12, -11, -10, -9]),
    "bottle":     ( 76, 1, [-17, -16, -15, -15, -15, -15, -14, -14, -14, -14, -13, -12]),
    "shaku":      ( 77, 1, [-20, -19, -19, -18, -18, -18, -18, -14, -13, -12, -12, -9]),
    "ocarina":    ( 79, 1, [-11, -9, -8, -7, -7, -7, -7, -7, -7, -7, -6, -7]),
    "fantasia":   ( 88, 0, [-18, -17, -16, -15, -15, -15, -14, -11, -11, -13, -12, -11]),
    "warm":       ( 89, 1, [-16, -16, -12, -12, -12, -12, -14, -14, -13, -13, -12, -10]),
    "space":      ( 91, 1, [-11, -10, -10, -10, -10, -12, -12, -12, -12, -11, -10, -10]),
    "bowed":      ( 92, 1, [-19, -17, -17, -15, -15, -15, -14, -14, -14, -14, -13, -8]),
    "metal":      ( 93, 0, [-22, -22, -21, -20, -16, -16, -16, -16, -15, -12, -11, -20]),
    "halo":       ( 94, 1, [-18, -16, -14, -14, -13, -13, -12, -11, -10, -9, -10, -10]),
    "sweep":      ( 95, 1, [-16, -15, -14, -14, -14, -13, -13, -13, -13, -12, -11, -10]),
    "soundtrack": ( 97, 0, [-18, -15, -13, -12, -11, -16, -16, -22, -17, -16, -22, -34]),
    "crystal":    ( 98, 0, [-14, -12, -11, -10, -10, -9, -9, -9, -9, -8, -7, -6]),
    "atmos":      ( 99, 0, [-14, -13, -13, -13, -13, -13, -14, -14, -13, -10, -9, -8]),
    "bright":     (100, 0, [-15, -14, -13, -13, -12, -12, -12, -11, -11, -10, -9, -8]),
    "goblin":     (101, 1, [-20, -18, -17, -16, -16, -16, -16, -16, -15, -15, -14, -12]),
    "echo":       (102, 0, [-20, -20, -19, -19, -18, -17, -16, -15, -14, -13, -10, -10]),
    "star":       (103, 0, [-18, -18, -18, -17, -17, -17, -16, -16, -15, -8, -7, -6]),
    "kalimba":    (108, 0, [-14, -12, -11, -11, -11, -11, -12, -12, -13, -12, -12, -11]),
    "wood":       (115, 0, [-15, -16, -17, -18, -19, -20, -21, -22, -23, -24, -25, -26]),
    "taiko":      (116, 0, [-19, -18, -16, -15, -14, -14, -14, -13, -14, -14, -14, -15]),
    "sea":        (122, 1, [-19, -19, -18, -18, -18, -17, -16, -15, -15, -14, -14, -14]),
}
LETTER = dict(C=0, D=2, E=4, F=5, G=7, A=9, B=11)
MAJOR = {"C": 0, "G": 1, "D": 2, "A": 3, "E": 4, "B": 5, "F#": 6, "C#": 7, "F": -1, "Bb": -2, "Eb": -3, "Ab": -4, "Db": -5, "Gb": -6, "Cb": -7}
MODES = {"": 0, "lyd": 1, "mix": -1, "dor": -2, "m": -3, "phr": -4}
QUALITY = {   # the root, then by how much a tone makes the chord what it is
    "": (0, 4, 7), "m": (0, 3, 7), "5": (0, 7), "sus2": (0, 2, 7), "sus4": (0, 5, 7), "7sus": (0, 5, 10, 7), "9sus": (0, 5, 2, 10, 7), "7": (0, 4, 10, 7),
    "maj7": (0, 4, 11, 7), "m7": (0, 3, 10, 7), "6": (0, 4, 9, 7), "m6": (0, 3, 9, 7), "add9": (0, 4, 2, 7), "madd9": (0, 3, 2, 7), "maj9": (0, 4, 11, 2, 7),
    "m9": (0, 3, 10, 2, 7), "9": (0, 4, 10, 2, 7), "69": (0, 4, 9, 2, 7), "m11": (0, 3, 10, 5, 7), "maj7#11": (0, 4, 11, 6, 7), "add#11": (0, 4, 6, 7),
    "dim": (0, 3, 6), "m7b5": (0, 3, 10, 6), "7b9": (0, 4, 10, 1, 7), "mmaj7": (0, 3, 11, 7), "dim7": (0, 3, 6, 9), "aug": (0, 4, 8),
}
PAN = dict(lead=64, second=46, echo=90, wave=42, rise=42, roll=42, broken=56, pulse=80, drops=86, pad=64, bass=64, drone=64, bells=34, guide=78, shadow=50, wind=64, tick=88, shim=74, beat=64, fall=88, call=30, fig=82)
LEVEL = dict(lead=-1, second=-3, echo=-8, wave=-8, rise=-6, roll=-6, broken=-6, pulse=-9, drops=-4, pad=-5, bass=-8, drone=-10, toll=-4, changes=-3, pend=-4, guide=-6, shadow=-6, wind=-4, tick=-13, shim=-13, beat=-9, fall=-8, call=-8, fig=-8)


def pc_of(name):
    return (LETTER[name[0]] + {"#": 1, "b": -1, "": 0}[name[1:]]) % 12


def key_of(key):
    m = re.fullmatch(r"([A-G][#b]?)\s*(lyd|mix|dor|phr|m|)", key)
    n = MAJOR[m[1]] + MODES[m[2]]
    marks = {}
    for i in range(abs(n)):
        marks["FCGDAEB"[i] if n > 0 else "BEADGCF"[i]] = 1 if n > 0 else -1
    return pc_of(m[1]), marks, max(-7, min(7, n)), m[2] in ("dor", "phr", "m")


def pitch(token, marks):
    m = re.fullmatch(r"([_^=]?)([A-Ga-g])([,']*)", token)
    up = m[2].upper()
    p = 60 + LETTER[up] + (12 if m[2].islower() else 0) + ({"_": -1, "^": 1, "=": 0}[m[1]] if m[1] else marks.get(up, 0))
    return p + 12 * (m[3].count("'") - m[3].count(","))


def melody(abc, marks, bar, what=""):
    """[start, length, note] in eighths; every bar must be full, '-' ties a note to the next."""
    out, tie = [], False
    for n, text in enumerate(abc.replace(" ", "").split("|")):
        here, pos, local = 0.0, 0, dict(marks)
        for m in re.finditer(r"([_^=]?)([A-Ga-gz])([,']*)(\d*)(?:/(\d*))?(-?)", text):
            assert m.start() == pos, (what, n + 1, text)
            pos = m.end()
            length = int(m[4] or 1) / (int(m[5] or 2) if m[5] is not None else 1)
            if m[2] != "z":
                if m[1]:
                    local[m[2].upper()] = {"_": -1, "^": 1, "=": 0}[m[1]]
                p = pitch(m[2] + m[3], local)
                if tie and out[-1][2] == p:
                    out[-1][1] += length
                else:
                    out.append([n * bar + here, length, p])
                tie = bool(m[6])
            here += length
        assert pos == len(text) and abs(here - bar) < 1e-6, (what, "bar", n + 1, text, here)
    return out


@dataclass
class Chord:
    at: float
    len: float
    root: int
    bass: int
    tones: list   # pitch classes, root first
    safe: list = None   # those that do not rub with the melody
    held: set = frozenset()   # the melody's own longer notes here


def chords(text, bar):
    out = []
    for n, names in enumerate(text.split("|")):
        names = names.split()
        for i, c in enumerate(names):
            m = re.fullmatch(r"([A-G][#b]?)([^/]*)(?:/([A-G][#b]?))?", c)
            root = pc_of(m[1])
            out.append(Chord(n * bar + i * bar / len(names), bar / len(names), root, pc_of(m[3]) if m[3] else root, [(root + q) % 12 for q in QUALITY[m[2]]]))
    return out


def near(pc, at):
    return min((p for p in range(20, 109) if p % 12 == pc % 12), key=lambda p: (abs(p - at), p))


@dataclass
class S:
    chords: str
    mel: list = field(default_factory=list)
    lay: str = ""
    db: float = 0
    rit: float = 0    # how much slower the last two bars get (0.2 = 20 %)
    bpm: float = 0    # another tempo from here on


@dataclass
class Note:
    t: float      # eighths from the start
    len: float
    p: int
    db: float
    ms: float = 0   # moved by so much


class Voice:
    def __init__(self, role, instr):
        self.role, self.instr = role, instr
        self.notes, self.swell, self.pans = [], [], []   # swell: (eighth, dB), pans: (eighth, 0-127)


class Piece:
    def __init__(self, name, key, bpm, bar, sections, seed=1, credit=""):
        self.name, self.key, self.bpm, self.bar, self.credit, self.secs = name, key, bpm, bar, credit, sections
        self.tonic, self.marks, self.sf, self.minor = key_of(key)
        self.rng = random.Random(f"{name}{seed}")
        self.voices, self.tempo, self.chords, self.warn = {}, [], [], []
        self.end = 0.0
        self.prev = None
        for i, s in enumerate(sections):
            self.section(s, i, i == len(sections) - 1)

    def voice(self, role, instr):
        return self.voices.setdefault((role, instr), Voice(role, instr))

    # -- one section -----------------------------------------------------------------------------------------------------
    def section(self, s, index, last):
        B, t0 = self.bar, self.end
        cs = chords(s.chords, B)
        bars = len(s.chords.split("|"))
        for c in cs:
            c.at += t0
        self.chords += cs
        if s.bpm:
            self.bpm_now = s.bpm
        base = getattr(self, "bpm_now", self.bpm)
        # The tempo breathes: a touch forward inside every four bars, back at their end.
        for b in range(bars):
            for half in range(2):
                x = ((b % 4) + half / 2) / 4
                f = 1 + 0.018 * math.sin(math.pi * x) - (0.035 if b % 4 == 3 and half else 0)
                if s.rit and b >= bars - 2:
                    f *= 1 - s.rit * ((b - (bars - 2)) * 2 + half + 1) / 4
                self.tempo.append((t0 + (b + half / 2) * B, base * f))
        lines = []
        for text in s.mel:
            m = re.fullmatch(r"(\w+?)([+-]\d)?(?:@(-?\d+))?:\s*(.*)", text, re.S)
            notes = melody(m[4], self.marks, B, f"{self.name} s{index + 1} {m[1]}")
            for n in notes:
                n[0] += t0
                n[2] += 12 * int(m[2] or 0)
            low, top = RANGE.get(m[1], (30, 88))   # a line out of its instrument's soft range moves by whole octaves
            while notes and max(n[2] for n in notes) > top and min(n[2] for n in notes) - 12 >= low:
                notes = [[a, b, q - 12] for a, b, q in notes]
            while notes and min(n[2] for n in notes) < low and max(n[2] for n in notes) + 12 <= top:
                notes = [[a, b, q + 12] for a, b, q in notes]
            got = len(m[4].split("|"))
            assert got == bars, (self.name, f"section {index + 1}", m[1], f"{got} bars of melody, {bars} of chords")
            self.sing("lead" if not lines else "second" if len(lines) == 1 else f"third{len(lines)}", m[1], notes, s.db + int(m[3] or 0))
            lines.append(notes)
        self.busy = [n for l in lines for n in l]
        self.lead = lines[0] if lines else []
        for c in cs:   # a tone a semitone under a held melody note is left out of the harmony
            c.held = {n[2] for n in self.busy if min(n[0] + n[1], c.at + c.len) - max(n[0], c.at) >= 1.5}
            held = {n[2] % 12 for n in self.busy if min(n[0] + n[1], c.at + c.len) - max(n[0], c.at) >= 1.9}
            keep = [t for t in c.tones if (t + 1) % 12 not in held or t == c.root]
            c.safe = keep if len(keep) >= 2 else c.tones
        for token in s.lay.split():
            m = re.fullmatch(r"(\w+?):(\w+?)([+-]\d)?(?:@(-?\d+))?(?:/(.+))?", token)
            assert m and m[2] in INSTR, token
            getattr(self, "do_" + m[1])(m[2], 12 * int(m[3] or 0), LEVEL[m[1]] + s.db + int(m[4] or 0), m[5] or "", cs, t0, bars)
        self.end = t0 + bars * B

    # -- a sung or played line -------------------------------------------------------------------------------------------
    def sing(self, role, instr, notes, db):
        v = self.voice(role, instr)
        level = LEVEL.get(role, -4) + db
        phrases, now = [], []
        for n in notes:
            if now and (n[0] - (now[-1][0] + now[-1][1]) >= 1.5 or n[0] - now[0][0] >= 4 * self.bar - 0.01):
                phrases.append(now)
                now = []
            now.append(n)
        phrases += [now] if now else []
        holds = INSTR[instr][1]
        for ph in phrases:
            top = max(range(len(ph)), key=lambda i: (ph[i][2], ph[i][1]))
            for i, (t, l, p) in enumerate(ph):
                arch = -2.6 + 3.8 * (i / top if top else 1) if i <= top else 1.2 - 3.4 * (i - top) / max(1, len(ph) - 1 - top)
                on_beat = (t % self.bar) == 0
                d = level + 0.8 * arch + (0.5 if on_beat else 0) + self.rng.uniform(-0.4, 0.4)
                if holds:   # high or very long notes carry far enough by themselves
                    d -= min(3, 0.35 * max(0, p - 76)) + (1.2 if l >= self.bar - 0.5 else 0)
                nxt = ph[i + 1] if i + 1 < len(ph) else None
                gap = 0.0
                if nxt and holds:
                    gap = -0.14 if nxt[2] == p else 0.07   # tied to the next note, unless it is the same
                v.notes.append(Note(t, l + gap, p, d, self.rng.uniform(4, 20)))
                if holds:   # a long note swells and lets go
                    if l >= 3:
                        v.swell += [(t, -3.2), (t + l * 0.4, 0), (t + l * 0.62, -0.4), (t + l * 0.97, -4.5)]
                    else:
                        v.swell += [(t, -0.8)]

    # -- the harmony -----------------------------------------------------------------------------------------------------
    def voicing(self, c, n, lo, hi):
        tones = [t for t in c.safe if t != c.bass or len(c.safe) <= n]
        must = [t for t in c.safe[1:3] if t in tones]
        cand = [p for p in range(lo, hi + 1) if p % 12 in tones]
        best, cost = None, 1e9
        for combo in itertools.combinations(cand, min(n, len(cand))):
            have = {p % 12 for p in combo}
            k = 9 * sum(t not in have for t in must) + 3 * (n - len(have)) * (len(tones) >= n)
            for a, b in zip(combo, combo[1:]):
                g = b - a
                k += (7 if g == 1 else 0) + (3 if g < 5 and a < 55 else 0) + (2 * (g - 9) if g > 9 else 0)
            if self.prev:
                k += sum(min(abs(p - q) for q in self.prev) for p in combo) + 0.7 * abs(combo[-1] - self.prev[-1])
            for m in c.held:   # not right beside the melody, nor a ninth off it by a semitone
                k += sum(24 if abs(q - m) == 1 else 16 if abs(q - m) == 13 else 0 for q in combo)
            k += 0.12 * abs(sum(combo) / len(combo) - (lo + hi) / 2)
            if k < cost:
                best, cost = combo, k
        return best

    def do_pad(self, instr, up, db, par, cs, t0, bars):
        """held chords, each voice going to the nearest note of the next; tones that stay are held through. /n voices"""
        n = int(par[0]) if par else 4
        lo, hi = 53 + up, 74 + up
        v, live = self.voice("pad", instr), {}
        self.prev = getattr(self, "pads", {}).get((instr, up))
        each = db - 10 * math.log10(n)
        for c in cs:
            chord = self.voicing(c, n, lo, hi)
            for p in list(live):
                if p not in chord:
                    note = live.pop(p)
                    note.len = c.at - note.t + 0.12
            for p in chord:
                if p not in live:
                    note = Note(c.at, 0, p, each, self.rng.uniform(0, 25))
                    v.notes.append(note)
                    live[p] = note
            self.prev = chord
            span = max(c.len, 4)
            v.swell += [(c.at, -3.5), (c.at + span * 0.45, 0), (c.at + c.len * 0.95, -3.0)]
        for p, note in live.items():
            note.len = t0 + bars * self.bar - note.t + 0.12
        self.__dict__.setdefault("pads", {})[(instr, up)] = self.prev

    def do_bass(self, instr, up, db, par, cs, t0, bars):
        """the lowest note of every chord. /5 with the fifth, /h moving in halves"""
        v, at = self.voice("bass", instr), 43 + up
        old = None
        for c in cs:
            p = near(c.bass, at)
            if old and old.p == p and abs(old.t + old.len - c.at) < 0.2 and par != "h":
                old.len += c.len
            elif par == "h" and c.len >= self.bar:
                fifth = near((c.root + 7) % 12, p + 7)
                v.notes += [Note(c.at, c.len / 2, p, db), Note(c.at + c.len / 2, c.len / 2, fifth, db - 2)]
                old = None
            else:
                old = Note(c.at, c.len, p, db, self.rng.uniform(0, 12))
                v.notes.append(old)
            if par == "5":
                v.notes.append(Note(c.at, c.len, near((c.root + 7) % 12, p + 7), db - 5, 12))
            if INSTR[instr][1]:
                v.swell += [(c.at, -2.5), (c.at + c.len * 0.5, 0), (c.at + c.len * 0.96, -2.5)]

    def do_drone(self, instr, up, db, par, cs, t0, bars):
        """one low note under everything (/note, else the key's own) and its fifth"""
        v = self.voice("drone", instr)
        p = pitch(par, self.marks) + up if par else near(self.tonic, 41 + up)
        L = bars * self.bar
        fifth = 12 if any((p + 8) % 12 in c.tones or (p + 6) % 12 in c.tones for c in cs) else 7   # an octave where the fifth would rub
        v.notes += [Note(t0, L, p, db), Note(t0, L, p + fifth, db - 4)]
        for b in range(0, bars, 4):
            v.swell += [(t0 + b * self.bar, -5), (t0 + (b + 2) * self.bar, 0), (t0 + (b + 3.9) * self.bar, -5)]

    def do_guide(self, instr, up, db, par, cs, t0, bars):
        """an inner line of long notes that moves by the smallest steps, between the melody's own"""
        v, at = self.voice("guide", instr), getattr(self, "guide_at", 57 + up)
        half = self.bar / 2
        for c in cs:
            parts = [(c.at, half), (c.at + half, c.len - half)] if c.len >= self.bar else [(c.at, c.len)]
            for i, (t, l) in enumerate(parts):
                tones = [near(x, at) for x in (c.safe[1:3] if i == 0 else c.safe[1:])]
                p = min(tones, key=lambda q: (abs(q - at) if q != at else 2.5) + 0.25 * abs(q - 57 - up))
                old = v.notes[-1] if v.notes else None
                if old and old.p == p and abs(old.t + old.len - t) < 0.3:
                    old.len += l
                else:
                    v.notes.append(Note(t, l + 0.06, p, db, self.rng.uniform(5, 25)))
                    if INSTR[instr][1]:
                        v.swell += [(t, -3), (t + l * 0.5, 0), (t + l * 0.95, -3)]
                at = p
        self.guide_at = at

    def do_shadow(self, instr, up, db, par, cs, t0, bars):
        """a second voice a third to a sixth under the melody's longer notes"""
        v = self.voice("shadow", instr)
        for t, l, p in self.lead:
            c = self.chord_at(t)
            if l < 2:
                continue
            beside = {n.p for (role, _), o in self.voices.items() if role in ("pad", "guide") for n in o.notes if n.t < t + l and n.t + n.len > t}
            under = [q for q in range(p - 9, p - 2) if q % 12 in c.safe and q - 1 not in beside and q + 1 not in beside]
            if under:
                v.notes.append(Note(t, l, max(under, key=lambda q: (p - q in (3, 4, 8, 9), q)) + up, db, 18))
                if INSTR[instr][1]:
                    v.swell += [(t, -3), (t + l * 0.45, 0), (t + l * 0.96, -4)]

    def chord_at(self, t):
        for c in reversed(self.chords):
            if c.at <= t + 1e-6:
                return c
        return self.chords[0]

    # -- figures ---------------------------------------------------------------------------------------------------------
    def ladder(self, c, up=0, low=43, top=77):
        r = near(c.bass, low + up)
        rest = sorted(p for p in range(r + 5, top + up + 1) if p % 12 in c.safe)
        if c.root != c.bass and c.root not in c.safe:
            rest.append(near(c.root, r + 12))
        return [r] + [p for p in sorted(set(rest)) if p - r != 5 or c.bass != c.root]

    def do_wave(self, instr, up, db, par, cs, t0, bars):
        """rolling eighths over the chord. /digits: which steps of it, one per eighth (- is a rest)"""
        v = self.voice("wave", instr)
        shapes = {8: ["01234321", "02134231", "01324342"], 6: ["012321", "013243", "024312"], 4: ["0123", "0213"], 3: ["013", "024"], 12: ["012343212343"],
                  5: ["01232", "02134"], 7: ["0123432", "0213423"], 10: ["0123432123", "0213243123"]}
        for c in cs:
            lad, n = self.ladder(c, up), round(c.len)
            pat = par or self.rng.choice(shapes.get(n) or [("01234321" * 4)[:n]])
            for i in range(n):
                k = pat[(i + (round(c.at - t0) if par else 0)) % len(pat)]
                if k == "-":
                    continue
                p = lad[min(int(k), len(lad) - 1)]
                v.notes.append(Note(c.at + i, min(n - i + 0.2, 6), p, db + (1.2 if i == 0 else -0.8 if i % 2 else 0) + self.rng.uniform(-0.7, 0.7), self.rng.uniform(-8, 10)))

    def do_rise(self, instr, up, db, par, cs, t0, bars):
        """a run up the chord, left ringing. /k only every k-th chord"""
        v, k = self.voice("rise", instr), int(par or 1)
        for i, c in enumerate(cs):
            if i % k:
                continue
            lad = self.ladder(c, up)[:7]
            for j, p in enumerate(lad):
                v.notes.append(Note(c.at + j * 0.5, max(1, c.len * k - j * 0.5), p, db - 2.5 + 0.55 * j, self.rng.uniform(-6, 8)))

    def do_roll(self, instr, up, db, par, cs, t0, bars):
        """the chord, softly broken from below. /k only every k-th chord"""
        v, k = self.voice("roll", instr), int(par or 1)
        for i, c in enumerate(cs):
            if i % k:
                continue
            lad = self.ladder(c, up, top=72)[:6]
            for j, p in enumerate(lad):
                v.notes.append(Note(c.at, c.len * k, p, db - 3 + 0.5 * j, 42 * j + self.rng.uniform(-6, 6)))

    def do_broken(self, instr, up, db, par, cs, t0, bars):
        """a slow left and right hand (piano, guitar). /0 without the low note"""
        v = self.voice("broken", instr)
        for c in cs:
            lad = self.ladder(c, up, low=45, top=72)
            mid = [p for p in lad[1:] if 52 + up <= p <= 72 + up] or lad[1:]
            n = c.len
            if par != "0":
                v.notes.append(Note(c.at, n, lad[0], db - 1, 0))
            hits = [(2, mid[:2]), (4, mid[1:3]), (5 if self.bar == 6 else 6, mid[2:4])] if n >= 6 else [(n / 2, mid[:2])]
            for at, ps in hits:
                if at >= n:
                    continue
                for j, p in enumerate(ps):
                    v.notes.append(Note(c.at + at, n - at, p, db - 4.5 + self.rng.uniform(-0.8, 0.8), 14 * j + self.rng.uniform(0, 14)))

    def do_pulse(self, instr, up, db, par, cs, t0, bars):
        """a soft heartbeat of two chord tones. /n every n eighths"""
        v, step = self.voice("pulse", instr), int(par or 2)
        for c in cs:
            lad = [p for p in range(57 + up, 73 + up) if p % 12 in c.safe]
            for i in range(0, round(c.len), step):
                k = (i // step) % 2
                for p in (lad[k], lad[min(k + 2, len(lad) - 1)]):
                    v.notes.append(Note(c.at + i, step * 0.9, p, db - 3 + (1 if i == 0 else 0) + self.rng.uniform(-0.6, 0.6), self.rng.uniform(-6, 8)))

    def do_drops(self, instr, up, db, par, cs, t0, bars):
        """single notes like drops, where the melody rests or holds. /n about how many in two bars"""
        v, many = self.voice("drops", instr), int(par or 3)
        last = None
        for b in range(0, bars, 2):
            slots = [t0 + b * self.bar + i for i in range(1, min(2, bars - b) * self.bar)]
            free = [t for t in slots if not any(abs(n[0] - t) < 0.9 for n in self.busy)] or slots
            for t in sorted(self.rng.sample(free, min(len(free), many if bars - b > 1 else max(1, many // 2)))):
                c = self.chord_at(t)
                tones = [p for p in range(72 + up, 89 + up) if p % 12 in c.safe and p != last]
                last = self.rng.choice(tones)
                v.notes.append(Note(t, 5, last, db + self.rng.uniform(-3, 0.5), self.rng.uniform(-10, 25)))

    def do_echo(self, instr, up, db, par, cs, t0, bars):
        """the melody again, further away. /n eighths later"""
        v, late = self.voice("echo", instr), int(par or 3)
        for t, l, p in self.lead:
            c = self.chord_at(t + late)
            if t + late < t0 + bars * self.bar and (p % 12 in c.tones or (l <= 1 and self.rng.random() < 0.5)):
                v.notes.append(Note(t + late, max(l, 2), p + up, db + self.rng.uniform(-0.8, 0.8), self.rng.uniform(0, 20)))

    # -- bells and weather -----------------------------------------------------------------------------------------------
    def do_toll(self, instr, up, db, par, cs, t0, bars):
        """one bell every k bars: /k or /k.note"""
        v, (k, *note) = self.voice("bells", instr), (par or "4").split(".")
        for b in range(0, bars, int(k)):
            c = self.chord_at(t0 + b * self.bar)
            p = pitch(note[0], self.marks) if note else near(c.root, 57)
            v.notes.append(Note(t0 + b * self.bar, self.bar * 1.5, p + up, db + self.rng.uniform(-1, 0.5), 10))

    def do_changes(self, instr, up, db, par, cs, t0, bars):
        """bell ringers: every row rings the same bells in another order (plain hunt), and they swing near and far.
        /step.note.note... highest bell first, one every step eighths"""
        step, *names = par.split(".")
        step, row = float(step), [pitch(n, self.marks) + up for n in names]
        v, t, r = self.voice("bells", instr), t0, 0
        end = t0 + bars * self.bar
        while t < end - 1e-6:
            for i, p in enumerate(row):
                if t >= end - 1e-6:
                    break
                c = self.chord_at(t)
                clash = any((p - x) % 12 in (1, 11) for x in (c.root, *c.tones[1:2]))
                if not clash:
                    v.notes.append(Note(t, step * 3, p, db + (1.5 if i == 0 else 0) + self.rng.uniform(-0.8, 0.8), self.rng.uniform(-12, 12)))
                t += step
            for i in range(r % 2, len(row) - 1, 2):
                row[i], row[i + 1] = row[i + 1], row[i]
            r += 1
        self.near_far(v, t0, bars)

    def do_pend(self, instr, up, db, par, cs, t0, bars):
        """a bell on a rope: the chord's root, then its fifth, from side to side. /n eighths for one way"""
        v, step = self.voice("bells", instr), float(par or self.bar / 2)
        t, i = t0, 0
        while t < t0 + bars * self.bar - 1e-6:
            c = self.chord_at(t)
            p = near(c.root, 58 + up)
            v.notes.append(Note(t, step * 1.8, p if i % 2 == 0 else near((c.root + 7) % 12, p + 4), db - (2 if i % 2 else 0), self.rng.uniform(0, 14)))
            v.pans += [(t, 30 if i % 2 == 0 else 98)]
            t, i = t + step, i + 1
        self.near_far(v, t0, bars)

    def near_far(self, v, t0, bars):
        for b in range(0, bars * 2 + 1):
            x = b / 2
            v.swell.append((t0 + x * self.bar - 0.01 * (b == bars * 2), -13 * (0.5 + 0.5 * math.cos(2 * math.pi * x / 8)) if bars >= 8 else -13 * (0.5 + 0.5 * math.cos(2 * math.pi * x / bars))))
            v.pans.append((t0 + x * self.bar, round(64 + 34 * math.sin(2 * math.pi * x / 8))))

    def do_wind(self, instr, up, db, par, cs, t0, bars):
        """a gust now and then"""
        v = self.voice("wind", instr)
        L = bars * self.bar
        v.notes.append(Note(t0, L, 58 + up, db))
        t = t0
        v.swell.append((t, -24))
        while t < t0 + L - self.bar:
            up_, hold = self.rng.uniform(1, 2.2) * self.bar, self.rng.uniform(1.5, 3) * self.bar
            v.swell += [(t + up_, self.rng.uniform(-5, 0)), (min(t + up_ + hold, t0 + L), -20)]
            t += up_ + hold

    def do_tick(self, instr, up, db, par, cs, t0, bars):
        """a clock far away. /n eighths between two ticks"""
        v, step = self.voice("tick", instr), float(par or 2)
        for i in range(int(bars * self.bar / step)):
            v.notes.append(Note(t0 + i * step, 0.5, (76 if i % 2 == 0 else 71) + up, db - (0 if i % 2 == 0 else 3) + self.rng.uniform(-1, 0.5), self.rng.uniform(-3, 3)))

    def do_fig(self, instr, up, db, par, cs, t0, bars):
        """a small figure that comes back all the time, on the chord's own notes from middle C up. /digits, - is a rest, one step an eighth"""
        v, hits = self.voice("fig", instr), [i for i, k in enumerate(par) if k != "-"]
        for i in range(bars * self.bar):
            k = par[i % len(par)]
            if k == "-":
                continue
            c = self.chord_at(t0 + i)
            lad = [p for p in range(60 + up, 96 + up) if p % 12 in c.safe]
            nxt = min(((h - i % len(par) - 1) % len(par)) + 1 for h in hits)
            v.notes.append(Note(t0 + i, max(1.5, nxt), lad[min(int(k), len(lad) - 1)], db + (1 if i % len(par) == 0 else 0) + self.rng.uniform(-0.7, 0.4), self.rng.uniform(-6, 8)))

    def do_shim(self, instr, up, db, par, cs, t0, bars):
        """two notes of the chord that tremble like light on snow, coming and going. /n of them in an eighth (2)"""
        v, n = self.voice("shim", instr), int(par or 2)
        at = 76 + up
        for c in cs:
            a = near(c.safe[1 % len(c.safe)], at)
            b = min((p for p in range(a + 3, a + 13) if p % 12 in c.safe), default=a + 12)
            for i in range(round(c.len * n)):
                v.notes.append(Note(c.at + i / n, 1.2 / n, a if i % 2 == 0 else b, db + self.rng.uniform(-1.2, 0), self.rng.uniform(-5, 5)))
            v.swell += [(c.at, -9), (c.at + c.len * 0.5, 0), (c.at + c.len * 0.97, -9)]

    def do_fall(self, instr, up, db, par, cs, t0, bars):
        """a run down the chord, like snow from a branch. /k every k-th chord, from its middle"""
        v, k = self.voice("fall", instr), int(par or 2)
        for i, c in enumerate(cs):
            if i % k != k - 1:
                continue
            lad = [p for p in range(67 + up, 92 + up) if p % 12 in c.safe][::-1][:7]
            start = c.at + (c.len / 2 if c.len >= 6 else 0)
            for j, p in enumerate(lad):
                v.notes.append(Note(start + j * 0.5, 3, p, db - 0.8 * j, self.rng.uniform(-6, 10)))

    def do_call(self, instr, up, db, par, cs, t0, bars):
        """a bird far off that answers in the melody's rests. /n every n bars"""
        v, k = self.voice("call", instr), int(par or 2)
        songs = [[(0, 0.5, 1), (0.5, 0.5, 2), (1, 2, 1)], [(0, 0.5, 2), (0.5, 1.5, 0)], [(0, 0.5, 0), (0.5, 0.5, 1), (1, 0.5, 2), (1.5, 2, 1)], [(0, 1, 1), (1.5, 0.5, 1), (2, 1.5, 0)]]
        for b in range(self.rng.randrange(k), bars, k):
            slots = [t0 + b * self.bar + i for i in range(1, self.bar - 1)]
            free = [t for t in slots if not any(n[0] < t + 2.5 and n[0] + min(n[1], 3) > t for n in self.busy)] or slots[-2:]
            t = self.rng.choice(free)
            lad = [p for p in range(76 + up, 91 + up) if p % 12 in self.chord_at(t).safe]
            i0 = self.rng.randrange(max(1, len(lad) - 2))
            for at, l, i in self.rng.choice(songs):
                v.notes.append(Note(t + at, l, lad[min(i0 + i, len(lad) - 1)], db + self.rng.uniform(-2, 0), self.rng.uniform(-8, 8)))

    def do_beat(self, instr, up, db, par, cs, t0, bars):
        """a heart or steps far below: /x.o..... x heavier, o lighter, one step an eighth"""
        v = self.voice("beat", instr)
        for i in range(bars * self.bar):
            k = par[i % len(par)]
            if k in "xo":
                v.notes.append(Note(t0 + i, 2, near(self.chord_at(t0 + i).bass, 40 + up), db - (3.5 if k == "o" else 0) + self.rng.uniform(-0.8, 0.4), self.rng.uniform(-4, 6)))

    # -- to a file -------------------------------------------------------------------------------------------------------
    def seconds(self):
        ev, sec = sorted(self.tempo), 0.0
        for (a, q), (b, _) in zip(ev, ev[1:] + [(self.end, 0)]):
            sec += max(0, b - a) * 30 / q
        return sec

    def midi(self, trim=0.0, only=None, tail=5.0):
        """trim: dB for everything (levels a piece with the others); only: one voice alone, to measure it"""
        def var(n):
            o = [n & 127]
            while n := n >> 7:
                o.insert(0, n & 127 | 128)
            return bytes(o)

        def chunk(ev):
            body, now = b"", 0
            for t, _, d in sorted(ev, key=lambda e: (e[0], e[1])):
                body += var(max(0, t - now)) + d
                now = max(now, t)
            body += var(max(0, end - now)) + b"\xff\x2f\x00"
            return b"MTrk" + struct.pack(">I", len(body)) + body

        def text(kind, s):
            raw = s.encode("ascii", "replace")
            return 0, 0, bytes([0xFF, kind]) + var(len(raw)) + raw

        last_bpm = self.tempo[-1][1]
        end = round((self.end + tail * last_bpm / 30) * E8)
        head = [text(3, self.name), text(2, self.credit or "Composed for Santa Claus in Trouble: Rewrapped (MIT)"),
                (0, 0, bytes([0xFF, 0x58, 4, self.bar if self.bar % 2 else self.bar // 2, 3 if self.bar % 2 else 2, 24, 8])),
                (0, 0, bytes([0xFF, 0x59, 2, self.sf & 0xFF, self.minor]))]
        head += [(round(t * E8), 1, b"\xff\x51\x03" + round(60000000 / q).to_bytes(3, "big")) for t, q in self.tempo]
        ms = lambda v: v * self.bpm / 60000 * TPQ
        chunks, free, until = [chunk(head)], [c for c in range(16) if c != 9], {}
        spans = {k: (min(n.t for n in v.notes), max(n.t + n.len for n in v.notes)) for k, v in self.voices.items()}
        spare = len(self.voices) - 15   # so many voices take over the channel of one that has finished long before
        for (role, instr), v in sorted(self.voices.items(), key=lambda x: spans[x[0]][0]):
            first, stop = spans[role, instr]
            done = [c for c, t in until.items() if t + 6 < first]
            if (spare > 0 and done) or not free:
                assert done, (self.name, len(self.voices), "voices at once")
                ch, spare = min(done, key=until.get), spare - 1
            else:
                ch = free.pop(0)
            taken, until[ch] = ch in until, stop
            at0 = max(0, round((first - 2) * E8)) if taken else 0
            if only and (role, instr) != only:
                continue
            prog, _, loud = INSTR[instr]
            fix = lambda p: -13 - (loud[0] if p <= 30 else loud[-1] if p >= 96 else loud[(p - 30) // 6] + (loud[(p - 30) // 6 + 1] - loud[(p - 30) // 6]) * ((p - 30) % 6) / 6)
            want = [n.db + fix(n.p) for n in v.notes]
            top = max(want)   # the loudest note at velocity 120, the channel's volume does the rest
            vol = 127 * 10 ** ((top + trim) / 40)
            v.volume = vol
            ev = [(at0, 0, bytes([0xC0 | ch, prog])), (at0, 0, bytes([0xB0 | ch, 7, max(1, min(127, round(vol)))])), (at0, 0, bytes([0xB0 | ch, 10, PAN.get(role, 64)])), (at0, 0, bytes([0xB0 | ch, 11, 127]))]
            for n, w in zip(v.notes, want):
                a = max(0, round(n.t * E8 + ms(n.ms)))
                b = max(a + 40, round((n.t + n.len) * E8 + (ms(n.ms) if n.ms < 60 else 0)))
                ev.append((a, 3, bytes([0x90 | ch, n.p, max(8, min(127, round(120 * 10 ** ((w - top) / 40))))])))
                ev.append((min(b, end - 10), 2, bytes([0x80 | ch, n.p, 0])))
            swell = sorted(v.swell)
            for (a, x), (b, y) in zip(swell, swell[1:] + [(stop, swell[-1][1] if swell else 0)]):
                steps = max(1, min(48, int((b - a) * 4)))
                for i in range(steps):
                    q = i / steps
                    q = q * q * (3 - 2 * q)
                    ev.append((round((a + (b - a) * i / steps) * E8), 1, bytes([0xB0 | ch, 11, max(1, min(127, round(127 * 10 ** ((x + (y - x) * q) / 40))))])))
            for t, x in v.pans:
                ev.append((round(t * E8), 1, bytes([0xB0 | ch, 10, max(0, min(127, x))])))
            chunks.append(chunk(ev))
        return b"MThd" + struct.pack(">IHHH", 6, 1, len(chunks), TPQ) + b"".join(chunks)

    # -- what a program can hear -----------------------------------------------------------------------------------------
    def check(self):
        """held semitone and minor-ninth clashes between voices, and notes out of an easy range"""
        out = list(self.warn)
        main = [(k, n) for k, v in self.voices.items() if k[0] in ("lead", "second", "third2", "pad", "bass", "guide", "shadow", "drone") for n in v.notes]
        main.sort(key=lambda x: x[1].t)
        for i, (k, a) in enumerate(main):
            for l, b in main[i + 1:]:
                if b.t >= a.t + a.len:
                    break
                both = min(a.t + a.len, b.t + b.len) - b.t
                d = abs(a.p - b.p)
                hi, lo = (a, b) if a.p > b.p else (b, a)
                if both >= (2.6 if {k[0], l[0]} == {"lead", "bass"} else 1.9) and k != l and (d == 1 or (d > 11 and (hi.p - lo.p) % 12 == 1)):
                    out.append(f"bar {int(b.t // self.bar) + 1}: {k[0]} {a.p} and {l[0]} {b.p} rub for {both:.1f} eighths")
        for (role, instr), v in self.voices.items():
            hi, lo = max(n.p for n in v.notes), min(n.p for n in v.notes)
            low, top = RANGE.get(instr, (30, 88)) if role in ("lead", "second", "third2") else (24, 91)
            if hi > top or lo < low:
                out.append(f"{role} {instr} goes from {lo} to {hi}")
        for role in ("lead", "second", "third2"):
            for (r, instr), v in self.voices.items():
                if r != role:
                    continue
                for a, nx in zip(v.notes, v.notes[1:] + [None]):
                    if a.len < 2.9:
                        continue
                    c = self.chord_at(a.t + 0.01)
                    if a.len >= c.len * 1.4 or a.t + a.len > c.at + c.len + 0.5:   # held over a change: the later chord counts too
                        cc = [c, self.chord_at(a.t + a.len - 0.6)]
                    else:
                        cc = [c]
                    for c in cc:
                        i, have = (a.p - c.root) % 12, {(t - c.root) % 12 for t in c.tones}
                        minor, sus = 3 in have, 5 in have and 3 not in have and 4 not in have
                        fine = i in have or i == 2 and 1 not in have or i == 5 and (minor or sus) or i == 9 and 8 not in have or i == 11 and 4 in have and 10 not in have or i == 10 and (minor or sus)
                        if not fine and not (a.len <= self.bar / 2 + 0.2 and nx and nx.t - a.t - a.len < 0.5 and abs(nx.p - a.p) <= 2):
                            out.append(f"bar {int(a.t // self.bar) + 1}: {role} {instr} holds {NAMES[a.p % 12]} over {NAMES[c.root]} {sorted(have)}")
        return out


# where a singing instrument sounds soft and natural: nothing shrill
RANGE = dict(flute=(56, 86), strings=(55, 81), ooh=(53, 79), choir=(48, 79), cello=(36, 76), horn=(41, 74), oboe=(58, 80), english=(52, 77), clarinet=(50, 81),
             recorder=(59, 84), viola=(48, 76), pan=(55, 82), ocarina=(60, 82), shaku=(52, 80), halo=(48, 80), organ=(40, 79), vibes=(48, 88), harp=(40, 89))
NAMES = "C C# D Eb E F F# G Ab A Bb B".split()


def piece(*a, **k):
    return Piece(*a, **k)


# Our own tunes that come back in other pieces: the way home (whole only in Home at Last), and what Memory Lane remembers.
OWN = {"Way Home": ("G", 6, "ours", "G4A2|B3AG2|d4B2|A4D2|G4A2|B3cd2|e4d2|B4d2|e4c2|d4B2|c3BA2|B4D2|G4A2|B3ed2|A3BA2|G6"),
       "Courtyards": ("D", 8, "ours", "z2A2d3e|f4e2B2|d6ef|e8"),
       "Woods": ("F", 6, "ours", "c4A2|d3cA2|F4A2|G6|z2A2c2|f4e2|d3cd2|c6"),
       "Climb": ("D", 8, "ours", "D4E2F2|A6E2|F4D2B,2|C8"),
       "Lanterns": ("E", 6, "ours", "G4B2|d4B2|c3BA2|B6|e4c2|B4G2|A3GF2|F6"),
       "First Star": ("D", 6, "ours", "A4d2|f3ed2|e4B2|A6|A4d2|f3ga2|b4a2|f6")}


def carol(name, first, last, key, stretch=1.0, bar=8):
    """bars first to last of a carol (carol_tunes.py has them note by note), put on the same steps of another key, as ABC in bars of `bar`"""
    from carol_tunes import TUNES
    song = OWN.get(name) or TUNES[name]
    k = re.fullmatch(r"([A-G][#b]?)\s*(.*)", key)
    old, new = key_of(song[0])[1], key_of(key)[1]
    shift = ("CDEFGAB".index(k[1][0]) - "CDEFGAB".index(song[0][0]) + 3) % 7 - 3
    notes, at = [], 0.0
    for text in song[3].split("|")[first - 1:last]:
        local = {}
        for m in re.finditer(r"([_^=]?)([A-Ga-gz])([,']*)(\d*)(?:/(\d*))?(-?)", text):
            length = int(m[4] or 1) / (int(m[5] or 2) if m[5] is not None else 1) * stretch
            if m[2] == "z":
                notes.append((at, length, None))
            else:
                up = m[2].upper()
                if m[1]:
                    local[up] = {"_": -1, "^": 1, "=": 0}[m[1]] - old.get(up, 0)
                step = "CDEFGAB".index(up) + 7 * m[2].islower() + 7 * (m[3].count("'") - m[3].count(",")) + shift
                notes.append((at, length, (step, local.get(up, 0))))
            at += length
    assert abs(at / bar - round(at / bar)) < 1e-6, (name, at, "eighths do not fill bars of", bar)
    out, num = [""] * round(at / bar), lambda x: str(int(x)) if x == int(x) else f"{int(x * 2)}/2" if x * 2 == int(x * 2) else f"{int(x * 4)}/4"
    for t, l, n in notes:
        while l > 1e-6:
            b = int(t / bar + 1e-6)
            here = min(l, (b + 1) * bar - t)
            if n is None:
                out[b] += "z" + num(here)
            else:
                letter, octave = "CDEFGAB"[n[0] % 7], n[0] // 7
                sharp = new.get(letter, 0) + n[1]
                out[b] += {-2: "_", -1: "_", 0: "=", 1: "^", 2: "^"}[sharp] + (letter if octave < 1 else letter.lower()) + ("," * -octave if octave < 0 else "'" * (octave - 1)) + num(here) + ("-" if l - here > 1e-6 else "")
            t, l = t + here, l - here
    return "|".join(out)


def load(path):
    """the pieces of a score file (tools/scores/*.txt):
        == name ; key ; bpm ; bar                 a piece (bar: its length in eighths)
        A 1 r20 b66 : chords                      a section: its letter, louder or softer (dB), slower at its end (%), another tempo
        flute@-2: melody                          its lines, the first one leads
        ~ layers
    &A stands for the chords (or the first line, &A.2 the second) of section A, &A:6 for its first six bars, &A:-2 for its last two; (...)*2 plays it twice.
    {Coventry Carol 1-8 Cm x2} in a line: those bars of the carol, in the piece's key or another one, twice as slow."""
    out, head, secs, seen = [], None, [], {}

    def cut(ref, at):
        m = re.fullmatch(r"&(\w+'*)(?:\.(\d))?(?::(-?\d+))?", ref)
        if not m:
            return ref
        src = seen[m[1]]
        text = src.chords if at is None else src.mel[int(m[2] or at + 1) - 1].split(":", 1)[1].strip()
        n = int(m[3] or 0)
        return "|".join(text.split("|")[:n] if n > 0 else text.split("|")[n:] if n < 0 else text.split("|"))

    def full(text, at=None):
        text = re.sub(r"\{([^{}]*?) (\d+)-(\d+)(?: ([A-G][^ {}]*(?: (?:mix|dor|lyd|phr))?))?(?: x([\d.]+))?\}",
                      lambda m: carol(m[1], int(m[2]), int(m[3]), m[4] or head[1], float(m[5] or 1), int(head[3])), text)
        while m := re.search(r"\(([^()]*)\)\*(\d+)", text):
            text = text[:m.start()] + "|".join([m[1]] * int(m[2])) + text[m.end():]
        return "|".join(cut(t.strip(), at) for t in text.split("|"))

    def close():
        if head:
            try:
                out.append(Piece(head[0], head[1], float(head[2]), int(head[3]), secs))
            except (AssertionError, KeyError, TypeError, IndexError, ValueError) as e:
                raise SystemExit(f"{path}: {head[0]}: {type(e).__name__} {e}")

    for n, line in enumerate(open(path, encoding="utf-8"), 1):
        line = line.split("#!")[0].rstrip()
        if not line or line.startswith("//"):
            continue
        try:
            if line.startswith("== "):
                close()
                head, secs, seen = [x.strip() for x in line[3:].split(";")], [], {}
            elif line.startswith("~"):
                secs[-1].lay = line[1:].strip()
            elif m := re.fullmatch(r"([A-Z]\w*'*)((?: +(?:[+-]?[\d.]+|r\d+|b\d+))*) *: *(.*)", line):
                s = S(full(m[3]), [])
                for o in m[2].split():
                    if o[0] == "r":
                        s.rit = int(o[1:]) / 100
                    elif o[0] == "b":
                        s.bpm = float(o[1:])
                    else:
                        s.db = float(o)
                seen[m[1]] = s
                secs.append(s)
            else:
                who, abc = line.split(":", 1)
                secs[-1].mel.append(f"{who.strip()}: {full(abc.strip(), 0)}")
        except Exception as e:
            raise SystemExit(f"{path}:{n}: {e!r}\n  {line}")
    close()
    return out
