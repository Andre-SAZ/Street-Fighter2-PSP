#!/usr/bin/env python3
"""Decodes SNES SPC700 BRR ADPCM audio samples directly from a Street Fighter II Turbo (USA).sfc ROM
into 16-bit PCM WAV files.

Usage:
    python3 scripts/extract_snes_audio.py --rom "/path/to/Street Fighter II Turbo (USA).sfc" --out assets/sfx_rom
"""

import argparse
import os
import struct
import sys
import wave


def decode_brr_stream(rom: bytes, start_off: int, max_blocks: int = 4000) -> list[int]:
    """Standard Nintendo S-DSP BRR (Bit Rate Reduction) 4-bit ADPCM decoder."""
    samples: list[int] = []
    p1 = 0
    p2 = 0
    pos = start_off

    for _ in range(max_blocks):
        if pos + 9 > len(rom):
            break
        hdr = rom[pos]
        shift = (hdr >> 4) & 0x0F
        filt = (hdr >> 2) & 0x03
        end = (hdr & 0x01) != 0

        for i in range(1, 9):
            byte = rom[pos + i]
            for nib_raw in ((byte >> 4) & 0x0F, byte & 0x0F):
                nib = nib_raw - 16 if nib_raw >= 8 else nib_raw
                if shift <= 12:
                    s = (nib << shift) >> 1
                else:
                    s = -2048 if nib < 0 else 0

                if filt == 1:
                    s += p1 + ((-p1) >> 4)
                elif filt == 2:
                    s += (p1 << 1) + ((-3 * p1) >> 5) - p2 + (p2 >> 4)
                elif filt == 3:
                    s += (p1 << 1) + ((-13 * p1) >> 6) - p2 + ((3 * p2) >> 4)

                # Clamp to 16-bit signed (matching S-DSP 15-bit wrap + saturation)
                if s > 32767:
                    s = 32767
                elif s < -32768:
                    s = -32768

                # Scale up slightly for audible 16-bit WAV output
                out = max(-32768, min(32767, s << 1))
                samples.append(out)
                p2 = p1
                p1 = s

        pos += 9
        if end:
            break

    return samples


def write_wav_int16(path: str, samples: list[int], sample_rate: int = 16000) -> None:
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with wave.open(path, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(sample_rate)
        wf.writeframes(struct.pack(f"<{len(samples)}h", *samples))


def scan_brr_streams(rom: bytes, start: int = 0x230000, end: int = 0x26FF00, min_blocks: int = 80) -> list[tuple[int, int]]:
    streams: list[tuple[int, int]] = []
    off = start
    while off < end:
        p = off
        blocks = 0
        valid = True
        while p + 9 <= len(rom) and blocks < 4000:
            hdr = rom[p]
            if (hdr >> 4) > 12:
                valid = False
                break
            blocks += 1
            p += 9
            if hdr & 0x01:
                break
        if valid and blocks >= min_blocks and (rom[p - 9] & 0x01):
            streams.append((off, blocks))
            off = p
        else:
            off += 1
    return streams


def main() -> int:
    parser = argparse.ArgumentParser(description="Extract SNES SPC700 BRR audio samples from SF2T ROM")
    parser.add_argument("--rom", required=True, help="Path to Street Fighter II Turbo (USA).sfc")
    parser.add_argument("--out", default="assets/sfx_rom", help="Output directory for decoded WAV clips")
    parser.add_argument("--rate", type=int, default=16000, help="Playback sample rate in Hz (default: 16000)")
    args = parser.parse_args()

    if not os.path.isfile(args.rom):
        print(f"[ERRO] ROM nao encontrada: {args.rom}", file=sys.stderr)
        return 1

    with open(args.rom, "rb") as f:
        rom = f.read()
    if len(rom) % 1024 == 512:
        rom = rom[512:]

    streams = scan_brr_streams(rom)
    print(f"[INFO] Encontrados {len(streams)} streams BRR nos bancos 0x23..0x26")

    extracted = 0
    for idx, (off, blocks) in enumerate(streams):
        samples = decode_brr_stream(rom, off, blocks)
        if not samples:
            continue
        out_file = os.path.join(args.out, f"brr_{idx:02d}_0x{off:06X}.wav")
        write_wav_int16(out_file, samples, args.rate)
        extracted += 1

    print(f"[OK] Decodificados {extracted} arquivos WAV em {args.out}/")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
