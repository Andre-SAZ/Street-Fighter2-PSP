#!/usr/bin/env python3
"""Extracts real 4bpp SNES fighter sprites directly from a Street Fighter II Turbo (USA) .sfc ROM
and builds 512x512 (4x4 grid of 128x128) spritesheets compatible with sf2_turbo_psp.

Supports Ryu & Ken (full 16-frame Shoto sheets) and all 12 SF2 Turbo fighters (DMA + OAM tables).

Usage:
    python3 scripts/extract_snes_sprites.py --rom "/path/to/Street Fighter II Turbo (USA).sfc"
    python3 scripts/extract_snes_sprites.py --rom "/path/to/rom.sfc" --fighter all
"""

import argparse
import os
import struct
import sys
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, "assets")

# Verified HiROM offsets for Street Fighter II Turbo (USA).sfc (unheadered 2.5 MiB)
PAL_RYU_SKIN = 0x0FC160
PAL_RYU_GI   = 0x0FF520
PAL_KEN_BASE = 0x0FC2E0

# All 12 fighters' verified DMA (Bank 0x04), OAM (Bank 0x0E..0x0F), and EXACT In-Game P1 Palettes (Bank 0x0F).
# Note: Capcom's internal ROM order for the 4 bosses uses Japanese names (8=Bison, 9=Sagat, 10=Balrog, 11=Vega).
FIGHTERS = {
    "ryu":     {"dma": 0x040043, "oam": 0x0E0000, "pal": 0x0FC5E0, "pal_p2": 0x0FC5C0},
    "honda":   {"dma": 0x040995, "oam": 0x0E1BEA, "pal": 0x0FC680, "pal_p2": 0x0FC660},
    "blanka":  {"dma": 0x040D2F, "oam": 0x0E3C1F, "pal": 0x0FC700, "pal_p2": 0x0FC720},
    "guile":   {"dma": 0x04121C, "oam": 0x0E570F, "pal": 0x0FC780, "pal_p2": 0x0FC760},
    "ken":     {"dma": 0x040043, "oam": 0x0E7763, "pal": 0x0FC800, "pal_p2": 0x0FC7E0},
    "chunli":  {"dma": 0x0415B6, "oam": 0x0E951A, "pal": 0x0FC880, "pal_p2": 0x0FC8A0},
    "zangief": {"dma": 0x041AEC, "oam": 0x0EB394, "pal": 0x0FC900, "pal_p2": 0x0FC8E0},
    "dhalsim": {"dma": 0x041E58, "oam": 0x0ED879, "pal": 0x0FC980, "pal_p2": 0x0FC9A0},
    "bison":   {"dma": 0x0422FC, "oam": 0x0EFA11, "pal": 0x0FC9E0, "pal_p2": 0x0FCA00},
    "sagat":   {"dma": 0x04259A, "oam": 0x0F1574, "pal": 0x0FCBA0, "pal_p2": 0x0FCB80},
    "balrog":  {"dma": 0x0428CF, "oam": 0x0F2CAA, "pal": 0x0FCC20, "pal_p2": 0x0FCC00},
    "vega":    {"dma": 0x042D67, "oam": 0x0F4905, "pal": 0x0FCCA0, "pal_p2": 0x0FCCC0},
}

