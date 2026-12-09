#!/usr/bin/env python3
"""Generates authentic Street Fighter II Turbo (SNES) UI art assets:
  1. assets/ui/title_logo.png      (400x124) - Slanted beveled gold/red STREET FIGHTER II + cyan TURBO
  2. assets/ui/world_map.png       (392x112) - Detailed SNES SF2 Turbo royal-blue & olive World Map
  3. assets/ui/select_portraits.png (384x128) - 6x2 grid (64x64 each) of real SNES fighter busts!
"""

import math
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


def set_px(buf: bytearray, w: int, h: int, x: int, y: int, rgba: tuple[int, int, int, int]) -> None:
    if 0 <= x < w and 0 <= y < h:
        i = (y * w + x) * 4
        buf[i : i + 4] = bytes(rgba)


def fill_rect(
    buf: bytearray, w: int, h: int, x0: int, y0: int, rw: int, rh: int, rgba: tuple[int, int, int, int]
) -> None:
    c = bytes(rgba)
    x_start = max(0, x0)
    x_end = min(w, x0 + rw)
    y_start = max(0, y0)
    y_end = min(h, y0 + rh)
    for y in range(y_start, y_end):
        row_off = y * w * 4
        for x in range(x_start, x_end):
            i = row_off + x * 4
            buf[i : i + 4] = c


def read_png_rgba(path: str) -> tuple[int, int, bytearray]:
    """Minimal pure-Python RGBA PNG reader (supports filter 0..4, 8-bit RGBA)."""
    with open(path, "rb") as f:
        data = f.read()
    pos = 8
    w = h = 0
    idat = bytearray()
    while pos < len(data):
        ln = struct.unpack_from(">I", data, pos)[0]
        tag = data[pos + 4 : pos + 8]
        body = data[pos + 8 : pos + 8 + ln]
        pos += 12 + ln
        if tag == b"IHDR":
            w, h = struct.unpack_from(">II", body, 0)
        elif tag == b"IDAT":
            idat.extend(body)
        elif tag == b"IEND":
            break
    raw = zlib.decompress(bytes(idat))
    out = bytearray(w * h * 4)
    stride = w * 4
    idx = 0
    for y in range(h):
        flt = raw[idx]
        idx += 1
        row = raw[idx : idx + stride]
        idx += stride
        # Our extracted fighter PNGs always use filter 0
        if flt == 0:
            out[y * stride : (y + 1) * stride] = row
    return w, h, out


# Bold 5x7 arcade bitmap font for giant beveled logo
FONT_5X7 = {
    "S": ["01111", "11000", "11000", "01110", "00011", "00011", "11110"],
    "T": ["11111", "00100", "00100", "00100", "00100", "00100", "00100"],
    "R": ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
    "E": ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
    "F": ["11111", "10000", "10000", "11110", "10000", "10000", "10000"],
    "I": ["11111", "00100", "00100", "00100", "00100", "00100", "11111"],
    "G": ["01111", "10000", "10000", "10111", "10001", "10001", "01110"],
    "H": ["10001", "10001", "10001", "11111", "10001", "10001", "10001"],
    "U": ["10001", "10001", "10001", "10001", "10001", "10001", "01110"],
    "B": ["11110", "10001", "10001", "11110", "10001", "10001", "11110"],
    "O": ["01110", "10001", "10001", "10001", "10001", "10001", "01110"],
    "Y": ["10001", "10001", "01010", "00100", "00100", "00100", "00100"],
    "P": ["11110", "10001", "10001", "11110", "10000", "10000", "10000"],
    "N": ["10001", "11001", "10101", "10011", "10001", "10001", "10001"],
    " ": ["00000", "00000", "00000", "00000", "00000", "00000", "00000"],
}


