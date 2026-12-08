#!/usr/bin/env python3
"""Extracts real 4bpp SNES fighter sprites directly from a Street Fighter II Turbo (USA) .sfc ROM
and builds 512x512 (4x4 grid of 128x128) spritesheets compatible with sf2_turbo_psp.

Usage:
    python3 scripts/extract_snes_sprites.py --rom "/path/to/Street Fighter II Turbo (USA).sfc"
"""

import argparse
import os
import struct
import sys
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, "assets")

# Verified HiROM offsets for Street Fighter II Turbo (USA).sfc (unheadered 2.5 MiB)
RYU_DMA_TABLE = 0x040043
RYU_OAM_TABLE = 0x0E0000
PAL_RYU_SKIN  = 0x0FC160
PAL_RYU_GI    = 0x0FF520
PAL_KEN_BASE  = 0x0FC2E0

# Mapping from our engine's 13 animation slots (0..12) to SNES SF2T Ryu/Ken frame IDs:
#  0: Idle_0, 1: Idle_1, 2: Walk_0, 3: Walk_1, 4: Crouch, 5: Jump,
#  6: StandPunch startup, 7: StandPunch active, 8: CrouchKick active,
#  9: Hadouken, 10: Blockstun, 11: Hitstun, 12: Knockdown
ENGINE_FRAME_MAP = [0, 2, 3, 5, 11, 8, 16, 17, 39, 88, 68, 54, 71]

CELL_SIZE = 128
SHEET_COLS = 4
ANCHOR_X = 48   # Fighter horizontal center (facing right)
ANCHOR_Y = 120  # Fighter feet baseline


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


def build_ryu_palette(rom: bytes) -> list[tuple[int, int, int, int]]:
    w_skin = struct.unpack_from("<16H", rom, PAL_RYU_SKIN)
    w_gi = struct.unpack_from("<16H", rom, PAL_RYU_GI)
    words = [
        0x0000,
        w_skin[1], w_skin[2], w_skin[3], w_skin[4], w_skin[5], w_skin[6],
        w_skin[12],  # bright red headband
        w_gi[8], w_gi[9], w_gi[10], w_gi[11], w_gi[12], w_gi[13],  # 6-shade white->gray gi
        w_skin[13],  # dark red headband
        0x0842,      # dark outline
    ]
    return [bgr555_to_rgba(w, i == 0) for i, w in enumerate(words)]


def build_ken_palette(rom: bytes) -> list[tuple[int, int, int, int]]:
    w_ken = struct.unpack_from("<16H", rom, PAL_KEN_BASE)
    # 6-shade crimson red gi derived from Ken's ROM palette (indices 7..10)
    gi0 = w_ken[7]
    gi1 = w_ken[8]
    gi2 = w_ken[9]
    gi3 = w_ken[10]
    gi4 = scale_bgr555(gi3, 0.72)
    gi5 = scale_bgr555(gi3, 0.45)
    words = [
        0x0000,
        w_ken[1], w_ken[2], w_ken[3], w_ken[4], w_ken[5], w_ken[6],
        w_ken[13],  # bright blonde hair/band
        gi0, gi1, gi2, gi3, gi4, gi5,  # 6-shade crimson gi
        w_ken[14],  # darker blonde hair/band
        0x0842,     # dark outline
    ]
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
    """Renders a single SNES metasprite frame flipped to face RIGHT.
    Returns (pixels_dict[(x, y)] -> rgba, max_y_feet) in sprite-local coordinates.
    """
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
                    # Native SNES sprites face LEFT; mirror X so engine sprites face RIGHT.
                    gx = -(dx + px)
                    gy = dy + py
                    pixels[(gx, gy)] = pal[ci]
                    if gy > max_y:
                        max_y = gy

    return pixels, max_y


def extract_fighter_sheet(
    rom: bytes,
    out_path: str,
    pal: list[tuple[int, int, int, int]],
) -> None:
    sheet_w = CELL_SIZE * SHEET_COLS
    sheet_h = CELL_SIZE * SHEET_COLS
    buf = bytearray(sheet_w * sheet_h * 4)

    for slot_idx, snes_fid in enumerate(ENGINE_FRAME_MAP):
        pixels, max_y = render_snes_frame(rom, RYU_DMA_TABLE, RYU_OAM_TABLE, snes_fid, pal)
        if not pixels:
            continue

        ox = (slot_idx % SHEET_COLS) * CELL_SIZE
        oy = (slot_idx // SHEET_COLS) * CELL_SIZE

        # Align fighter feet cleanly to ANCHOR_Y (120) inside the 128x128 cell
        y_shift = ANCHOR_Y - max_y
        # Keep Jump (slot 5) slightly lifted visually
        if slot_idx == 5:
            y_shift -= 12

        for (gx, gy), rgba in pixels.items():
            cx = ANCHOR_X + gx
            cy = gy + y_shift
            if 0 <= cx < CELL_SIZE and 0 <= cy < CELL_SIZE:
                dst = ((oy + cy) * sheet_w + (ox + cx)) * 4
                buf[dst : dst + 4] = bytes(rgba)

    write_png(out_path, sheet_w, sheet_h, buf)
    print(f"[OK] Extracted {out_path} ({len(ENGINE_FRAME_MAP)} real SNES frames)")


def main() -> int:
    parser = argparse.ArgumentParser(description="Extract real SNES SF2 Turbo sprites from .sfc ROM")
    parser.add_argument("--rom", required=True, help="Path to Street Fighter II Turbo (USA).sfc")
    args = parser.parse_args()

    if not os.path.isfile(args.rom):
        print(f"[ERRO] ROM nao encontrada: {args.rom}", file=sys.stderr)
        return 1

    with open(args.rom, "rb") as f:
        rom = f.read()

    # Strip optional 512-byte copier header if present
    if len(rom) % 1024 == 512:
        rom = rom[512:]

    if len(rom) < 0x200000:
        print(f"[ERRO] Tamanho de ROM invalido: {len(rom)} bytes", file=sys.stderr)
        return 1

    title = rom[0xFFC0 : 0xFFC0 + 21].decode("ascii", errors="ignore").strip()
    print(f"[INFO] ROM detectada: '{title}' ({len(rom)} bytes)")

    ryu_pal = build_ryu_palette(rom)
    ken_pal = build_ken_palette(rom)

    extract_fighter_sheet(rom, os.path.join(ASSETS, "fighters", "ryu.png"), ryu_pal)
    extract_fighter_sheet(rom, os.path.join(ASSETS, "fighters", "ken.png"), ken_pal)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