# 16-frame Shoto mapping (4x4 grid of 128x128 = 512x512):
#  0: Idle_0, 1: Idle_1, 2: Walk_0, 3: Walk_1,
#  4: Crouch, 5: Jump, 6: StandPunch startup, 7: StandPunch active,
#  8: CrouchKick active, 9: Hadouken, 10: Blockstun, 11: Hitstun,
# 12: Knockdown, 13: StandKick / JumpKick, 14: Shoryuken, 15: Tatsumaki
FIGHTER_FRAME_MAPS = {
    "ryu":     [0, 2, 3, 5, 11, 8, 16, 17, 39, 88, 68, 54, 71, 29, 25, 94],
    "ken":     [0, 2, 3, 5, 11, 8, 16, 17, 39, 88, 68, 54, 71, 29, 25, 94],
    "chunli":  [0, 1, 3, 4, 10, 9, 25, 26, 102, 28, 52, 56, 66, 16, 18, 19],
    "guile":   [0, 1, 3, 4, 8, 10, 18, 21, 49, 36, 77, 72, 91, 64, 32, 37],
    "honda":   [0, 1, 2, 4, 10, 7, 22, 24, 18, 30, 11, 60, 62, 47, 57, 56],
    "blanka":  [0, 1, 2, 4, 9, 10, 19, 14, 44, 52, 23, 65, 72, 39, 41, 53],
    "zangief": [0, 1, 12, 13, 5, 7, 28, 29, 35, 32, 16, 18, 26, 33, 15, 57],
    "dhalsim": [0, 1, 12, 13, 18, 19, 64, 65, 87, 58, 24, 27, 32, 85, 55, 103],
    "bison":   [0, 1, 6, 7, 8, 5, 16, 18, 37, 41, 15, 13, 27, 34, 38, 45],
    "sagat":   [0, 1, 2, 3, 9, 31, 16, 17, 24, 63, 13, 15, 29, 22, 45, 25],
    "balrog":  [0, 1, 3, 4, 9, 8, 34, 36, 60, 40, 15, 13, 20, 37, 50, 40],
    "vega":    [0, 1, 2, 3, 10, 5, 24, 25, 45, 38, 13, 15, 37, 79, 47, 52],
}

# Extended 16-frame sheets (<name>_ext.png -> engine slots 16..31):
# 16 StandLP, 17 StandHP, 18 StandLK, 19 StandHK, 20 CrouchLP/MP, 21 CrouchHP,
# 22 CrouchLK, 23 JumpPunch, 24 JumpFall, 25 JumpHK, 26 SpecialWindup,
# 27 CrouchBlock, 28 AirKnockback, 29 GetUp, 30/31 WinPose (all 12 visually verified!)
FIGHTER_EXT_MAPS = {
    "ryu":     [18, 20, 37, 32, 27, 27, 40, 48,  7, 47, 86, 12, 58, 61, 73, 74],
    "ken":     [18, 20, 37, 32, 27, 27, 40, 48,  7, 47, 86, 12, 58, 61, 73, 74],
    "chunli":  [23, 26, 69, 70, 37, 38, 80, 40, 8, 82, 25, 53, 65, 63, 32, 33],
    "guile":   [23, 39, 59, 68, 48, 57, 40, 26,  6, 98, 35, 12, 84, 85, 87, 92],
    "honda":   [23, 39, 46, 47, 35, 36, 68, 43,  8, 91, 40, 11, 61, 63, 51, 57],
    "blanka":  [17, 23, 37, 39, 26, 29, 46, 32, 30, 50, 51, 11, 71, 74, 59, 60],
    "zangief": [16, 32, 48, 49, 41, 62, 71,  8,  9, 108, 59, 10, 24, 67,  3, 15],
    "dhalsim": [65, 60, 75, 79, 67, 68, 89, 71, 20, 90, 91, 24, 31, 33, 42, 44],
    "bison":   [17, 29, 72, 34, 35, 36, 78, 43, 38, 85, 42, 10, 30, 24, 54, 55],
    "sagat":   [61, 17, 21, 23, 18, 19, 59, 32, 33, 25, 66, 12, 27, 26, 36, 41],
    "balrog":  [33, 40, 35, 47, 59, 60, 56, 54,  8, 72, 68, 11, 24, 21, 26, 42],
    "vega":    [77, 25, 58, 79, 82, 23, 80, 59,  6, 42, 17, 12, 36, 43, 30, 48],
}
EXT_AERIAL = (7, 8, 9, 12)

CELL_SIZE = 128
SHEET_COLS = 4
ANCHOR_X = 48
ANCHOR_Y = 120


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