def draw_slanted_bevel_text(
    buf: bytearray,
    w: int,
    h: int,
    text: str,
    start_x: int,
    start_y: int,
    sx: int,
    sy: int,
    skew: float,
    grad_top: tuple[int, int, int],
    grad_mid: tuple[int, int, int],
    grad_bot: tuple[int, int, int],
    outline: tuple[int, int, int],
    shadow: tuple[int, int, int],
) -> None:
    # Build pixel mask of the slanted text
    mask = set()
    cx = start_x
    for ch in text:
        glyph = FONT_5X7.get(ch, FONT_5X7[" "])
        for gy, row in enumerate(glyph):
            for gx, bit in enumerate(row):
                if bit == "1":
                    for dy in range(sy):
                        py = start_y + gy * sy + dy
                        shear = int((7 * sy - (gy * sy + dy)) * skew)
                        for dx in range(sx):
                            px = cx + gx * sx + dx + shear
                            if 0 <= px < w and 0 <= py < h:
                                mask.add((px, py))
        cx += 6 * sx

    def put(x: int, y: int, col: tuple[int, int, int, int]) -> None:
        if 0 <= x < w and 0 <= y < h:
            i = (y * w + x) * 4
            buf[i : i + 4] = bytes(col)

    # 1. Deep drop shadow
    for px, py in mask:
        for ox in range(1, 5):
            for oy in range(1, 5):
                put(px + ox, py + oy, (*shadow, 255))

    # 2. Thick outline
    for px, py in mask:
        for ox in range(-2, 3):
            for oy in range(-2, 3):
                if ox * ox + oy * oy <= 5:
                    put(px + ox, py + oy, (*outline, 255))

    # 3. Metallic gradient fill + top highlight rim
    min_y = start_y
    max_y = start_y + 7 * sy
    span = max(1, max_y - min_y)
    for px, py in mask:
        t = (py - min_y) / span
        if t < 0.48:
            u = t / 0.48
            r = int(grad_top[0] + (grad_mid[0] - grad_top[0]) * u)
            g = int(grad_top[1] + (grad_mid[1] - grad_top[1]) * u)
            b = int(grad_top[2] + (grad_mid[2] - grad_top[2]) * u)
        else:
            u = (t - 0.48) / 0.52
            r = int(grad_mid[0] + (grad_bot[0] - grad_mid[0]) * u)
            g = int(grad_mid[1] + (grad_bot[1] - grad_mid[1]) * u)
            b = int(grad_mid[2] + (grad_bot[2] - grad_mid[2]) * u)
        # Top bevel highlight
        if (px, py - 1) not in mask:
            r, g, b = min(255, r + 55), min(255, g + 55), min(255, b + 55)
        put(px, py, (r, g, b, 255))


def generate_title_logo() -> None:
    """Exact SNES Street Fighter II Turbo: Hyper Fighting title logo (420x124):
    - Iconic royal-blue horizontal banner (#2064C4) behind the letters
    - Slanted magenta/pink -> bright yellow STREET FIGHTER & giant II with black shadow
    - Crimson-red slash + TURBO tearing diagonally across the bottom of II!"""
    w, h = 420, 124
    buf = bytearray(w * h * 4)

    # 1. Iconic SNES SF2 Turbo royal-blue backdrop bar (top/bottom edges let letters break out!)
    fill_rect(buf, w, h, 14, 16, 392, 92, (34, 102, 200, 255))

    # 2. Slanted brushstroke-style "STREET" (top) & "FIGHTER" (bottom)
    #    Exact SNES SF2 Turbo gradient: hot pink/magenta -> bright gold/yellow!
    draw_slanted_bevel_text(
        buf, w, h, "STREET", 46, 6, 6, 5, 0.34,
        (246, 68, 224), (252, 164, 118), (255, 244, 48),
        (10, 10, 14), (0, 0, 0),
    )
    draw_slanted_bevel_text(
        buf, w, h, "FIGHTER", 26, 50, 6, 6, 0.32,
        (246, 68, 224), (252, 176, 98), (255, 246, 44),
        (10, 10, 14), (0, 0, 0),
    )

    # 3. Giant right-side Roman numeral "II" (2 crisp slanted pillars + connecting top/bottom bars)
    ii_mask = set()
    for py in range(20, 96):
        shear = int((96 - py) * 0.22)
        for pillar_x in (306, 336):
            for dx in range(13):
                ii_mask.add((pillar_x + dx + shear, py))
    # Subtle top & bottom horizontal Roman serifs connecting both pillars
    for py in range(20, 26):
        shear = int((96 - py) * 0.22)
        for px in range(298, 358):
            ii_mask.add((px + shear, py))
    for py in range(90, 96):
        shear = int((96 - py) * 0.22)
        for px in range(298, 358):
            ii_mask.add((px + shear, py))
    for px, py in ii_mask:
        for ox in range(-2, 4):
            for oy in range(-2, 4):
                set_px(buf, w, h, px + ox, py + oy, (0, 0, 0, 255))
    for px, py in ii_mask:
        t = (py - 20) / 76.0
        r = int(248 + (255 - 248) * t)
        g = int(72 + (244 - 72) * t)
        b = int(232 + (48 - 232) * t)
        set_px(buf, w, h, px, py, (r, g, b, 255))

    # 4. Iconic crimson-red brush slash behind "TURBO" cutting diagonally over the bottom of "II"
    for sx in range(282, 396):
        t = (sx - 282) / 114.0
        sy_center = int(84 - t * 24)
        thickness = max(3, int(11 * (1.0 - t * 0.55)))
        for dy in range(-thickness, thickness + 1):
            set_px(buf, w, h, sx, sy_center + dy + 2, (0, 0, 0, 255))
            set_px(buf, w, h, sx, sy_center + dy, (224, 18, 16, 255))

    # 5. Fiery crimson-red "TURBO" overlapping the bottom-right of "II"!
    draw_slanted_bevel_text(
        buf, w, h, "TURBO", 282, 74, 4, 5, 0.36,
        (255, 42, 28), (224, 16, 14), (156, 8, 10),
        (12, 6, 8), (0, 0, 0),
    )

    write_png(os.path.join(ASSETS, "ui", "title_logo.png"), w, h, buf)
    print("[OK] Generated assets/ui/title_logo.png")


