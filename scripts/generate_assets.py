#!/usr/bin/env python3
"""Generates reproducible pixel-art spritesheets (PNG) and arcade SFX (16-bit WAV)
for Street Fighter II Turbo PSP using only Python standard library.
"""

import math
import os
import random
import struct
import wave
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, "assets")


def write_png(path: str, width: int, height: int, rgba: bytearray) -> None:
    os.makedirs(os.path.dirname(path), exist_ok=True)

    def chunk(tag: bytes, data: bytes) -> bytes:
        crc = zlib.crc32(tag + data) & 0xFFFFFFFF
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)

    raw = bytearray()
    stride = width * 4
    for y in range(height):
        raw.append(0)  # filter type 0
        raw.extend(rgba[y * stride : (y + 1) * stride])

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    png = bytearray(b"\x89PNG\r\n\x1a\n")
    png.extend(chunk(b"IHDR", ihdr))
    png.extend(chunk(b"IDAT", zlib.compress(bytes(raw), 9)))
    png.extend(chunk(b"IEND", b""))

    with open(path, "wb") as f:
        f.write(png)


class Canvas:
    def __init__(self, w: int, h: int):
        self.w = w
        self.h = h
        self.buf = bytearray(w * h * 4)

    def set_px(self, x: int, y: int, col: tuple[int, int, int, int]) -> None:
        if 0 <= x < self.w and 0 <= y < self.h:
            i = (y * self.w + x) * 4
            a = col[3]
            if a == 255:
                self.buf[i : i + 4] = bytes(col)
            elif a > 0:
                inv = 255 - a
                self.buf[i] = (col[0] * a + self.buf[i] * inv) // 255
                self.buf[i + 1] = (col[1] * a + self.buf[i + 1] * inv) // 255
                self.buf[i + 2] = (col[2] * a + self.buf[i + 2] * inv) // 255
                self.buf[i + 3] = min(255, a + (self.buf[i + 3] * inv) // 255)

    def rect(self, x: int, y: int, w: int, h: int, col: tuple[int, int, int, int]) -> None:
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                self.set_px(xx, yy, col)

    def outlined_rect(
        self,
        x: int,
        y: int,
        w: int,
        h: int,
        fill: tuple[int, int, int, int],
        outline: tuple[int, int, int, int] = (20, 18, 28, 255),
    ) -> None:
        self.rect(x - 1, y - 1, w + 2, h + 2, outline)
        self.rect(x, y, w, h, fill)

    def circle(self, cx: int, cy: int, r: int, col: tuple[int, int, int, int]) -> None:
        r2 = r * r
        for yy in range(cy - r, cy + r + 1):
            for xx in range(cx - r, cx + r + 1):
                if (xx - cx) * (xx - cx) + (yy - cy) * (yy - cy) <= r2:
                    self.set_px(xx, yy, col)


def draw_fighter_frame(
    c: Canvas,
    ox: int,
    oy: int,
    frame_idx: int,
    pal: dict[str, tuple[int, int, int, int]],
) -> None:
    """Draws a crisp 16-bit style martial artist inside a 128x128 cell.
    Origin (ox + 48, oy + 120) corresponds to fighter feet center.
    """
    cx = ox + 48
    fy = oy + 120

    skin = pal["skin"]
    skin_d = pal["skin_dark"]
    gi = pal["gi"]
    gi_d = pal["gi_dark"]
    hair = pal["hair"]
    band = pal["band"]
    belt = (28, 28, 36, 255)
    glove = pal["glove"]
    out = (18, 16, 24, 255)

    if frame_idx == 12:
        # Knockdown (lying on floor)
        c.outlined_rect(cx - 42, fy - 18, 66, 16, gi, out)
        c.outlined_rect(cx - 10, fy - 18, 6, 16, belt, out)
        c.outlined_rect(cx - 56, fy - 20, 16, 16, skin, out)
        c.rect(cx - 56, fy - 20, 16, 5, hair)
        c.rect(cx - 56, fy - 15, 16, 3, band)
        c.outlined_rect(cx + 22, fy - 14, 14, 12, skin_d, out)
        return

    bob = 0
    torso_y = fy - 62
    crouch = False
    lean_x = 0

    if frame_idx == 1:
        bob = 2
    elif frame_idx == 2:
        bob = 1
    elif frame_idx == 3:
        bob = -1
    elif frame_idx == 4 or frame_idx == 8:
        crouch = True
        torso_y = fy - 42
    elif frame_idx == 5:
        torso_y = fy - 72
    elif frame_idx == 11:
        lean_x = -8
        torso_y = fy - 60

    torso_y += bob

    # Shadow under feet
    if frame_idx != 5:
        c.rect(cx - 20, fy - 2, 40, 4, (0, 0, 0, 90))

    # Legs
    if frame_idx == 8:
        # CrouchKick: back leg bent, front leg extended far right!
        c.outlined_rect(cx - 18, fy - 20, 16, 20, gi_d, out)
        c.outlined_rect(cx - 20, fy - 6, 14, 6, skin_d, out)
        # Extended kicking leg
        c.outlined_rect(cx + 2, fy - 18, 42, 12, gi, out)
        c.outlined_rect(cx + 44, fy - 18, 14, 12, skin, out)
        # Motion streak
        c.rect(cx + 50, fy - 16, 14, 4, (255, 240, 140, 180))
    elif crouch:
        c.outlined_rect(cx - 18, fy - 22, 16, 22, gi_d, out)
        c.outlined_rect(cx + 2, fy - 22, 16, 22, gi, out)
        c.outlined_rect(cx - 20, fy - 6, 14, 6, skin_d, out)
        c.outlined_rect(cx + 6, fy - 6, 14, 6, skin, out)
    elif frame_idx == 5:
        # Jump tucked legs
        c.outlined_rect(cx - 14, torso_y + 24, 14, 22, gi_d, out)
        c.outlined_rect(cx + 2, torso_y + 20, 14, 20, gi, out)
        c.outlined_rect(cx - 14, torso_y + 44, 12, 8, skin_d, out)
        c.outlined_rect(cx + 4, torso_y + 38, 12, 8, skin, out)
    else:
        stride = 8 if frame_idx == 2 else (-6 if frame_idx == 3 else 0)
        # Back leg
        c.outlined_rect(cx - 18 - stride // 2 + lean_x, torso_y + 28, 14, fy - (torso_y + 32), gi_d, out)
        c.outlined_rect(cx - 20 - stride // 2 + lean_x, fy - 7, 15, 7, skin_d, out)
        # Front leg
        c.outlined_rect(cx + 4 + stride // 2 + lean_x, torso_y + 28, 14, fy - (torso_y + 32), gi, out)
        c.outlined_rect(cx + 6 + stride // 2 + lean_x, fy - 7, 16, 7, skin, out)

    # Torso (Gi)
    tx = cx - 16 + lean_x
    c.outlined_rect(tx, torso_y, 32, 30, gi, out)
    # V-neck chest skin
    c.rect(tx + 12, torso_y, 10, 10, skin)
    c.rect(tx + 14, torso_y + 10, 6, 4, skin_d)
    # Gi shading
    c.rect(tx, torso_y + 2, 7, 26, gi_d)
    # Black belt
    c.outlined_rect(tx - 1, torso_y + 22, 34, 6, belt, out)

    # Head
    hx = cx - 9 + lean_x + (3 if frame_idx in (7, 9) else 0)
    hy = torso_y - 20
    c.outlined_rect(hx, hy, 20, 19, skin, out)
    # Hair
    c.rect(hx - 1, hy - 3, 22, 8, hair)
    c.rect(hx - 2, hy + 2, 6, 8, hair)
    # Headband + trailing tails
    c.rect(hx - 1, hy + 3, 22, 4, band)
    tail_wave = 2 if (frame_idx % 2 == 1) else 0
    c.outlined_rect(hx - 12, hy + 3 + tail_wave, 11, 4, band, out)
    c.outlined_rect(hx - 16, hy + 6 - tail_wave, 8, 3, band, out)
    # Eye
    c.rect(hx + 13, hy + 9, 4, 3, out)

    # Arms / Attacks
    if frame_idx == 7:
        # StandPunch Active: long straight punch + impact streak
        c.outlined_rect(tx - 6, torso_y + 8, 12, 12, skin_d, out)
        c.outlined_rect(tx + 24, torso_y + 5, 36, 11, skin, out)
        c.outlined_rect(tx + 56, torso_y + 4, 12, 13, glove, out)
        c.rect(tx + 68, torso_y + 7, 10, 5, (255, 245, 160, 210))
    elif frame_idx == 6:
        # StandPunch startup/recovery (chambered fist)
        c.outlined_rect(tx + 16, torso_y + 8, 22, 11, skin, out)
        c.outlined_rect(tx + 34, torso_y + 7, 11, 12, glove, out)
    elif frame_idx == 9:
        # Hadouken double-palm thrust + cyan ki glow
        c.outlined_rect(tx + 20, torso_y + 6, 30, 14, skin, out)
        c.outlined_rect(tx + 46, torso_y + 5, 10, 16, glove, out)
        c.circle(tx + 62, torso_y + 13, 9, (70, 210, 255, 170))
        c.circle(tx + 62, torso_y + 13, 5, (235, 250, 255, 230))
    elif frame_idx == 10:
        # Blockstun (crossed forearms in front of face)
        c.outlined_rect(tx + 16, torso_y - 4, 12, 24, skin, out)
        c.outlined_rect(tx + 20, torso_y - 6, 10, 10, glove, out)
        c.rect(tx + 28, torso_y - 4, 4, 24, (90, 230, 255, 180))
    elif frame_idx == 11:
        # Hitstun (arms thrown back)
        c.outlined_rect(tx - 14, torso_y + 4, 14, 12, skin_d, out)
        c.outlined_rect(tx + 22, torso_y + 12, 14, 11, skin, out)
    else:
        # Fighting guard stance
        c.outlined_rect(tx - 4, torso_y + 8, 12, 14, skin_d, out)
        c.outlined_rect(tx + 18, torso_y + 6, 18, 11, skin, out)
        c.outlined_rect(tx + 32, torso_y + 4, 10, 12, glove, out)


def generate_fighter(name: str, pal: dict[str, tuple[int, int, int, int]]) -> None:
    # 512x512 power-of-two RGBA sheet (4x4 grid of 128x128 frames)
    c = Canvas(512, 512)
    for idx in range(13):
        col = idx % 4
        row = idx // 4
        draw_fighter_frame(c, col * 128, row * 128, idx, pal)
    write_png(os.path.join(ASSETS, "fighters", f"{name}.png"), 512, 512, c.buf)


def generate_hadouken() -> None:
    # 64x32 (2 frames of 32x32)
    c = Canvas(64, 32)
    for f in range(2):
        cx = f * 32 + 18
        cy = 16
        r_outer = 12 if f == 0 else 13
        # Trailing ki tail
        c.rect(f * 32 + 2, cy - 6, 16, 12, (40, 160, 255, 160))
        c.rect(f * 32 + 6, cy - 3, 12, 6, (150, 230, 255, 220))
        # Outer energy sphere
        c.circle(cx, cy, r_outer, (45, 185, 255, 220))
        c.circle(cx + 1, cy, r_outer - 3, (165, 235, 255, 240))
        # Bright core
        c.circle(cx + 2, cy, 5, (250, 252, 255, 255))
    write_png(os.path.join(ASSETS, "fx", "hadouken.png"), 64, 32, c.buf)


def generate_dojo_stage() -> None:
    # Native PSP 480x272 stage
    w, h = 480, 272
    c = Canvas(w, h)

    # Sunset sky gradient (top 0..150)
    for y in range(150):
        t = y / 149.0
        r = int(42 + t * 185)
        g = int(28 + t * 88)
        b = int(78 + t * 25 - t * t * 40)
        c.rect(0, y, w, 1, (r, g, b, 255))

    # Setting sun
    c.circle(240, 112, 34, (255, 210, 115, 255))
    c.circle(240, 112, 26, (255, 240, 185, 255))

    # Distant Mount Fuji silhouette
    for y in range(72, 150):
        half_w = int((y - 72) * 1.45) + 12
        c.rect(240 - half_w, y, half_w * 2, 1, (58, 46, 84, 255))
        if y < 96:
            snow_w = int((y - 72) * 1.35) + 10
            c.rect(240 - snow_w, y, snow_w * 2, 1, (225, 225, 242, 255))

    # Dojo roof eaves
    c.rect(0, 0, w, 22, (28, 22, 34, 255))
    c.rect(0, 22, w, 6, (110, 38, 32, 255))

    # Background wooden wall & shoji screens (y 136..228)
    c.rect(0, 136, w, 92, (72, 48, 34, 255))
    for sx in (36, 132, 264, 360):
        c.outlined_rect(sx, 146, 84, 72, (228, 214, 184, 255), (56, 36, 24, 255))
        for gx in range(sx + 21, sx + 84, 21):
            c.rect(gx, 146, 2, 72, (92, 62, 42, 255))
        for gy in range(164, 218, 18):
            c.rect(sx, gy, 84, 2, (92, 62, 42, 255))

    # Red lacquer pillars
    for px in (12, 228, 444):
        c.outlined_rect(px, 26, 22, 202, (152, 36, 34, 255), (42, 14, 18, 255))
        c.rect(px + 4, 26, 4, 202, (195, 58, 52, 255))

    # Wooden dojo floor (y 228..272)
    for y in range(228, h):
        t = (y - 228) / float(h - 228)
        r = int(132 - t * 38)
        g = int(88 - t * 28)
        b = int(52 - t * 18)
        c.rect(0, y, w, 1, (r, g, b, 255))

    # Floorboard horizontal planks & perspective seams
    c.rect(0, 228, w, 2, (46, 28, 18, 255))
    for py in (238, 250, 263):
        c.rect(0, py, w, 1, (68, 42, 24, 255))
    for i in range(-6, 7):
        top_x = 240 + i * 38
        bot_x = 240 + i * 58
        for step in range(44):
            yy = 228 + step
            xx = top_x + ((bot_x - top_x) * step) // 44
            c.set_px(xx, yy, (68, 42, 24, 255))

    write_png(os.path.join(ASSETS, "stages", "dojo.png"), w, h, c.buf)


def write_wav(path: str, samples: list[float], sample_rate: int = 22050) -> None:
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


def generate_sfx() -> None:
    sr = 22050
    rng = random.Random(42)

    # 1. Whiff (crisp air whoosh)
    n = int(sr * 0.11)
    whiff = []
    lp = 0.0
    for i in range(n):
        t = i / n
        env = math.sin(math.pi * t) ** 1.3
        noise = rng.uniform(-1.0, 1.0)
        alpha = 0.08 + 0.32 * (1.0 - t)
        lp += alpha * (noise - lp)
        whiff.append(lp * env * 0.75)
    write_wav(os.path.join(ASSETS, "sfx", "whiff.wav"), whiff, sr)

    # 2. Hit (punchy low thud + crack)
    n = int(sr * 0.16)
    hit = []
    phase = 0.0
    for i in range(n):
        t = i / n
        freq = 210.0 * ((1.0 - t) ** 2.2) + 48.0
        phase += 2.0 * math.pi * freq / sr
        body = math.sin(phase) * ((1.0 - t) ** 1.6)
        crack = rng.uniform(-1.0, 1.0) * ((1.0 - t) ** 5.0)
        hit.append((body * 0.75 + crack * 0.65) * 0.9)
    write_wav(os.path.join(ASSETS, "sfx", "hit.wav"), hit, sr)

    # 3. Block (tight metallic/wood guard clack)
    n = int(sr * 0.10)
    block = []
    for i in range(n):
        t = i / n
        env = (1.0 - t) ** 3.2
        tone = math.sin(2.0 * math.pi * 680.0 * i / sr) * 0.5
        tone += math.sin(2.0 * math.pi * 1120.0 * i / sr) * 0.35
        click = rng.uniform(-1.0, 1.0) * ((1.0 - t) ** 7.0) * 0.45
        block.append((tone * env + click) * 0.85)
    write_wav(os.path.join(ASSETS, "sfx", "block.wav"), block, sr)

    # 4. Hadouken (energy surge + blast)
    n = int(sr * 0.34)
    hado = []
    phase1 = 0.0
    phase2 = 0.0
    for i in range(n):
        t = i / n
        env = min(1.0, t * 14.0) * ((1.0 - t) ** 1.15)
        f1 = 180.0 + 440.0 * math.sin(math.pi * min(1.0, t * 1.4))
        f2 = f1 * 1.5
        phase1 += 2.0 * math.pi * f1 / sr
        phase2 += 2.0 * math.pi * f2 / sr
        wave_s = math.sin(phase1) * 0.55 + math.sin(phase2) * 0.3
        whoosh = rng.uniform(-1.0, 1.0) * 0.25 * (1.0 - t)
        hado.append((wave_s + whoosh) * env * 0.85)
    write_wav(os.path.join(ASSETS, "sfx", "hadouken.wav"), hado, sr)

    # 5. KO (dramatic deep impact + descending echo)
    n = int(sr * 0.55)
    ko = []
    phase = 0.0
    for i in range(n):
        t = i / n
        freq = 160.0 * ((1.0 - t) ** 1.8) + 34.0
        phase += 2.0 * math.pi * freq / sr
        echo = 1.0 + 0.35 * math.sin(2.0 * math.pi * 6.0 * t)
        env = ((1.0 - t) ** 1.4) * echo
        rumble = math.sin(phase) * 0.75 + rng.uniform(-1.0, 1.0) * 0.35 * ((1.0 - t) ** 3.0)
        ko.append(rumble * env * 0.85)
    write_wav(os.path.join(ASSETS, "sfx", "ko.wav"), ko, sr)


def main() -> None:
    ryu_pal = {
        "skin": (236, 186, 146, 255),
        "skin_dark": (198, 142, 106, 255),
        "gi": (238, 240, 246, 255),
        "gi_dark": (182, 190, 206, 255),
        "hair": (46, 34, 28, 255),
        "band": (220, 38, 42, 255),
        "glove": (206, 46, 46, 255),
    }
    ken_pal = {
        "skin": (238, 190, 150, 255),
        "skin_dark": (200, 146, 108, 255),
        "gi": (212, 42, 46, 255),
        "gi_dark": (152, 26, 34, 255),
        "hair": (242, 206, 68, 255),
        "band": (242, 206, 68, 255),
        "glove": (188, 118, 52, 255),
    }

    generate_fighter("ryu", ryu_pal)
    generate_fighter("ken", ken_pal)
    generate_hadouken()
    generate_dojo_stage()
    generate_sfx()
    print("[OK] Generated pixel-art spritesheets, dojo stage, and WAV SFX in assets/")


if __name__ == "__main__":
    main()
