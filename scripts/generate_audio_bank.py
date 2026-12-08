#!/usr/bin/env python3
"""Generates a complete 16-bit arcade SFX bank (12 WAVs) and 3 seamless looping
retro fighting BGM tracks (menu, fight, fight_pinch) in assets/sfx/ and assets/bgm/
using only Python stdlib.
"""

import math
import os
import random
import struct
import wave

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, "assets")
SR = 22050


def write_wav(path: str, samples: list[float], sample_rate: int = SR) -> None:
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with wave.open(path, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(sample_rate)
        pcm = bytearray()
        for s in samples:
            clamped = max(-1.0, min(1.0, s))
            pcm.extend(struct.pack("<h", int(clamped * 32767)))
        wf.writeframes(bytes(pcm))


def generate_sfx_bank() -> None:
    rng = random.Random(1993)

    # 1. whiff.wav (air whoosh)
    n = int(SR * 0.10)
    out, lp = [], 0.0
    for i in range(n):
        t = i / n
        env = math.sin(math.pi * t) ** 1.3
        lp += (0.08 + 0.30 * (1.0 - t)) * (rng.uniform(-1.0, 1.0) - lp)
        out.append(lp * env * 0.72)
    write_wav(os.path.join(ASSETS, "sfx", "whiff.wav"), out)

    # 2. hit_light.wav (crisp snappy jab/short hit)
    n = int(SR * 0.11)
    out, ph = [], 0.0
    for i in range(n):
        t = i / n
        freq = 320.0 * ((1.0 - t) ** 2.4) + 85.0
        ph += 2.0 * math.pi * freq / SR
        body = math.sin(ph) * ((1.0 - t) ** 2.2)
        snap = rng.uniform(-1.0, 1.0) * ((1.0 - t) ** 6.0)
        out.append((body * 0.65 + snap * 0.75) * 0.85)
    write_wav(os.path.join(ASSETS, "sfx", "hit_light.wav"), out)

    # 3. hit.wav (solid medium MP/MK impact!)
    n = int(SR * 0.16)
    out, ph = [], 0.0
    for i in range(n):
        t = i / n
        freq = 265.0 * ((1.0 - t) ** 2.2) + 60.0
        ph += 2.0 * math.pi * freq / SR
        body = math.sin(ph) * ((1.0 - t) ** 1.65)
        crack = rng.uniform(-1.0, 1.0) * ((1.0 - t) ** 5.0)
        out.append((body * 0.72 + crack * 0.68) * 0.90)
    write_wav(os.path.join(ASSETS, "sfx", "hit.wav"), out)

    # 4. hit_heavy.wav (booming fierce / sweep / special impact!)
    n = int(SR * 0.22)
    out, ph = [], 0.0
    for i in range(n):
        t = i / n
        freq = 220.0 * ((1.0 - t) ** 2.0) + 42.0
        ph += 2.0 * math.pi * freq / SR
        body = math.sin(ph) * ((1.0 - t) ** 1.35)
        sub = math.sin(ph * 0.5) * ((1.0 - t) ** 1.8)
        crack = rng.uniform(-1.0, 1.0) * ((1.0 - t) ** 4.2)
        out.append((body * 0.65 + sub * 0.45 + crack * 0.65) * 0.95)
    write_wav(os.path.join(ASSETS, "sfx", "hit_heavy.wav"), out)

    # 4. block.wav (tight metallic/wood guard clack)
    n = int(SR * 0.10)
    out = []
    for i in range(n):
        t = i / n
        env = (1.0 - t) ** 3.2
        tone = math.sin(2.0 * math.pi * 680.0 * i / SR) * 0.48
        tone += math.sin(2.0 * math.pi * 1140.0 * i / SR) * 0.34
        click = rng.uniform(-1.0, 1.0) * ((1.0 - t) ** 7.0) * 0.45
        out.append((tone * env + click) * 0.85)
    write_wav(os.path.join(ASSETS, "sfx", "block.wav"), out)

    # 5. hadouken.wav (energy surge + blast)
    n = int(SR * 0.34)
    out, p1, p2 = [], 0.0, 0.0
    for i in range(n):
        t = i / n
        env = min(1.0, t * 14.0) * ((1.0 - t) ** 1.15)
        f1 = 180.0 + 440.0 * math.sin(math.pi * min(1.0, t * 1.4))
        p1 += 2.0 * math.pi * f1 / SR
        p2 += 2.0 * math.pi * (f1 * 1.5) / SR
        w = math.sin(p1) * 0.55 + math.sin(p2) * 0.30
        whoosh = rng.uniform(-1.0, 1.0) * 0.25 * (1.0 - t)
        out.append((w + whoosh) * env * 0.85)
    write_wav(os.path.join(ASSETS, "sfx", "hadouken.wav"), out)

    # 6. special.wav (rising Shoryuken / Flash Kick / Psycho Crusher power sweep)
    n = int(SR * 0.30)
    out, ph = [], 0.0
    for i in range(n):
        t = i / n
        env = min(1.0, t * 18.0) * ((1.0 - t) ** 1.1)
        freq = 160.0 + 760.0 * (t ** 1.3)
        ph += 2.0 * math.pi * freq / SR
        saw = (2.0 * ((ph / (2.0 * math.pi)) % 1.0) - 1.0) * 0.38
        sine = math.sin(ph) * 0.42
        air = rng.uniform(-1.0, 1.0) * 0.28 * (1.0 - t * 0.6)
        out.append((saw + sine + air) * env * 0.82)
    write_wav(os.path.join(ASSETS, "sfx", "special.wav"), out)

    # 7. knockdown.wav (heavy floor thud)
    n = int(SR * 0.18)
    out, ph = [], 0.0
    for i in range(n):
        t = i / n
        freq = 125.0 * ((1.0 - t) ** 2.6) + 32.0
        ph += 2.0 * math.pi * freq / SR
        thud = math.sin(ph) * ((1.0 - t) ** 1.5)
        grit = rng.uniform(-1.0, 1.0) * ((1.0 - t) ** 4.5) * 0.35
        out.append((thud * 0.85 + grit) * 0.90)
    write_wav(os.path.join(ASSETS, "sfx", "knockdown.wav"), out)

    # 8. dizzy.wav (classic warbling stars chime)
    n = int(SR * 0.42)
    out, ph = [], 0.0
    for i in range(n):
        t = i / n
        env = min(1.0, t * 12.0) * (1.0 - t * 0.7)
        freq = 820.0 + 180.0 * math.sin(2.0 * math.pi * 11.0 * t)
        ph += 2.0 * math.pi * freq / SR
        out.append(math.sin(ph) * env * 0.55)
    write_wav(os.path.join(ASSETS, "sfx", "dizzy.wav"), out)

    # 9. fight.wav (arcade bell / FIGHT! fanfare)
    n = int(SR * 0.28)
    out = []
    for i in range(n):
        t = i / n
        env = min(1.0, t * 30.0) * ((1.0 - t) ** 1.6)
        c = (
            math.sin(2.0 * math.pi * 523.25 * i / SR) * 0.40
            + math.sin(2.0 * math.pi * 659.25 * i / SR) * 0.35
            + math.sin(2.0 * math.pi * 1046.5 * i / SR) * 0.25
        )
        out.append(c * env * 0.85)
    write_wav(os.path.join(ASSETS, "sfx", "fight.wav"), out)

    # 10. ko.wav (dramatic deep impact + echo)
    n = int(SR * 0.58)
    out, ph = [], 0.0
    for i in range(n):
        t = i / n
        freq = 160.0 * ((1.0 - t) ** 1.8) + 34.0
        ph += 2.0 * math.pi * freq / SR
        echo = 1.0 + 0.38 * math.sin(2.0 * math.pi * 6.5 * t)
        env = ((1.0 - t) ** 1.35) * echo
        rumble = math.sin(ph) * 0.75 + rng.uniform(-1.0, 1.0) * 0.35 * ((1.0 - t) ** 3.0)
        out.append(rumble * env * 0.88)
    write_wav(os.path.join(ASSETS, "sfx", "ko.wav"), out)

    # 11. menu_blip.wav (crisp Capcom arcade cursor tick)
    n = int(SR * 0.045)
    out = []
    for i in range(n):
        t = i / n
        env = (1.0 - t) ** 2.0
        sq = 1.0 if math.sin(2.0 * math.pi * 1040.0 * i / SR) >= 0 else -1.0
        out.append(sq * env * 0.38)
    write_wav(os.path.join(ASSETS, "sfx", "menu_blip.wav"), out)

    # 12. menu_confirm.wav (arcade 2-tone confirm chime)
    n = int(SR * 0.14)
    out = []
    for i in range(n):
        t = i / n
        f = 784.0 if t < 0.42 else 1174.66
        env = (1.0 - t) ** 1.4
        s = math.sin(2.0 * math.pi * f * i / SR) * 0.55 + math.sin(2.0 * math.pi * f * 2.0 * i / SR) * 0.2
        out.append(s * env * 0.65)
    write_wav(os.path.join(ASSETS, "sfx", "menu_confirm.wav"), out)


def midi_to_hz(note: int) -> float:
    return 440.0 * (2.0 ** ((note - 69) / 12.0))


def synth_loop_track(path: str, bpm: float, bass_notes: list[int], lead_notes: list[int]) -> None:
    """Synthesizes a seamless 16-step / 32-step 16-bit FM/chiptune fighting BGM loop."""
    step_sec = 60.0 / bpm / 2.0  # 8th notes
    total_steps = len(lead_notes)
    total_samples = int(total_steps * step_sec * SR)
    samples = [0.0] * total_samples
    rng = random.Random(77)

    for step in range(total_steps):
        s0 = int(step * step_sec * SR)
        s1 = min(total_samples, int((step + 1) * step_sec * SR))
        ln = s1 - s0
        b_hz = midi_to_hz(bass_notes[step % len(bass_notes)])
        l_note = lead_notes[step]
        l_hz = midi_to_hz(l_note) if l_note > 0 else 0.0
        has_kick = (step % 4 == 0)
        has_snare = (step % 4 == 2)

        for k in range(ln):
            t = k / max(1, ln)
            tm = (s0 + k) / SR

            # Driving FM bass
            b_env = (1.0 - t * 0.65)
            bass = (1.0 if math.sin(2.0 * math.pi * b_hz * tm) >= 0 else -1.0) * 0.16 * b_env

            # Brass/square arcade lead
            lead = 0.0
            if l_hz > 0.0:
                l_env = min(1.0, t * 14.0) * (1.0 - t * 0.45)
                lead = (
                    math.sin(2.0 * math.pi * l_hz * tm) * 0.16
                    + (1.0 if math.sin(2.0 * math.pi * l_hz * tm) >= 0 else -1.0) * 0.08
                ) * l_env

            # Punchy arcade drums
            drum = 0.0
            if has_kick and t < 0.45:
                kf = 110.0 * ((1.0 - t / 0.45) ** 2.0) + 38.0
                drum += math.sin(2.0 * math.pi * kf * (k / SR)) * ((1.0 - t / 0.45) ** 1.8) * 0.24
            if has_snare and t < 0.35:
                drum += rng.uniform(-1.0, 1.0) * ((1.0 - t / 0.35) ** 2.8) * 0.16

            samples[s0 + k] = (bass + lead + drum) * 0.72

    write_wav(path, samples)


def generate_bgm_tracks() -> None:
    # 1. Menu / Player Select driving theme (128 BPM, 16 steps)
    menu_bass = [45, 45, 48, 45, 50, 50, 48, 43, 45, 45, 48, 50, 52, 50, 48, 43]
    menu_lead = [69, 0, 72, 74, 76, 0, 74, 72, 69, 72, 74, 0, 76, 79, 76, 74]
    synth_loop_track(os.path.join(ASSETS, "bgm", "menu.wav"), 128.0, menu_bass, menu_lead)

    # 2. Classic energetic martial-arts fight theme (142 BPM, 32 steps)
    fight_bass = [
        45, 45, 57, 45, 48, 48, 60, 48, 50, 50, 62, 50, 52, 52, 50, 48,
        45, 45, 57, 45, 43, 43, 55, 43, 41, 41, 53, 41, 43, 45, 48, 52,
    ]
    fight_lead = [
        69, 0, 72, 74, 76, 76, 74, 72, 74, 0, 72, 69, 67, 0, 69, 72,
        76, 0, 79, 76, 74, 72, 74, 0, 72, 69, 67, 69, 72, 74, 76, 0,
    ]
    synth_loop_track(os.path.join(ASSETS, "bgm", "fight.wav"), 142.0, fight_bass, fight_lead)

    # 3. Pinch low-HP (<25%) high-tempo version (178 BPM!)
    synth_loop_track(os.path.join(ASSETS, "bgm", "fight_pinch.wav"), 178.0, fight_bass, fight_lead)


def main() -> None:
    generate_sfx_bank()
    generate_bgm_tracks()
    print("[OK] Generated 12 arcade SFX + 3 seamless looping BGM tracks (menu, fight, fight_pinch)")


if __name__ == "__main__":
    main()