def bgr555_to_rgba(w: int, transparent: bool = False) -> tuple[int, int, int, int]:
    if transparent:
        return (0, 0, 0, 0)
    r = (w & 31) * 255 // 31
    g = ((w >> 5) & 31) * 255 // 31
    b = ((w >> 10) & 31) * 255 // 31
    return (r, g, b, 255)


def scale_bgr555(w: int, factor: float) -> int:
    r = max(0, min(31, int((w & 31) * factor)))
    g = max(0, min(31, int(((w >> 5) & 31) * factor)))
    b = max(0, min(31, int(((w >> 10) & 31) * factor)))
    return r | (g << 5) | (b << 10)


def build_palette(rom: bytes, name: str, alt_p2: bool = False) -> list[tuple[int, int, int, int]]:
    key = "pal_p2" if (alt_p2 and "pal_p2" in FIGHTERS[name]) else "pal"
    words = struct.unpack_from("<16H", rom, FIGHTERS[name][key])
    return [bgr555_to_rgba(w, i == 0) for i, w in enumerate(words)]


def decode_4bpp_tile(data: bytes, off: int) -> list[int]:
    px = [0] * 64
    for y in range(8):
        b0 = data[off + y * 2]
        b1 = data[off + y * 2 + 1]
        b2 = data[off + 16 + y * 2]
        b3 = data[off + 16 + y * 2 + 1]
        for x in range(8):
            bit = 7 - x
            px[y * 8 + x] = (
                ((b0 >> bit) & 1)
                | (((b1 >> bit) & 1) << 1)
                | (((b2 >> bit) & 1) << 2)
                | (((b3 >> bit) & 1) << 3)
            )
    return px


def build_frame_vram(rom: bytes, dma_base: int, frame_id: int) -> bytearray:
    vram = bytearray(8 * 16 * 32)
    rel = struct.unpack_from("<H", rom, dma_base + frame_id * 2)[0]
    pos = dma_base + rel
    while True:
        sz = rom[pos] * 16
        addr = rom[pos + 1] | (rom[pos + 2] << 8)
        bank = rom[pos + 3]
        slot = rom[pos + 4]
        rom_off = ((bank - 0xC0) << 16) | addr
        dst = (slot & 0x0F) * 0x200
        if dst + sz <= len(vram) and rom_off + sz <= len(rom):
            vram[dst : dst + sz] = rom[rom_off : rom_off + sz]
        pos += 5
        if slot & 0x80:
            break
    return vram


def render_snes_frame(
    rom: bytes,
    dma_base: int,
    oam_base: int,
    frame_id: int,
    pal: list[tuple[int, int, int, int]],
) -> tuple[dict[tuple[int, int], tuple[int, int, int, int]], int]:
    vram = build_frame_vram(rom, dma_base, frame_id)
    rel = struct.unpack_from("<H", rom, oam_base + frame_id * 2)[0]
    pos = oam_base + rel
    count = rom[pos]
    pos += 1

    entries = []
    for _ in range(count):
        dx = struct.unpack_from("b", rom, pos)[0]
        dy = struct.unpack_from("b", rom, pos + 1)[0]
        tile = rom[pos + 2]
        flags = rom[pos + 3]
        entries.append((dx, dy, tile, flags))
        pos += 4

    pixels: dict[tuple[int, int], tuple[int, int, int, int]] = {}
    max_y = -999

    for dx, dy, tile, flags in reversed(entries):
        is_16 = (flags & 0x01) != 0
        hflip = (flags & 0x40) != 0
        vflip = (flags & 0x80) != 0
        sub = [(0, 0, 0), (8, 0, 1), (0, 8, 16), (8, 8, 17)] if is_16 else [(0, 0, 0)]
        size = 16 if is_16 else 8
        for sx, sy, dt in sub:
            tpx = decode_4bpp_tile(vram, ((tile + dt) & 0x7F) * 32)
            for y in range(8):
                for x in range(8):
                    ci = tpx[y * 8 + x]
                    if ci == 0:
                        continue
                    px = (size - 1 - (sx + x)) if hflip else (sx + x)
                    py = (size - 1 - (sy + y)) if vflip else (sy + y)
                    gx = -(dx + px)
                    gy = dy + py
                    pixels[(gx, gy)] = pal[ci]
                    if gy > max_y:
                        max_y = gy

    return pixels, max_y