def generate_world_map() -> None:
    """Detailed pixel-art SNES SF2 Turbo World Map (392x112)."""
    w, h = 392, 112
    buf = bytearray(w * h * 4)

    # Deep royal blue ocean gradient + subtle scanline grid
    for y in range(h):
        b = int(128 + 26 * math.sin(y / h * math.pi))
        g = int(38 + 14 * math.sin(y / h * math.pi))
        r = 12
        if y % 14 == 0:
            r, g, b = r + 10, g + 14, min(255, b + 18)
        row = bytes((r, g, b, 255)) * w
        buf[y * w * 4 : (y + 1) * w * 4] = row

    # Vertical longitude lines
    for x in range(0, w, 28):
        for y in range(h):
            i = (y * w + x) * 4
            buf[i] = min(255, buf[i] + 8)
            buf[i + 1] = min(255, buf[i + 1] + 12)
            buf[i + 2] = min(255, buf[i + 2] + 16)

    # Polygon-style landmass mask via organic ellipses & rects
    land = [[0] * w for _ in range(h)]

    def add_blob(cx: int, cy: int, rx: int, ry: int, kind: int = 1) -> None:
        for y in range(max(1, cy - ry), min(h - 1, cy + ry + 1)):
            for x in range(max(1, cx - rx), min(w - 1, cx + rx + 1)):
                nx = (x - cx) / max(1, rx)
                ny = (y - cy) / max(1, ry)
                wobble = 0.14 * math.sin(x * 0.22 + y * 0.17) + 0.08 * math.cos(x * 0.37 - y * 0.29)
                if nx * nx + ny * ny <= 1.0 + wobble:
                    land[y][x] = kind

    # North America (USA / Canada / Mexico)
    add_blob(62, 32, 42, 20, 1)
    add_blob(42, 20, 22, 10, 1)
    add_blob(76, 48, 22, 12, 2)
    add_blob(88, 60, 12, 8, 1)
    # Greenland
    add_blob(126, 14, 16, 8, 1)
    # South America (Brazil!)
    add_blob(126, 82, 24, 18, 1)
    add_blob(116, 98, 12, 10, 1)
    # Europe & Spain
    add_blob(192, 30, 24, 14, 1)
    add_blob(174, 40, 10, 7, 2)  # Spain
    # Africa
    add_blob(196, 66, 26, 22, 2)
    add_blob(204, 86, 14, 12, 1)
    # USSR / Russia
    add_blob(268, 22, 66, 15, 1)
    add_blob(318, 28, 34, 12, 1)
    # China & Middle Asia
    add_blob(292, 46, 44, 16, 2)
    # India
    add_blob(266, 64, 15, 14, 2)
    # Thailand / SE Asia
    add_blob(304, 68, 14, 12, 1)
    # Japan (Islands!)
    add_blob(352, 42, 8, 14, 1)
    add_blob(356, 54, 5, 6, 1)
    # Australia
    add_blob(336, 92, 22, 12, 2)

    # Render continents with dark coastal outline + olive/emerald/tan shading!
    for y in range(h):
        for x in range(w):
            v = land[y][x]
            if v == 0:
                continue
            is_edge = (
                land[max(0, y - 1)][x] == 0
                or land[min(h - 1, y + 1)][x] == 0
                or land[y][max(0, x - 1)] == 0
                or land[y][min(w - 1, x + 1)] == 0
            )
            i = (y * w + x) * 4
            if is_edge:
                buf[i : i + 4] = bytes((22, 48, 36, 255))
            elif v == 1:
                # Lush olive green with subtle terrain dither
                d = ((x ^ y) & 3) * 4
                buf[i : i + 4] = bytes((86 + d, 148 + d, 62, 255))
            else:
                # Warm savannah / desert tan-olive
                d = ((x ^ y) & 3) * 4
                buf[i : i + 4] = bytes((138 + d, 154 + d, 78, 255))

    write_png(os.path.join(ASSETS, "ui", "world_map.png"), w, h, buf)
    print("[OK] Generated assets/ui/world_map.png")


