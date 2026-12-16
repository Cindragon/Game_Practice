"""Generate the game's sound effects and music (all original, synthesised from code).

Run from the repository root:  python tools/make_sounds.py
Writes 16-bit mono WAV files into Snakegame/, Doodlejumpgame/, Tetrisgame/ and mainmenu/.
Only the Python standard library is used, so the output is reproducible and license-free.
"""
import math
import os
import random
import struct
import wave

RATE = 22050
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


# ---------- basic building blocks ----------

def note_freq(name):
    """'A4' -> 440.0, 'C#5' -> ..., None/'-' -> rest."""
    if name in (None, "-"):
        return 0.0
    names = {"C": -9, "D": -7, "E": -5, "F": -4, "G": -2, "A": 0, "B": 2}
    semis = names[name[0]]
    rest = name[1:]
    if rest.startswith("#"):
        semis += 1
        rest = rest[1:]
    elif rest.startswith("b"):
        semis -= 1
        rest = rest[1:]
    octave = int(rest)
    return 440.0 * 2 ** ((semis + (octave - 4) * 12) / 12)


def osc(kind, phase):
    p = phase % 1.0
    if kind == "sine":
        return math.sin(2 * math.pi * p)
    if kind == "square":
        return 1.0 if p < 0.5 else -1.0
    if kind == "pulse":            # 25 % duty: thinner, brighter
        return 1.0 if p < 0.25 else -1.0
    if kind == "triangle":
        return 4 * abs(p - 0.5) - 1
    raise ValueError(kind)


def tone(freq_start, freq_end, seconds, kind="square", volume=0.5, attack=0.005, release=0.05, curve=1.0):
    """A tone whose pitch glides from freq_start to freq_end, with a simple attack/release envelope."""
    n = int(seconds * RATE)
    out = []
    phase = 0.0
    for i in range(n):
        t = i / max(1, n - 1)
        f = freq_start + (freq_end - freq_start) * (t ** curve)
        phase += f / RATE
        env = 1.0
        if i < attack * RATE:
            env = i / (attack * RATE)
        remaining = (n - i) / RATE
        if remaining < release:
            env *= remaining / release
        out.append(osc(kind, phase) * env * volume)
    return out


def noise(seconds, volume=0.3, decay=6.0):
    rnd = random.Random(7)
    n = int(seconds * RATE)
    return [(rnd.random() * 2 - 1) * volume * math.exp(-decay * i / RATE) for i in range(n)]


def mix(*tracks):
    length = max(len(t) for t in tracks)
    out = [0.0] * length
    for t in tracks:
        for i, v in enumerate(t):
            out[i] += v
    return out


def concat(*parts):
    out = []
    for p in parts:
        out.extend(p)
    return out


def silence(seconds):
    return [0.0] * int(seconds * RATE)


def save(path, samples, peak=0.85):
    top = max(1e-9, max(abs(s) for s in samples))
    scale = peak / top if top > peak else 1.0
    full = os.path.join(ROOT, path)
    with wave.open(full, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(max(-1, min(1, s * scale)) * 32767)) for s in samples))
    print(f"{path}: {len(samples) / RATE:.2f} s, {os.path.getsize(full) // 1024} KB")


# ---------- sound effects ----------

def sfx_eat():
    # soft rising "pop"
    return concat(tone(520, 1040, 0.07, "triangle", 0.6, release=0.03),
                  tone(1040, 1100, 0.05, "sine", 0.4, release=0.04))


def sfx_die():
    # falling buzz with a noisy crunch at the start
    return mix(tone(420, 90, 0.55, "square", 0.35, release=0.15, curve=0.6), noise(0.18, 0.25, 18))


def sfx_jump():
    # springy upward "boing"
    return mix(tone(260, 720, 0.16, "triangle", 0.6, release=0.06, curve=0.5),
               tone(520, 1440, 0.16, "sine", 0.15, release=0.06, curve=0.5))


def sfx_fall():
    # long descending whistle
    return tone(1400, 160, 1.3, "sine", 0.45, attack=0.02, release=0.3, curve=0.8)


def sfx_line():
    # bright ascending arpeggio
    notes = ["C5", "E5", "G5", "C6"]
    return concat(*[tone(note_freq(n), note_freq(n), 0.06, "pulse", 0.35, release=0.03) for n in notes],
                  tone(note_freq("E6"), note_freq("E6"), 0.18, "pulse", 0.3, release=0.15))