def extract_fighter_sheet(rom: bytes, name: str, out_path: str, frame_map=None, aerial=(5, 14, 15), alt_p2: bool = False) -> None:
    info = FIGHTERS[name]
    pal = build_palette(rom, name, alt_p2=alt_p2)
    if frame_map is None:
        frame_map = FIGHTER_FRAME_MAPS.get(name, list(range(16)))

    sheet_w = CELL_SIZE * SHEET_COLS
    sheet_h = CELL_SIZE * SHEET_COLS
    buf = bytearray(sheet_w * sheet_h * 4)

    for slot_idx, snes_fid in enumerate(frame_map):
        pixels, max_y = render_snes_frame(rom, info["dma"], info["oam"], snes_fid, pal)
        if not pixels:
            continue

        ox = (slot_idx % SHEET_COLS) * CELL_SIZE
        oy = (slot_idx // SHEET_COLS) * CELL_SIZE

        y_shift = ANCHOR_Y - max_y
        if slot_idx in aerial:  # Aerial poses
            y_shift -= 10

        for (gx, gy), rgba in pixels.items():
            cx = ANCHOR_X + gx
            cy = gy + y_shift
            if 0 <= cx < CELL_SIZE and 0 <= cy < CELL_SIZE:
                dst = ((oy + cy) * sheet_w + (ox + cx)) * 4
                buf[dst : dst + 4] = bytes(rgba)

    write_png(out_path, sheet_w, sheet_h, buf)
    print(f"[OK] Extracted {name:8s} -> {out_path} ({len(frame_map)} SNES frames)")


def main() -> int:
    parser = argparse.ArgumentParser(description="Extract real SNES SF2 Turbo sprites from .sfc ROM")
    parser.add_argument("--rom", required=True, help="Path to Street Fighter II Turbo (USA).sfc")
    parser.add_argument(
        "--fighter",
        default="shoto",
        help="Fighter name (ryu, ken, guile, chunli, ...), 'shoto' (ryu+ken), or 'all' (12 fighters)",
    )
    args = parser.parse_args()

    if not os.path.isfile(args.rom):
        print(f"[ERRO] ROM nao encontrada: {args.rom}", file=sys.stderr)
        return 1

    with open(args.rom, "rb") as f:
        rom = f.read()

    if len(rom) % 1024 == 512:
        rom = rom[512:]

    title = rom[0xFFC0 : 0xFFC0 + 21].decode("ascii", errors="ignore").strip()
    print(f"[INFO] ROM detectada: '{title}' ({len(rom)} bytes)")

    if args.fighter == "shoto":
        targets = ["ryu", "ken"]
    elif args.fighter == "all":
        targets = list(FIGHTERS.keys())
    elif args.fighter in FIGHTERS:
        targets = [args.fighter]
    else:
        print(f"[ERRO] Lutador desconhecido: {args.fighter}", file=sys.stderr)
        return 1

    for name in targets:
        extract_fighter_sheet(rom, name, os.path.join(ASSETS, "fighters", f"{name}.png"))
        extract_fighter_sheet(rom, name, os.path.join(ASSETS, "fighters", f"{name}_p2.png"), alt_p2=True)
        if name in FIGHTER_EXT_MAPS:
            extract_fighter_sheet(rom, name, os.path.join(ASSETS, "fighters", f"{name}_ext.png"),
                                  FIGHTER_EXT_MAPS[name], EXT_AERIAL)
            extract_fighter_sheet(rom, name, os.path.join(ASSETS, "fighters", f"{name}_p2_ext.png"),
                                  FIGHTER_EXT_MAPS[name], EXT_AERIAL, alt_p2=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