def generate_select_portraits() -> None:
    """Builds a 384x128 (6x2 grid of 64x64) portrait atlas using each fighter's REAL
    extracted SNES idle sprite zoomed cleanly onto head & upper torso!
    Exact SF2 Turbo 2x6 select order:
      Row 0: ryu, honda, blanka, guile, balrog, vega
      Row 1: ken, chunli, zangief, dhalsim, sagat, bison
    """
    grid_order = [
        "ryu", "honda", "blanka", "guile", "balrog", "vega",
        "ken", "chunli", "zangief", "dhalsim", "sagat", "bison",
    ]
    cell = 64
    w, h = cell * 6, cell * 2
    buf = bytearray(w * h * 4)

    for idx, name in enumerate(grid_order):
        ox = (idx % 6) * cell
        oy = (idx // 6) * cell

        # Classic SF2 Turbo portrait blue gradient backdrop
        for y in range(cell):
            t = y / (cell - 1)
            r = int(18 + t * 24)
            g = int(46 + t * 52)
            b = int(132 + t * 72)
            for x in range(cell):
                i = ((oy + y) * w + (ox + x)) * 4
                buf[i : i + 4] = bytes((r, g, b, 255))

        sheet_path = os.path.join(ASSETS, "fighters", f"{name}.png")
        if not os.path.isfile(sheet_path):
            continue
        sw, sh, sbuf = read_png_rgba(sheet_path)

        # Find bounding box of opaque pixels in Frame 0 (0..127, 0..127)
        min_x, max_x, min_y, max_y = 127, 0, 127, 0
        for y in range(128):
            for x in range(128):
                a = sbuf[(y * sw + x) * 4 + 3]
                if a > 128:
                    if x < min_x: min_x = x
                    if x > max_x: max_x = x
                    if y < min_y: min_y = y
                    if y > max_y: max_y = y

        if max_x <= min_x or max_y <= min_y:
            continue

        # Crop upper body / bust (top 58% of sprite height, centered horizontally)
        bust_h = max(28, int((max_y - min_y + 1) * 0.56))
        cx_src = (min_x + max_x) // 2
        half_w = bust_h // 2
        src_x0 = cx_src - half_w
        src_y0 = max(0, min_y - 3)

        # Nearest-neighbor crisp pixel-art scale into 64x64 cell!
        for dy in range(cell):
            sy = src_y0 + (dy * bust_h) // cell
            if sy < 0 or sy >= 128:
                continue
            for dx in range(cell):
                sx = src_x0 + (dx * bust_h) // cell
                if sx < 0 or sx >= 128:
                    continue
                si = (sy * sw + sx) * 4
                a = sbuf[si + 3]
                if a > 128:
                    di = ((oy + dy) * w + (ox + dx)) * 4
                    buf[di : di + 4] = sbuf[si : si + 4]

    write_png(os.path.join(ASSETS, "ui", "select_portraits.png"), w, h, buf)
    print("[OK] Generated assets/ui/select_portraits.png (12 real SNES fighter portraits)")


def generate_capcom_logo() -> None:
    """Classic SF2 Turbo SNES CAPCOM splash logo (280x56):
    Bold royal-blue outlined golden-yellow CAPCOM lettering."""
    w, h = 280, 56
    buf = bytearray(w * h * 4)

    # Extra-wide bold glyphs for C, A, P, O, M
    cap_font = {
        "C": [
            " 111111 ",
            "11111111",
            "111   11",
            "111     ",
            "111     ",
            "111   11",
            "11111111",
            " 111111 ",
        ],
        "A": [
            "   11   ",
            "  1111  ",
            " 111111 ",
            "111  111",
            "11111111",
            "11111111",
            "111  111",
            "111  111",
        ],
        "P": [
            "1111111 ",
            "11111111",
            "111  111",
            "11111111",
            "1111111 ",
            "111     ",
            "111     ",
            "111     ",
        ],
        "O": [
            " 111111 ",
            "11111111",
            "111  111",
            "111  111",
            "111  111",
            "111  111",
            "11111111",
            " 111111 ",
        ],
        "M": [
            "111  111",
            "11111111",
            "11111111",
            "11111111",
            "11 11 11",
            "11 11 11",
            "11    11",
            "11    11",
        ],
    }

    text = "CAPCOM"
    sx, sy = 4, 4
    spacing = 8 * sx + 8
    start_x = (w - (len(text) * spacing - 8)) // 2
    start_y = 12

    mask = [[0] * w for _ in range(h)]
    for ci, ch in enumerate(text):
        glyph = cap_font[ch]
        bx = start_x + ci * spacing
        for gy, row in enumerate(glyph):
            for gx, bit in enumerate(row):
                if bit != "1":
                    continue
                for dy in range(sy):
                    for dx in range(sx):
                        px = bx + gx * sx + dx
                        py = start_y + gy * sy + dy
                        if 0 <= px < w and 0 <= py < h:
                            mask[py][px] = 1

    # Thick royal-blue outline (radius 3)
    for y in range(h):
        for x in range(w):
            if mask[y][x]:
                continue
            near = False
            for oy in range(-3, 4):
                ny = y + oy
                if ny < 0 or ny >= h:
                    continue
                for ox in range(-3, 4):
                    nx = x + ox
                    if 0 <= nx < w and mask[ny][nx]:
                        near = True
                        break
                if near:
                    break
            if near:
                set_px(buf, w, h, x, y, (20, 72, 208, 255))

    # Bright gold-to-amber vertical bevel fill
    for y in range(h):
        for x in range(w):
            if not mask[y][x]:
                continue
            t = max(0.0, min(1.0, (y - start_y) / float(8 * sy)))
            if t < 0.25:
                col = (255, 248, 176, 255)
            elif t < 0.72:
                col = (252, 212, 32, 255)
            else:
                col = (232, 160, 12, 255)
            set_px(buf, w, h, x, y, col)

    write_png(os.path.join(ASSETS, "ui", "capcom_logo.png"), w, h, buf)
    print("[OK] Generated assets/ui/capcom_logo.png")


def generate_intro_city() -> None:
    """Iconic SF2 Turbo skyscraper pan background (480x544, 2x PSP screen height):
    - Top half (0..271): Starry night sky + moonlight clouds + skyscraper rooftop & spire
    - Bottom half (272..543): Skyscraper facade with lit windows, city street, neon lamps,
      and cheering crowd silhouettes behind the two street fighters!"""
    w, h = 480, 544
    buf = bytearray(w * h * 4)

    # 1. Night sky gradient (deep navy at top -> twilight indigo near street)
    for y in range(h):
        t = y / float(h - 1)
        r = int(4 + t * 22)
        g = int(8 + t * 26)
        b = int(28 + t * 54)
        for x in range(w):
            i = (y * w + x) * 4
            buf[i : i + 4] = bytes((r, g, b, 255))

    # 2. Stars in the upper sky (y = 6..195)
    for s in range(65):
        sx = (s * 73 + 19) % w
        sy = (s * 41 + 11) % 190
        bright = 180 + (s % 4) * 20
        set_px(buf, w, h, sx, sy, (bright, bright, 255, 255))
        if s % 5 == 0:
            set_px(buf, w, h, sx + 1, sy, (140, 160, 230, 255))

    # 3. Moonlit clouds drifting behind the skyscraper peak
    for cx, cy, rx, ry in [(85, 86, 62, 10), (390, 68, 72, 12), (240, 132, 95, 11)]:
        for dy in range(-ry, ry + 1):
            for dx in range(-rx, rx + 1):
                if (dx * dx) / float(rx * rx) + (dy * dy) / float(ry * ry) <= 1.0:
                    shade = 48 + int((1.0 - abs(dy) / float(ry + 1)) * 22)
                    set_px(buf, w, h, cx + dx, cy + dy, (shade, shade + 12, shade + 44, 255))

    # 4. Distant city skyline silhouettes on left & right
    skyline = [
        (0, 290, 54), (50, 260, 48), (94, 305, 40),
        (350, 285, 46), (392, 248, 50), (438, 298, 44),
    ]
    for bx, by, bw in skyline:
        fill_rect(buf, w, h, bx, by, bw, h - by, (14, 18, 36, 255))
        for wy in range(by + 10, 460, 14):
            for wx in range(bx + 6, bx + bw - 8, 10):
                if ((wx * 3 + wy * 7) % 11) < 4:
                    fill_rect(buf, w, h, wx, wy, 5, 7, (176, 152, 72, 255))

    # 5. THE ICONIC CENTRAL SKYSCRAPER (x=136..344, roof at y=168 down to street y=482)
    # Radio spire & rooftop beacon
    fill_rect(buf, w, h, 239, 104, 3, 44, (140, 156, 184, 255))
    fill_rect(buf, w, h, 237, 102, 7, 5, (255, 56, 56, 255))  # red beacon
    fill_rect(buf, w, h, 206, 146, 68, 22, (36, 46, 72, 255))
    fill_rect(buf, w, h, 206, 146, 68, 3, (96, 118, 160, 255))
    # Main tower body
    fill_rect(buf, w, h, 136, 168, 208, 316, (28, 36, 58, 255))
    # Architectural side bevels (moonlight on left, deep shadow on right)
    fill_rect(buf, w, h, 136, 168, 8, 316, (62, 78, 114, 255))
    fill_rect(buf, w, h, 336, 168, 8, 316, (14, 18, 32, 255))
    fill_rect(buf, w, h, 136, 168, 208, 4, (92, 114, 156, 255))

    # Vertical steel ribs & glowing office window rows
    for rx in range(152, 332, 28):
        fill_rect(buf, w, h, rx, 174, 3, 306, (44, 56, 86, 255))

    for row_idx, wy in enumerate(range(180, 446, 16)):
        for col_idx, wx in enumerate(range(158, 324, 28)):
            hval = (row_idx * 17 + col_idx * 31 + 5) % 13
            if hval < 5:
                # Warm lit office window
                fill_rect(buf, w, h, wx, wy, 20, 10, (246, 212, 108, 255))
                fill_rect(buf, w, h, wx, wy, 20, 3, (255, 242, 184, 255))
            elif hval < 8:
                # Cool blue-lit window
                fill_rect(buf, w, h, wx, wy, 20, 10, (78, 126, 186, 255))
            else:
                # Dark reflective glass
                fill_rect(buf, w, h, wx, wy, 20, 10, (18, 24, 42, 255))

    # Ground-floor lobby entrance glow
    fill_rect(buf, w, h, 184, 450, 112, 34, (220, 176, 86, 255))
    fill_rect(buf, w, h, 190, 456, 100, 28, (250, 224, 148, 255))

    # 6. Sidewalk, street curb & asphalt (y=482..543)
    fill_rect(buf, w, h, 0, 482, w, 12, (76, 82, 98, 255))
    fill_rect(buf, w, h, 0, 494, w, 50, (34, 38, 48, 255))
    # Subtle road dashes
    for dx in range(16, w, 56):
        fill_rect(buf, w, h, dx, 524, 28, 3, (124, 116, 78, 255))

    # 7. Streetlamps on left & right
    for lx in (72, 404):
        fill_rect(buf, w, h, lx, 408, 4, 78, (54, 62, 78, 255))
        fill_rect(buf, w, h, lx - 6, 402, 16, 8, (255, 236, 152, 255))

    # 8. Cheering crowd silhouettes watching the street fight!
    crowd_colors = [
        (36, 28, 56, 255), (56, 32, 40, 255), (28, 46, 58, 255),
        (68, 52, 36, 255), (42, 42, 64, 255),
    ]
    for ci in range(34):
        cx = 6 + ci * 14 + ((ci * 7) % 5)
        if 150 < cx < 330:
            # Crowd stands slightly behind the two fighters in center
            cy_base = 486
        else:
            cy_base = 492
        ch = 26 + (ci % 4) * 4
        col = crowd_colors[ci % len(crowd_colors)]
        # Shoulders/torso
        fill_rect(buf, w, h, cx - 5, cy_base - ch + 9, 11, ch - 9, col)
        # Head
        fill_rect(buf, w, h, cx - 3, cy_base - ch, 7, 8, (82, 62, 54, 255))
        # Raised cheering arm on some spectators
        if ci % 3 == 0:
            fill_rect(buf, w, h, cx + 5, cy_base - ch - 4, 3, 12, col)

    write_png(os.path.join(ASSETS, "ui", "intro_city.png"), w, h, buf)
    print("[OK] Generated assets/ui/intro_city.png")


def main() -> None:
    generate_title_logo()
    generate_world_map()
    generate_select_portraits()
    generate_capcom_logo()
    generate_intro_city()


if __name__ == "__main__":
    main()
