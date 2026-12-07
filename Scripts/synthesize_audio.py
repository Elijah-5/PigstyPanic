#!/usr/bin/env python3
"""Create original sample-free farm-game audio. Deterministic, standard library only."""
from pathlib import Path
import array
import math
import random
import wave

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "SourceArt/Audio"
RATE = 22050

def write(name, samples):
    peak = max((abs(v) for v in samples), default=1) or 1
    scale = .8 / max(1, peak)
    pcm = array.array("h", (int(max(-1, min(1, v * scale)) * 32767) for v in samples))
    with wave.open(str(OUT / (name + ".wav")), "wb") as f:
        f.setnchannels(1); f.setsampwidth(2); f.setframerate(RATE); f.writeframes(pcm.tobytes())

def effect(name, duration, f0, f1=None, noise=0, seed=1):
    rng = random.Random(seed)
    phase = 0
    data = []
    for i in range(int(RATE * duration)):
        t = i / RATE
        progress = t / duration
        freq = f0 + ((f1 if f1 is not None else f0) - f0) * progress
        phase += 2 * math.pi * freq / RATE
        envelope = min(1, t * 150) * (1 - progress) ** 2
        data.append(envelope * (.58 * math.sin(phase) + .16 * math.sin(phase * 2) + noise * rng.uniform(-1, 1)))
    write(name, data)

def melody(name, notes, beat, duration, combat=False):
    data = [0.] * int(duration * RATE)
    def add_note(start, note, length, volume):
        freq = 440 * 2 ** ((note - 69) / 12)
        for j in range(int(length * RATE)):
            index = int(start * RATE) + j
            if index >= len(data): break
            t = j / RATE
            envelope = min(1, t * 200) * math.exp(-t * (6 if note > 55 else 3))
            data[index] += volume * envelope * (math.sin(2*math.pi*freq*t) + .22*math.sin(4*math.pi*freq*t))
    steps = int(duration / beat)
    for step in range(steps):
        add_note(step * beat, notes[step % len(notes)], beat * .9, .23)
        if step % 2 == 0: add_note(step * beat, [48, 53, 55, 48][(step//4)%4], beat*1.5, .18)
        if combat:
            rng = random.Random(step)
            for j in range(int(.045 * RATE)):
                index = int(step*beat*RATE)+j
                if index < len(data): data[index] += rng.uniform(-1,1)*.055*(1-j/(.045*RATE))
    write(name, data)

def main():
    OUT.mkdir(parents=True, exist_ok=True)
    specs = [
        ("click", .08, 700, 1000, 0), ("invalid", .18, 220, 140, .05),
        ("build", .24, 130, 360, .25), ("upgrade", .42, 430, 1000, 0),
        ("launch", .12, 330, 120, .12), ("mortar", .22, 160, 45, .2),
        ("impact", .10, 130, 70, .5), ("explosion", .40, 90, 30, .8),
        ("break", .32, 180, 50, .65), ("collect", .16, 880, 1450, 0),
        ("wave", .65, 310, 460, .05), ("harvest", .42, 500, 900, 0),
        ("sty_hit", .17, 95, 55, .4), ("enemy_out", .19, 340, 120, .12),
        ("pig_step", .07, 160, 90, .25), ("human_step", .09, 100, 65, .35),
        ("pig_oink", .30, 250, 170, .08), ("hit", .08, 190, 85, .25)]
    for i, (name, length, f0, f1, noise) in enumerate(specs): effect(name, length, f0, f1, noise, i)
    melody("music_prepare", [72,76,79,76,74,77,81,77,76,79,83,79,74,71,67,71], .5, 16)
    melody("music_combat", [72,79,76,79,74,81,77,81,76,83,79,83,74,79,71,67], .25, 16, True)
    melody("victory", [72,76,79,84,83,84,88,84], .16, 1.6)
    melody("defeat", [72,69,65,60,60], .24, 1.5)
    rng = random.Random(415)
    last = 0
    ambience = []
    for i in range(RATE * 12):
        last = .995 * last + .005 * rng.uniform(-1,1)
        t = i / RATE
        bird = 0
        phase = t % 4
        if .3 < phase < .75: bird = .025 * math.sin(2*math.pi*(1800*t+85*math.sin(t*35))) * math.sin((phase-.3)/.45*math.pi)**2
        ambience.append(last * .7 + bird)
    write("ambience", ambience)
    print(f"Created {len(list(OUT.glob('*.wav')))} original audio files in {OUT}")

if __name__ == "__main__": main()
