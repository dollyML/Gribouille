"""Fabrique les sons de l'essai : un morceau avec batterie, basse et accords, un métronome, une sonnerie."""
import math, random, struct, sys, wave
RATE = 44100
random.seed(4)
def save(path, samples):
    top = max(abs(s) for s in samples)
    with wave.open(path, "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(s / top * 24000)) for s in samples))
def add(out, at, length, f):
    first = int(round(at * RATE))
    for i in range(int(length * RATE)):
        if first + i < len(out): out[first + i] += f(i / RATE)
def song(bpm, bars):
    beat = 60 / bpm
    out = [0.0] * int(round(bars * 4 * beat * RATE))
    chords = [(220, 261.6, 329.6), (174.6, 220, 261.6), (261.6, 329.6, 392), (196, 246.9, 293.7)]
    for bar in range(bars):
        at = bar * 4 * beat
        chord = chords[bar % 4]
        for b in range(4):
            if b % 2 == 0: add(out, at + b * beat, .25, lambda t: 1.0 * math.sin(2 * math.pi * (50 * t + 4 * (1 - math.exp(-t * 30)))) * math.exp(-t * 14))
            else: add(out, at + b * beat, .18, lambda t: (.55 * random.uniform(-1, 1) + .3 * math.sin(2 * math.pi * 190 * t)) * math.exp(-t * 22))
            for h in range(2): add(out, at + (b + h / 2) * beat, .05, lambda t: .16 * random.uniform(-1, 1) * math.exp(-t * 90))
            for h in (0, .75): add(out, at + (b + h) * beat, .22, lambda t: .32 * math.sin(2 * math.pi * chord[0] / 4 * t) * math.exp(-t * 6))
        for note in chord: add(out, at, 4 * beat, lambda t: .07 * math.sin(2 * math.pi * note * t) * (1 + .3 * math.sin(2 * math.pi * 5 * t)) * min(1, t * 8))
    return out
def ring():
    out = [0.0] * int(3 * RATE)
    for at in (0, .2, .4, .6, 1.2, 1.4, 1.6, 1.8): add(out, at, .17, lambda t: math.sin(2 * math.pi * (880 if int(t * 12) % 2 else 1108) * t) * min(1, t * 60) * math.exp(-t * 5))
    return out
save(sys.argv[1] + "/morceau.wav", song(118, 8))
save(sys.argv[1] + "/sonnerie.wav", ring())
