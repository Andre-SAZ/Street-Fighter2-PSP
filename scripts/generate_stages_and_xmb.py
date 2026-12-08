#!/usr/bin/env python3
"""Generates 12 distinct country-themed SF2 Turbo stages (480x272) and official PSP XMB
packaging artwork (ICON0.PNG 144x80 and PIC1.PNG 480x272) using only Python stdlib.
"""

import os
import struct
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
        raw.append(0)
        raw.extend(rgba[y * stride : (y + 1) * stride])

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", ihdr))
        f.write(chunk(b"IDAT", zlib.compress(bytes(raw), 9)))
        f.write(chunk(b"IEND", b""))


class Canvas:
    def __init__(self, w: int, h: int):
        self.w = w
        self.h = h
        self.buf = bytearray(w * h * 4)

    def rect(self, x: int, y: int, w: int, h: int, col: tuple[int, int, int, int]) -> None:
        x0, y0 = max(0, x), max(0, y)
        x1, y1 = min(self.w, x + w), min(self.h, y + h)
        if x0 >= x1 or y0 >= y1:
            return
        row_bytes = bytes(col) * (x1 - x0)
        for yy in range(y0, y1):
            i = (yy * self.w + x0) * 4
            self.buf[i : i + len(row_bytes)] = row_bytes

    def grad_v(self, y0: int, y1: int, c0: tuple[int, int, int], c1: tuple[int, int, int]) -> None:
        span = max(1, y1 - y0 - 1)
        for y in range(y0, y1):
            t = (y - y0) / span
            r = int(c0[0] + (c1[0] - c0[0]) * t)
            g = int(c0[1] + (c1[1] - c0[1]) * t)
            b = int(c0[2] + (c1[2] - c0[2]) * t)
            self.rect(0, y, self.w, 1, (r, g, b, 255))

    def circle(self, cx: int, cy: int, rad: int, col: tuple[int, int, int, int]) -> None:
        r2 = rad * rad
        for y in range(max(0, cy - rad), min(self.h, cy + rad + 1)):
            for x in range(max(0, cx - rad), min(self.w, cx + rad + 1)):
                if (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r2:
                    i = (y * self.w + x) * 4
                    self.buf[i : i + 4] = bytes(col)


STAGE_THEMES = {
    "ryu":     ((36, 26, 72),  (228, 114, 62), (76, 48, 34),  (138, 92, 54),  (255, 224, 130), "castle"),
    "honda":   ((28, 42, 74),  (68, 102, 148), (112, 82, 58), (156, 118, 76), (225, 235, 255), "bath"),
    "blanka":  ((18, 64, 44),  (54, 148, 86),  (32, 88, 42),  (118, 84, 48),  (245, 232, 112), "jungle"),
    "guile":   ((32, 78, 152), (128, 184, 235),(84, 92, 104), (108, 112, 118),(255, 245, 195), "airbase"),
    "ken":     ((24, 58, 128), (112, 178, 228),(168, 42, 46), (132, 96, 62),  (255, 236, 160), "harbor"),
    "chunli":  ((42, 92, 168), (168, 206, 236),(148, 52, 46), (122, 114, 108),(255, 244, 196), "market"),
    "zangief": ((48, 22, 22),  (148, 54, 32),  (62, 58, 66),  (88, 84, 92),   (255, 165, 58),  "factory"),
    "dhalsim": ((72, 28, 36),  (198, 92, 48),  (156, 112, 68),(176, 132, 86), (255, 212, 118), "palace"),
    "balrog":  ((14, 10, 38),  (68, 24, 98),   (48, 24, 72),  (92, 86, 106),  (255, 215, 62),  "vegas"),
    "sagat":   ((46, 36, 86),  (212, 118, 56), (134, 104, 68),(162, 128, 82), (255, 215, 110), "ruins"),
    "vega":    ((34, 18, 48),  (138, 42, 62),  (148, 72, 46), (124, 82, 52),  (255, 224, 140), "tavern"),
    "bison":   ((22, 14, 42),  (138, 26, 48),  (62, 46, 58),  (112, 96, 82),  (255, 118, 76),  "temple"),
}


def generate_stage(name: str, cfg: tuple) -> None:
    sky0, sky1, wall, floor, sun, motif = cfg
    w, h = 480, 272
    c = Canvas(w, h)

    c.grad_v(0, 152, sky0, sky1)
    c.circle(240, 96, 28, (*sun, 255))

    # Motif landmarks
    if motif == "airbase":
        # F-16 fighter jet silhouette on tarmac
        c.rect(120, 156, 240, 22, (74, 82, 96, 255))
        c.rect(200, 132, 64, 24, (92, 102, 118, 255))
        c.rect(110, 140, 18, 36, (62, 70, 84, 255))
    elif motif == "vegas":
        # Neon casino signs
        for sx, col in ((40, (255, 65, 145)), (165, (65, 235, 255)), (300, (255, 215, 55)), (400, (95, 245, 120))):
            c.rect(sx, 62, 62, 90, (28, 18, 46, 255))
            c.rect(sx + 6, 70, 50, 16, (*col, 255))
            c.rect(sx + 10, 96, 42, 12, (*col, 255))
    elif motif == "ruins":
        # Reclining statue / ancient stone towers
        c.rect(64, 92, 352, 66, (152, 124, 84, 255))
        c.rect(110, 62, 44, 96, (132, 106, 72, 255))
        c.rect(326, 62, 44, 96, (132, 106, 72, 255))
    else:
        # Classic wall/pillars architecture
        c.rect(0, 144, w, 84, (*wall, 255))
        for px in (24, 156, 304, 434):
            c.rect(px, 36, 20, 192, (max(0, wall[0] + 28), max(0, wall[1] + 10), max(0, wall[2] + 10), 255))

    # Floor band (y 228..272)
    c.grad_v(228, h, floor, (max(0, floor[0] - 42), max(0, floor[1] - 32), max(0, floor[2] - 24)))
    c.rect(0, 228, w, 2, (32, 24, 20, 255))
    for py in (238, 250, 263):
        c.rect(0, py, w, 1, (max(0, floor[0] - 52), max(0, floor[1] - 42), max(0, floor[2] - 32), 255))

    write_png(os.path.join(ASSETS, "stages", f"{name}.png"), w, h, c.buf)


def generate_xmb_art() -> None:
    # 1. ICON0.PNG (144x80) for PSP XMB Game Menu
    icon = Canvas(144, 80)
    icon.grad_v(0, 80, (14, 22, 68), (118, 22, 28))
    icon.rect(4, 4, 136, 72, (12, 14, 26, 255))
    icon.grad_v(6, 74, (22, 34, 92), (132, 26, 34))
    # Bold gold/red SF2 II bars + cyan TURBO stripe
    icon.rect(14, 16, 116, 22, (248, 196, 38, 255))
    icon.rect(18, 20, 108, 14, (215, 62, 24, 255))
    icon.rect(24, 44, 96, 14, (58, 232, 255, 255))
    icon.rect(28, 47, 88, 8, (182, 28, 148, 255))
    write_png(os.path.join(ASSETS, "xmb", "icon0.png"), 144, 80, icon.buf)

    # 2. PIC1.PNG (480x272) for PSP XMB Background
    pic = Canvas(480, 272)
    pic.grad_v(0, 272, (10, 18, 58), (88, 16, 28))
    pic.circle(240, 128, 72, (255, 195, 42, 255))
    pic.circle(240, 128, 56, (215, 58, 24, 255))
    pic.rect(0, 210, 480, 62, (14, 12, 24, 255))
    pic.rect(0, 208, 480, 3, (70, 235, 255, 255))
    write_png(os.path.join(ASSETS, "xmb", "pic1.png"), 480, 272, pic.buf)


def main() -> None:
    for name, cfg in STAGE_THEMES.items():
        generate_stage(name, cfg)
    generate_xmb_art()
    print("[OK] Generated 12 country stages + PSP XMB ICON0.PNG / PIC1.PNG")


if __name__ == "__main__":
    main()