def sfx_select():
    return concat(tone(880, 880, 0.035, "square", 0.3, release=0.015),
                  tone(1320, 1320, 0.05, "square", 0.25, release=0.04))


# ---------- music ----------

def render_song(bpm, melody, bass, lead="pulse", lead_vol=0.22, bass_vol=0.28, note_len=0.5):
    """melody/bass: lists of (note, beats). note_len: fraction of 1 beat each note sounds (staccato)."""
    beat = 60.0 / bpm

    def voice(notes, kind, vol, octave_shift_release):
        out = []
        for name, beats in notes:
            dur = beats * beat
            sound = min(dur, max(0.06, dur * note_len)) if octave_shift_release else dur * 0.9
            f = note_freq(name)
            if f == 0:
                out.extend(silence(dur))
            else:
                part = tone(f, f, sound, kind, vol, attack=0.004, release=min(0.08, sound * 0.5))
                out.extend(part)
                out.extend(silence(dur - sound))
        return out

    return mix(voice(melody, lead, lead_vol, True), voice(bass, "triangle", bass_vol, False))


def song_menu():
    # Cheerful 8-bar loop in C major, 120 BPM. Original melody.
    e = 0.5  # eighth note
    melody = []
    for bar in [
        ["E5", "G5", "C6", "G5", "E5", "G5", "C6", "D6"],
        ["C6", "A5", "E5", "A5", "C6", "B5", "A5", "E5"],
        ["F5", "A5", "C6", "A5", "F5", "A5", "D6", "C6"],
        ["B5", "G5", "D5", "G5", "B5", "D6", "B5", "G5"],
        ["E5", "G5", "C6", "E6", "D6", "C6", "G5", "E5"],
        ["A5", "C6", "E6", "C6", "A5", "G5", "E5", "C5"],
        ["F5", "A5", "C6", "F5", "G5", "B5", "D6", "G5"],
        ["C6", "G5", "E5", "G5", "C6", "-", "-", "-"],
    ]:
        melody += [(n, e) for n in bar]
    bass = []
    for root in ["C3", "A2", "F2", "G2", "C3", "A2", "F2", "C3"]:
        bass += [(root, 1)] * 4
    # bar 7 splits F / G
    bass[24:28] = [("F2", 1), ("F2", 1), ("G2", 1), ("G2", 1)]
    return render_song(120, melody, bass, lead="pulse", lead_vol=0.2, note_len=0.7)


def song_blocks():
    # Driving 8-bar loop in A minor, 140 BPM. Original melody.
    e = 0.5
    melody = []
    for bar in [
        ["A4", "C5", "E5", "C5", "A4", "E5", "A5", "E5"],
        ["F4", "A4", "C5", "A4", "F5", "E5", "C5", "A4"],
        ["G4", "C5", "E5", "G5", "E5", "C5", "G4", "C5"],
        ["D5", "B4", "G4", "B4", "D5", "G5", "D5", "B4"],
        ["A4", "E5", "A5", "E5", "C5", "E5", "A5", "C6"],
        ["F5", "E5", "D5", "C5", "A4", "C5", "F5", "A5"],
        ["G#5", "E5", "B4", "E5", "G#5", "B5", "G#5", "E5"],
        ["B4", "D5", "E5", "G#5", "B5", "-", "E5", "-"],
    ]:
        melody += [(n, e) for n in bar]
    bass = []
    for root, fifth in [("A2", "E3"), ("F2", "C3"), ("C3", "G3"), ("G2", "D3"),
                        ("A2", "E3"), ("F2", "C3"), ("E2", "B2"), ("E2", "B2")]:
        bass += [(root, e), (fifth, e)] * 4
    return render_song(140, melody, bass, lead="square", lead_vol=0.17, bass_vol=0.24, note_len=0.6)


if __name__ == "__main__":
    save("Snakegame/eat.wav", sfx_eat())
    save("Snakegame/die.wav", sfx_die())
    save("Doodlejumpgame/jump.wav", sfx_jump())
    save("Doodlejumpgame/fall.wav", sfx_fall())
    save("Tetrisgame/line.wav", sfx_line())
    save("Tetrisgame/music.wav", song_blocks())
    save("mainmenu/select.wav", sfx_select())
    save("mainmenu/bgm.wav", song_menu())
