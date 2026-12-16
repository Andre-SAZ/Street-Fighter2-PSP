#!/usr/bin/env python3
"""
Generates 16-bit SNES/GBA JRPG pixel-art assets for Street Fighter II Turbo PSP World Tour:
  1. assets/world/world_tileset.png  (256x128 RGBA, 16x8 grid of 16x16 tiles)
  2. assets/world/world_chars.png    (192x384 RGBA, 12 frames x 16 chars of 16x24 JRPG sprites)
Zero external dependencies (pure Python + zlib/struct).
"""
import os
import struct
import zlib


class RGBA:
    def __init__(self, w, h, fill=(0, 0, 0, 0)):
        self.w = w
        self.h = h
        self.buf = bytearray(bytes(fill) * (w * h))

    def put(self, x, y, rgba):
        if 0 <= x < self.w and 0 <= y < self.h:
            i = (y * self.w + x) * 4
            if len(rgba) == 3:
                rgba = (rgba[0], rgba[1], rgba[2], 255)
            a = rgba[3]
            if a == 255:
                self.buf[i:i + 4] = bytes(rgba)
            elif a > 0:
                da = self.buf[i + 3]
                if da == 0:
                    self.buf[i:i + 4] = bytes(rgba)
                else:
                    inv = 255 - a
                    r = (rgba[0] * a + self.buf[i] * inv) // 255
                    g = (rgba[1] * a + self.buf[i + 1] * inv) // 255
                    b = (rgba[2] * a + self.buf[i + 2] * inv) // 255
                    na = min(255, a + (da * inv) // 255)
                    self.buf[i:i + 4] = bytes((r, g, b, na))

    def get(self, x, y):
        if 0 <= x < self.w and 0 <= y < self.h:
            i = (y * self.w + x) * 4
            return (self.buf[i], self.buf[i + 1], self.buf[i + 2], self.buf[i + 3])
        return (0, 0, 0, 0)

    def rect(self, x0, y0, w, h, rgba):
        for y in range(y0, y0 + h):
            for x in range(x0, x0 + w):
                self.put(x, y, rgba)

    def blit(self, src, dx, dy, flip_x=False):
        for y in range(src.h):
            for x in range(src.w):
                sx = (src.w - 1 - x) if flip_x else x
                c = src.get(sx, y)
                if c[3] > 0:
                    self.put(dx + x, dy + y, c)

    def save_png(self, path):
        os.makedirs(os.path.dirname(path), exist_ok=True)
        def chunk(tag, data):
            return struct.pack("!I", len(data)) + tag + data + struct.pack("!I", zlib.crc32(tag + data) & 0xFFFFFFFF)
        raw = bytearray()
        stride = self.w * 4
        for y in range(self.h):
            raw.append(0)
            raw.extend(self.buf[y * stride:(y + 1) * stride])
        ihdr = struct.pack("!IIBBBBB", self.w, self.h, 8, 6, 0, 0, 0)
        with open(path, "wb") as f:
            f.write(b"\x89PNG\r\n\x1a\n")
            f.write(chunk(b"IHDR", ihdr))
            f.write(chunk(b"IDAT", zlib.compress(bytes(raw), 6)))
            f.write(chunk(b"IEND", b""))


def shade(rgb, factor):
    return (
        max(0, min(255, int(rgb[0] * factor))),
        max(0, min(255, int(rgb[1] * factor))),
        max(0, min(255, int(rgb[2] * factor))),
        255,
    )


# =============================================================================
# PART 1: 16-BIT JRPG TILESET (256x128 = 16x8 grid of 16x16 tiles)
# =============================================================================
def build_tileset():
    sheet = RGBA(256, 128, (0, 0, 0, 0))

    def set_tile(tid, tile_img):
        tx = (tid % 16) * 16
        ty = (tid // 16) * 16
        sheet.blit(tile_img, tx, ty)

    def tfill(rgb):
        return RGBA(16, 16, (rgb[0], rgb[1], rgb[2], 255))

    # --- WALKABLE FLOOR TILES (0..31) ---
    # 0: Sidewalk (detailed beveled paving stones)
    t = tfill((158, 164, 174))
    t.rect(0, 0, 16, 1, (186, 192, 202))
    t.rect(0, 0, 1, 16, (182, 188, 198))
    t.rect(0, 8, 16, 1, (124, 130, 142))
    t.rect(8, 0, 1, 8, (124, 130, 142))
    t.rect(4, 8, 1, 8, (124, 130, 142))
    t.rect(0, 15, 16, 1, (112, 118, 130))
    t.rect(15, 0, 1, 16, (118, 124, 136))
    t.put(3, 3, (176, 182, 192)); t.put(12, 5, (140, 146, 156)); t.put(10, 12, (176, 182, 192))
    set_tile(0, t)

    # 1: Asphalt
    t = tfill((52, 56, 68))
    for px, py, c in [(2,3,(64,68,82)),(7,2,(44,48,58)),(13,6,(64,68,82)),(4,10,(44,48,58)),(10,13,(64,68,82)),(14,14,(44,48,58))]:
        t.put(px, py, c)
    set_tile(1, t)

    # 2: RoadLine (dashed yellow center stripe)
    t = tfill((52, 56, 68))
    t.rect(2, 7, 10, 2, (244, 198, 52))
    t.rect(2, 6, 10, 1, (164, 132, 42))
    set_tile(2, t)

    # 3: Crosswalk
    t = tfill((52, 56, 68))
    for y in (1, 6, 11):
        t.rect(2, y, 12, 3, (232, 236, 244))
        t.rect(2, y + 2, 12, 1, (186, 192, 204))
    set_tile(3, t)

    # 4: DojoFloor (warm polished cedar wood planks)
    t = tfill((164, 112, 62))
    for y in range(0, 16, 4):
        t.rect(0, y, 16, 1, (186, 132, 76))
        t.rect(0, y + 3, 16, 1, (118, 76, 38))
    t.rect(6, 0, 1, 4, (118, 76, 38))
    t.rect(12, 4, 1, 4, (118, 76, 38))
    t.rect(3, 8, 1, 4, (118, 76, 38))
    t.rect(10, 12, 1, 4, (118, 76, 38))
    set_tile(4, t)

    # 5: Tatami (rich woven Japanese mat)
    t = tfill((148, 174, 96))
    for y in range(1, 15, 2):
        t.rect(1, y, 14, 1, (164, 190, 108))
    t.rect(0, 0, 16, 1, (54, 84, 52))
    t.rect(0, 15, 16, 1, (44, 70, 44))
    t.rect(0, 0, 1, 16, (66, 98, 60))
    t.rect(15, 0, 1, 16, (54, 84, 52))
    set_tile(5, t)

    # 6: RingMat (wrestling / fight club canvas)
    t = tfill((56, 102, 168))
    t.rect(1, 1, 14, 14, (68, 118, 186))
    t.rect(2, 2, 12, 1, (92, 142, 210))
    t.rect(0, 15, 16, 1, (192, 52, 56))
    set_tile(6, t)

    # 7: PlazaTile (two-tone marble courtyard)
    t = tfill((184, 176, 160))
    t.rect(0, 0, 8, 8, (202, 194, 178))
    t.rect(8, 8, 8, 8, (202, 194, 178))
    t.rect(0, 0, 16, 1, (216, 208, 194))
    t.rect(0, 15, 16, 1, (142, 134, 120))
    t.rect(15, 0, 1, 16, (142, 134, 120))
    set_tile(7, t)

    # 8: Grass (lush 16-bit park grass)
    t = tfill((74, 148, 68))
    for px, py in [(2,3),(3,2),(10,5),(11,4),(5,11),(6,10),(13,13),(14,12)]:
        t.put(px, py, (104, 184, 84))
    for px, py in [(3,4),(11,6),(6,12),(13,14)]:
        t.put(px, py, (52, 114, 48))
    set_tile(8, t)

    # 9: PierWood (dock planks)
    t = tfill((142, 102, 66))
    for x in range(0, 16, 4):
        t.rect(x, 0, 1, 16, (98, 66, 40))
        t.rect(x + 1, 0, 1, 16, (162, 120, 80))
    t.rect(0, 14, 16, 2, (88, 58, 34))
    set_tile(9, t)

    # 10: OfficeTile (ICPO clean blue-gray interior floor)
    t = tfill((166, 178, 196))
    t.rect(0, 0, 8, 8, (182, 194, 212))
    t.rect(8, 8, 8, 8, (182, 194, 212))
    t.rect(0, 15, 16, 1, (130, 142, 162))
    t.rect(15, 0, 1, 16, (130, 142, 162))
    set_tile(10, t)

    # 11: RedCarpet (Shadaloo throne carpet with gold trim)
    t = tfill((168, 36, 46))
    t.rect(0, 0, 2, 16, (236, 194, 58))
    t.rect(14, 0, 2, 16, (236, 194, 58))
    t.rect(2, 0, 1, 16, (118, 22, 30))
    t.rect(13, 0, 1, 16, (118, 22, 30))
    for y in range(2, 16, 4):
        t.rect(5, y, 6, 1, (194, 54, 64))
    set_tile(11, t)

    # 12: HangarFloor (concrete tarmac with caution chevron)
    t = tfill((118, 124, 134))
    t.rect(0, 0, 16, 1, (138, 144, 154))
    t.rect(0, 15, 16, 1, (88, 94, 104))
    t.rect(2, 7, 12, 2, (98, 104, 114))
    set_tile(12, t)

    # 13: StoneFloor (Shadaloo dark fortress stone)
    t = tfill((74, 76, 92))
    t.rect(0, 0, 16, 1, (94, 96, 114))
    t.rect(0, 8, 16, 1, (54, 56, 70))
    t.rect(8, 0, 1, 8, (54, 56, 70))
    t.rect(4, 8, 1, 8, (54, 56, 70))
    t.rect(0, 15, 16, 1, (50, 52, 64))
    set_tile(13, t)

    # 14: DoorEntry (Walkable doorway with dark glowing interior + arrow hint!)
    t = tfill((42, 34, 48))
    t.rect(0, 0, 16, 2, (164, 126, 72))
    t.rect(0, 0, 2, 16, (132, 96, 54))
    t.rect(14, 0, 2, 16, (132, 96, 54))
    t.rect(3, 3, 10, 11, (22, 26, 42))
    t.rect(4, 12, 8, 3, (242, 198, 62))  # warm threshold mat
    t.rect(6, 13, 4, 1, (255, 236, 132))
    set_tile(14, t)

    # 15: ExitMat (Walkable interior exit carpet with downward gold chevron)
    t = tfill((184, 52, 52))
    t.rect(1, 1, 14, 14, (212, 68, 62))
    t.rect(2, 2, 12, 12, (168, 42, 46))
    t.rect(4, 5, 8, 2, (248, 214, 72))
    t.rect(6, 8, 4, 2, (248, 214, 72))
    t.rect(7, 10, 2, 2, (248, 214, 72))
    set_tile(15, t)

    # --- SOLID WALLS, BUILDINGS, WATER & PROPS (16..47) ---
    # 16: BrickWall (detailed shaded metro city brick facade)
    t = tfill((148, 68, 54))
    for y in range(0, 16, 4):
        t.rect(0, y, 16, 1, (194, 178, 164))
        t.rect(0, y + 1, 16, 1, (168, 82, 66))
        off = 0 if ((y // 4) % 2 == 0) else 4
        t.rect(off, y, 1, 4, (194, 178, 164))
        t.rect(off + 8, y, 1, 4, (194, 178, 164))
    set_tile(16, t)

    # 17: RoofBlue (sloped 16-bit slate building roof)
    t = tfill((52, 68, 104))
    for y in range(0, 16, 4):
        t.rect(0, y, 16, 1, (78, 98, 142))
        t.rect(0, y + 3, 16, 1, (34, 46, 74))
    t.rect(0, 0, 16, 2, (98, 122, 172))
    set_tile(17, t)

    # 18: RoofDojo (traditional Japanese curved tile roof)
    t = tfill((48, 62, 78))
    for y in range(0, 16, 4):
        t.rect(0, y, 16, 1, (76, 94, 114))
        t.rect(0, y + 3, 16, 1, (28, 38, 52))
        for x in range(0, 16, 4):
            t.rect(x, y, 1, 4, (32, 42, 58))
    t.rect(0, 14, 16, 2, (218, 198, 152))  # wood eave trim
    set_tile(18, t)

    # 19: DojoWall (shoji screen with dark cedar pillars)
    t = tfill((98, 62, 36))
    t.rect(2, 2, 12, 11, (238, 232, 214))
    t.rect(2, 2, 12, 1, (204, 196, 176))
    t.rect(7, 2, 2, 11, (118, 76, 44))
    t.rect(2, 7, 12, 1, (118, 76, 44))
    t.rect(0, 14, 16, 2, (74, 46, 26))
    set_tile(19, t)

    # 20: WindowWall (lit city office window on brick)
    t = tfill((148, 68, 54))
    for y in range(0, 16, 4):
        t.rect(0, y, 16, 1, (194, 178, 164))
    t.rect(2, 2, 12, 11, (44, 54, 74))
    t.rect(3, 3, 10, 9, (112, 198, 242))
    t.rect(4, 4, 4, 3, (192, 236, 255))
    t.rect(7, 3, 2, 9, (44, 54, 74))
    t.rect(3, 7, 10, 1, (44, 54, 74))
    t.rect(1, 13, 14, 2, (204, 198, 188))
    set_tile(20, t)

    # 21: NeonSign (arcade / street club glowing sign)
    t = tfill((68, 44, 68))
    t.rect(1, 2, 14, 12, (22, 28, 52))
    t.rect(2, 3, 12, 2, (255, 208, 56))
    t.rect(2, 7, 12, 2, (64, 234, 255))
    t.rect(3, 11, 10, 2, (255, 86, 124))
    set_tile(21, t)

    # 22: Tree (layered 16-bit JRPG tree with ground shadow)
    t = tfill((158, 164, 174))
    t.rect(2, 12, 12, 3, (96, 102, 112))  # shadow
    t.rect(6, 10, 4, 4, (112, 72, 42))    # trunk
    t.rect(2, 3, 12, 8, (34, 108, 48))    # dark foliage
    t.rect(3, 1, 10, 8, (54, 152, 66))    # mid foliage
    t.rect(4, 2, 6, 4, (96, 196, 92))     # highlight
    t.put(10, 5, (96, 196, 92))
    set_tile(22, t)

    # 23: StreetLamp
    t = tfill((158, 164, 174))
    t.rect(4, 13, 8, 2, (96, 102, 112))
    t.rect(5, 11, 6, 3, (64, 70, 84))
    t.rect(7, 4, 2, 8, (94, 102, 118))
    t.rect(4, 1, 8, 4, (255, 224, 96))
    t.rect(5, 2, 6, 2, (255, 248, 188))
    set_tile(23, t)

    # 24: Fence (iron railing)
    t = tfill((132, 138, 148))
    t.rect(0, 4, 16, 2, (68, 76, 92))
    t.rect(0, 10, 16, 2, (68, 76, 92))
    for x in (2, 7, 12):
        t.rect(x, 1, 2, 14, (192, 202, 218))
        t.put(x, 1, (236, 242, 250))
    set_tile(24, t)

    # 25: Crate (wooden cargo crate)
    t = tfill((108, 70, 36))
    t.rect(1, 1, 14, 14, (168, 116, 62))
    t.rect(2, 2, 12, 1, (198, 146, 84))
    for i in range(2, 14):
        t.put(i, i, (118, 78, 38))
        t.put(15 - i, i, (118, 78, 38))
    set_tile(25, t)

    # 26: Water (harbor ocean water with wave glints)
    t = tfill((36, 96, 168))
    t.rect(2, 3, 5, 1, (98, 178, 238))
    t.rect(9, 8, 5, 1, (98, 178, 238))
    t.rect(3, 13, 6, 1, (76, 152, 216))
    t.rect(1, 4, 4, 1, (26, 74, 138))
    t.rect(10, 9, 4, 1, (26, 74, 138))
    set_tile(26, t)

    # 27: MetalWall (Air Force hangar steel wall)
    t = tfill((108, 118, 132))
    for x in range(0, 16, 4):
        t.rect(x, 0, 1, 16, (136, 146, 162))
        t.rect(x + 3, 0, 1, 16, (76, 84, 98))
    t.rect(0, 13, 16, 3, (236, 188, 46))
    for x in range(0, 16, 4):
        t.rect(x, 13, 2, 3, (36, 40, 48))
    set_tile(27, t)

    # 28: ShadalooWall (dark obsidian fortress wall + gold trim)
    t = tfill((52, 46, 68))
    for y in range(0, 16, 4):
        t.rect(0, y, 16, 1, (74, 66, 94))
        t.rect(0, y + 3, 16, 1, (34, 30, 46))
    t.rect(0, 13, 16, 2, (186, 42, 52))
    t.rect(0, 15, 16, 1, (226, 184, 58))
    set_tile(28, t)

    # 29: ShadalooBanner (wall with iconic red/gold Shadaloo banner)
    t = tfill((52, 46, 68))
    t.rect(3, 1, 10, 13, (186, 34, 44))
    t.rect(4, 2, 8, 11, (216, 46, 54))
    t.rect(5, 4, 6, 4, (244, 206, 66))  # winged emblem
    t.rect(7, 8, 2, 3, (244, 206, 66))
    t.rect(2, 1, 12, 1, (226, 184, 58))
    set_tile(29, t)

    # 30: DojoScroll (interior wall with calligraphy scroll)
    t = tfill((98, 62, 36))
    t.rect(1, 1, 14, 14, (224, 214, 192))
    t.rect(4, 2, 8, 11, (246, 240, 224))
    t.rect(3, 2, 10, 1, (164, 52, 44))
    t.rect(3, 12, 10, 1, (164, 52, 44))
    t.rect(7, 4, 2, 7, (32, 28, 34))
    t.rect(6, 6, 4, 1, (32, 28, 34))
    t.rect(6, 9, 4, 1, (32, 28, 34))
    set_tile(30, t)

    # 31: ComputerDesk (ICPO office workstation)
    t = tfill((166, 178, 196))
    t.rect(1, 5, 14, 9, (124, 88, 56))
    t.rect(2, 6, 12, 7, (152, 112, 74))
    t.rect(4, 2, 8, 6, (44, 50, 66))
    t.rect(5, 3, 6, 4, (84, 228, 196))  # glowing cyan monitor
    t.rect(5, 9, 6, 2, (206, 212, 222))  # keyboard
    set_tile(31, t)

    # 32: PunchingBag / Training Prop
    t = tfill((164, 112, 62))
    t.rect(4, 12, 8, 3, (96, 64, 34))
    t.rect(7, 0, 2, 3, (176, 184, 196))
    t.rect(5, 3, 6, 10, (192, 46, 48))
    t.rect(6, 4, 2, 8, (226, 78, 74))
    t.rect(5, 10, 6, 2, (42, 44, 52))
    set_tile(32, t)

    # 33: ThroneChair (M. Bison's Psycho Throne)
    t = tfill((74, 76, 92))
    t.rect(2, 1, 12, 13, (226, 184, 58))
    t.rect(4, 3, 8, 10, (172, 32, 46))
    t.rect(5, 4, 6, 5, (206, 48, 58))
    t.rect(1, 8, 3, 6, (226, 184, 58))
    t.rect(12, 8, 3, 6, (226, 184, 58))
    set_tile(33, t)

    # 34: CarLeft (parked Metro City car - left half)
    t = tfill((52, 56, 68))
    t.rect(1, 4, 15, 9, (196, 48, 52))
    t.rect(4, 5, 12, 4, (132, 206, 246))  # windshield
    t.rect(1, 6, 2, 3, (255, 232, 112))   # headlight
    t.rect(3, 12, 4, 3, (26, 28, 34))     # wheel
    set_tile(34, t)

    # 35: CarRight (parked Metro City car - right half)
    t = tfill((52, 56, 68))
    t.rect(0, 4, 15, 9, (196, 48, 52))
    t.rect(0, 5, 10, 4, (132, 206, 246))
    t.rect(13, 6, 2, 3, (255, 76, 68))    # taillight
    t.rect(9, 12, 4, 3, (26, 28, 34))     # wheel
    set_tile(35, t)

    # 36: PottedPlant (interior decor)
    t = tfill((166, 178, 196))
    t.rect(5, 10, 6, 5, (168, 86, 52))
    t.rect(4, 9, 8, 2, (194, 104, 64))
    t.rect(3, 3, 10, 6, (44, 138, 62))
    t.rect(5, 2, 6, 4, (86, 188, 92))
    set_tile(36, t)

    # 37: PsychoOrb (Shadaloo glowing energy console)
    t = tfill((74, 76, 92))
    t.rect(3, 10, 10, 5, (48, 52, 68))
    t.rect(4, 2, 8, 8, (132, 54, 212))
    t.rect(5, 3, 6, 6, (186, 102, 255))
    t.rect(6, 4, 3, 3, (238, 206, 255))
    set_tile(37, t)

    sheet.save_png("/home/andre-ste/Street-Fighter2-PSP/assets/world/world_tileset.png")
    print("Generated assets/world/world_tileset.png (256x128)")


# =============================================================================
# PART 2: 16-BIT JRPG CHIBI CHARACTER SPRITESHEET (192x384, 16x24 per frame)
# Matches user reference: 1px dark outline, 3-tone hair, 2px expressive eyes,
# shaded outfit + belt, 4 directions x 3 frames (step_l, idle, step_r).
# =============================================================================
OUTLINE = (24, 20, 32, 255)
SHADOW = (20, 22, 34, 140)


def draw_jrpg_sprite_frame(
    direction,  # 0=Down, 1=Up, 2=Left, 3=Right
    step_idx,   # 0=StepL, 1=Idle, 2=StepR
    cloth,
    trim,
    skin,
    hair,
    eye_col=(42, 92, 168),
    style_tag="default",
):
    if direction == 3:
        # Mirror Left cleanly for Right
        left_img = draw_jrpg_sprite_frame(2, step_idx, cloth, trim, skin, hair, eye_col, style_tag)
        out = RGBA(16, 24)
        out.blit(left_img, 0, 0, flip_x=True)
        return out

    im = RGBA(16, 24)
    c_hi = shade(cloth, 1.18)
    c_mid = shade(cloth, 1.0)
    c_lo = shade(cloth, 0.72)
    t_mid = shade(trim, 1.0)
    t_lo = shade(trim, 0.72)
    s_hi = shade(skin, 1.05)
    s_mid = shade(skin, 1.0)
    s_lo = shade(skin, 0.80)
    h_hi = shade(hair, 1.32)
    h_mid = shade(hair, 1.0)
    h_lo = shade(hair, 0.68)
    boot_c = (56, 46, 52, 255)
    boot_hi = (88, 74, 82, 255)

    bob = -1 if (step_idx != 1) else 0

    # Soft elliptical ground shadow
    im.rect(4, 21, 8, 2, SHADOW)
    im.rect(3, 22, 10, 1, SHADOW)

    if direction in (0, 1):  # DOWN or UP
        # Legs / Boots
        l_off = -1 if step_idx == 0 else (1 if step_idx == 2 else 0)
        r_off = -l_off
        # Left boot
        im.rect(4, 18 + l_off, 3, 4, OUTLINE)
        im.rect(5, 18 + l_off, 2, 3, boot_c)
        im.put(5, 19 + l_off, boot_hi)
        # Right boot
        im.rect(9, 18 + r_off, 3, 4, OUTLINE)
        im.rect(9, 18 + r_off, 2, 3, boot_c)
        im.put(10, 19 + r_off, boot_hi)

        # Torso (y=12..18)
        im.rect(3, 12 + bob, 10, 7, OUTLINE)
        im.rect(4, 13 + bob, 8, 5, c_mid)
        im.rect(5, 13 + bob, 6, 2, c_hi)
        im.rect(4, 17 + bob, 8, 1, c_lo)
        # V-neck / collar & Belt/Trim
        if direction == 0:
            im.rect(7, 13 + bob, 2, 2, s_lo if style_tag in ("ryu", "ken", "sagat", "zangief", "dhalsim", "honda") else t_mid)
        im.rect(4, 16 + bob, 8, 1, t_mid)
        im.rect(7, 16 + bob, 2, 2, t_lo)
        # M. Bison cape / shoulder pads
        if style_tag == "bison":
            im.rect(3, 12 + bob, 2, 2, (218, 224, 236, 255))
            im.rect(11, 12 + bob, 2, 2, (218, 224, 236, 255))
            if direction == 1:
                im.rect(4, 14 + bob, 8, 5, (158, 26, 38, 255))

        # Arms swinging
        al_y = 13 + bob + (1 if step_idx == 0 else (-1 if step_idx == 2 else 0))
        ar_y = 13 + bob + (-1 if step_idx == 0 else (1 if step_idx == 2 else 0))
        im.rect(2, al_y, 2, 5, OUTLINE)
        im.put(2, al_y + 1, c_lo)
        im.put(2, al_y + 3, (212, 42, 46, 255) if style_tag == "balrog" else s_mid)
        im.rect(12, ar_y, 2, 5, OUTLINE)
        im.put(13, ar_y + 1, c_lo)
        im.put(13, ar_y + 3, (212, 42, 46, 255) if style_tag == "balrog" else s_mid)

        # Head outline (rounded chibi silhouette, y=2..12)
        im.rect(5, 2 + bob, 6, 1, OUTLINE)
        im.rect(4, 3 + bob, 8, 1, OUTLINE)
        im.rect(3, 4 + bob, 10, 7, OUTLINE)
        im.rect(4, 11 + bob, 8, 1, OUTLINE)
        im.rect(5, 12 + bob, 6, 1, OUTLINE)

        if direction == 0:  # FACE FORWARD
            # Face skin (rounded chin)
            im.rect(4, 6 + bob, 8, 5, s_mid)
            im.rect(5, 11 + bob, 6, 1, s_lo)  # rounded chin shadow
            im.rect(5, 6 + bob, 6, 1, s_lo)  # bang shadow
            # Vega white mask
            if style_tag == "vega":
                im.rect(4, 7 + bob, 8, 4, (238, 240, 246, 255))
                im.rect(5, 10 + bob, 6, 1, (192, 198, 212, 255))
            # Expressive 2px tall JRPG eyes!
            im.rect(5, 8 + bob, 2, 2, (24, 22, 34, 255))
            im.put(5, 8 + bob, (250, 252, 255, 255))
            im.put(6, 9 + bob, eye_col)
            if style_tag == "sagat":
                im.rect(9, 8 + bob, 2, 2, (36, 32, 42, 255))
                im.rect(4, 7 + bob, 8, 1, (36, 32, 42, 255))
            else:
                im.rect(9, 8 + bob, 2, 2, (24, 22, 34, 255))
                im.put(9, 8 + bob, (250, 252, 255, 255))
                im.put(10, 9 + bob, eye_col)
            if style_tag == "honda":
                im.put(4, 9 + bob, (226, 48, 48, 255))
                im.put(11, 9 + bob, (226, 48, 48, 255))
            elif style_tag == "zangief":
                im.rect(5, 10 + bob, 6, 2, h_lo)

            # Hair / Headgear (rounded top + layered bangs)
            if style_tag in ("dhalsim", "sagat"):
                im.rect(5, 3 + bob, 6, 1, s_hi)
                im.rect(4, 4 + bob, 8, 3, s_hi)
                if style_tag == "dhalsim":
                    im.rect(6, 4 + bob, 1, 2, (218, 44, 42, 255))
                    im.rect(9, 4 + bob, 1, 2, (218, 44, 42, 255))
            elif style_tag == "bison":
                im.rect(4, 2 + bob, 8, 4, OUTLINE)
                im.rect(5, 3 + bob, 6, 3, (192, 34, 46, 255))
                im.rect(4, 4 + bob, 8, 2, (192, 34, 46, 255))
                im.rect(7, 3 + bob, 2, 2, (246, 212, 68, 255))
                im.rect(4, 6 + bob, 8, 1, (36, 34, 44, 255))
            elif style_tag == "guile":
                im.rect(3, 1 + bob, 10, 6, OUTLINE)
                im.rect(4, 2 + bob, 8, 4, h_mid)
                im.rect(4, 2 + bob, 8, 2, h_hi)
            else:
                im.rect(5, 3 + bob, 6, 1, h_mid)
                im.rect(4, 4 + bob, 8, 3, h_mid)
                im.rect(5, 4 + bob, 6, 1, h_hi)
                im.put(4, 6 + bob, h_lo); im.put(7, 6 + bob, h_lo); im.put(8, 6 + bob, h_lo); im.put(11, 6 + bob, h_lo)
                im.rect(3, 6 + bob, 1, 4, h_lo)
                im.rect(12, 6 + bob, 1, 4, h_lo)
                if style_tag == "chunli":
                    im.rect(1, 3 + bob, 3, 4, OUTLINE)
                    im.rect(2, 4 + bob, 2, 2, (244, 246, 252, 255))
                    im.rect(12, 3 + bob, 3, 4, OUTLINE)
                    im.rect(12, 4 + bob, 2, 2, (244, 246, 252, 255))
                elif style_tag == "ryu" or style_tag == "default":
                    im.rect(4, 5 + bob, 8, 1, t_mid)
                elif style_tag == "ken":
                    im.rect(3, 6 + bob, 1, 6, h_mid)
                    im.rect(12, 6 + bob, 1, 6, h_mid)
                elif style_tag == "blanka":
                    im.rect(2, 3 + bob, 2, 6, h_mid)
                    im.rect(12, 3 + bob, 2, 6, h_mid)
        else:  # FACING UP (back of head)
            if style_tag in ("dhalsim", "sagat"):
                im.rect(5, 3 + bob, 6, 1, s_hi)
                im.rect(4, 4 + bob, 8, 7, s_mid)
                im.rect(5, 11 + bob, 6, 1, s_lo)
            elif style_tag == "bison":
                im.rect(5, 3 + bob, 6, 1, (192, 34, 46, 255))
                im.rect(4, 4 + bob, 8, 3, (192, 34, 46, 255))
                im.rect(4, 7 + bob, 8, 4, h_lo)
                im.rect(5, 11 + bob, 6, 1, h_lo)
            else:
                im.rect(5, 3 + bob, 6, 1, h_mid)
                im.rect(4, 4 + bob, 8, 7, h_mid)
                im.rect(5, 4 + bob, 6, 2, h_hi)
                im.rect(5, 10 + bob, 6, 2, h_lo)
                if style_tag == "ryu" or style_tag == "default":
                    im.rect(4, 5 + bob, 8, 1, t_mid)
                    im.rect(7, 6 + bob, 2, 3, t_mid)
                elif style_tag == "chunli":
                    im.rect(1, 3 + bob, 3, 4, OUTLINE)
                    im.rect(2, 4 + bob, 2, 2, (244, 246, 252, 255))
                    im.rect(12, 3 + bob, 3, 4, OUTLINE)
                    im.rect(12, 4 + bob, 2, 2, (244, 246, 252, 255))

    else:  # FACING LEFT (side profile, rounded head!)
        stride = -2 if step_idx == 0 else (2 if step_idx == 2 else 0)
        im.rect(7 - stride // 2, 18, 4, 4, OUTLINE)
        im.rect(8 - stride // 2, 19, 2, 2, boot_c)
        im.rect(5 + stride // 2, 18, 4, 4, OUTLINE)
        im.rect(6 + stride // 2, 19, 2, 2, boot_hi)

        im.rect(4, 12 + bob, 8, 7, OUTLINE)
        im.rect(5, 13 + bob, 6, 5, c_mid)
        im.rect(5, 13 + bob, 3, 3, c_hi)
        im.rect(5, 16 + bob, 6, 1, t_mid)
        arm_x = 6 + (1 if step_idx == 0 else (-1 if step_idx == 2 else 0))
        im.rect(arm_x, 13 + bob, 3, 5, OUTLINE)
        im.rect(arm_x + 1, 14 + bob, 1, 2, c_lo)
        im.put(arm_x + 1, 16 + bob, (212, 42, 46, 255) if style_tag == "balrog" else s_mid)

        # Rounded head profile
        im.rect(5, 2 + bob, 6, 1, OUTLINE)
        im.rect(4, 3 + bob, 8, 1, OUTLINE)
        im.rect(3, 4 + bob, 10, 7, OUTLINE)
        im.rect(4, 11 + bob, 8, 1, OUTLINE)
        im.rect(5, 12 + bob, 6, 1, OUTLINE)

        im.rect(4, 6 + bob, 5, 5, s_mid)
        im.rect(5, 11 + bob, 4, 1, s_lo)
        im.rect(5, 8 + bob, 2, 2, (24, 22, 34, 255))
        im.put(5, 8 + bob, (250, 252, 255, 255))
        im.put(6, 9 + bob, eye_col)

        if style_tag in ("dhalsim", "sagat"):
            im.rect(5, 3 + bob, 6, 1, s_hi)
            im.rect(4, 4 + bob, 8, 3, s_hi)
            im.rect(9, 6 + bob, 3, 5, s_mid)
        elif style_tag == "bison":
            im.rect(4, 3 + bob, 8, 3, (192, 34, 46, 255))
            im.rect(3, 6 + bob, 5, 1, (36, 34, 44, 255))
            im.rect(9, 6 + bob, 3, 5, h_lo)
        else:
            im.rect(5, 3 + bob, 6, 1, h_mid)
            im.rect(4, 4 + bob, 8, 3, h_mid)
            im.rect(5, 4 + bob, 5, 1, h_hi)
            im.rect(8, 6 + bob, 4, 5, h_mid)
            im.rect(9, 9 + bob, 3, 2, h_lo)
            if style_tag == "ryu" or style_tag == "default":
                im.rect(4, 5 + bob, 8, 1, t_mid)
                im.rect(12, 5 + bob, 2, 2, t_mid)
            elif style_tag == "chunli":
                im.rect(9, 3 + bob, 4, 4, OUTLINE)
                im.rect(10, 4 + bob, 2, 2, (244, 246, 252, 255))

    return im


def build_chars_sheet():
    # 16 rows x 12 frames (4 dirs x 3 walk frames) of 16x24 = 192x384 RGBA
    chars = [
        # 0..11: The 12 SF2 Turbo Masters
        ("ryu",     (236, 240, 248), (220,  44,  48), (238, 192, 152), ( 44,  34,  30), ( 48,  66, 128)),
        ("ken",     (224,  46,  52), (242, 202,  56), (242, 198, 158), (236, 196,  64), ( 46, 108, 186)),
        ("chunli",  ( 48, 118, 224), (246, 212,  68), (244, 202, 168), ( 46,  34,  32), ( 68,  48,  42)),
        ("guile",   ( 74, 138,  72), (236, 198,  64), (242, 196, 154), (242, 214,  76), ( 48, 122, 188)),
        ("honda",   ( 64, 132, 212), (226,  58,  52), (236, 188, 148), ( 32,  30,  38), ( 44,  42,  52)),
        ("blanka",  (196, 138,  62), (236, 118,  38), ( 88, 196,  74), (226,  92,  34), (226,  52,  42)),
        ("zangief", (212,  46,  44), (244, 198,  56), (236, 182, 142), ( 68,  44,  32), ( 48,  98, 168)),
        ("dhalsim", (236, 168,  52), (220,  54,  46), (168, 112,  76), ( 44,  34,  30), ( 44,  34,  30)),
        ("balrog",  ( 52,  94, 192), (232, 236, 246), (132,  86,  56), ( 28,  26,  34), ( 44,  36,  34)),
        ("vega",    (168,  62, 164), (244, 212,  74), (242, 202, 168), (236, 198,  72), ( 56, 132, 196)),
        ("sagat",   ( 54,  84, 188), (236,  56,  52), (206, 154, 112), ( 44,  34,  30), ( 44,  34,  30)),
        ("bison",   (186,  34,  46), (218, 224, 236), (236, 190, 154), ( 38,  34,  44), (238, 242, 255)),
        # 12..15: 4 Street Challengers
        ("default", (198, 206, 224), ( 72, 132, 214), (238, 192, 154), ( 62,  44,  34), ( 48,  98, 168)),
        ("default", (142, 104,  68), (218,  92,  52), (216, 164, 122), ( 42,  34,  32), ( 56,  86, 132)),
        ("default", (184,  62,  68), (236, 198,  64), (232, 182, 142), (186,  56,  48), ( 44,  88, 156)),
        ("bison",   ( 58,  66,  96), (206,  44,  52), (222, 174, 134), ( 34,  34,  42), (218,  52,  52)),
    ]

    sheet = RGBA(192, 384, (0, 0, 0, 0))
    for row_idx, (tag, cloth, trim, skin, hair, eye) in enumerate(chars):
        for d in range(4):
            for s in range(3):
                frame = draw_jrpg_sprite_frame(d, s, cloth, trim, skin, hair, eye, tag)
                col = d * 3 + s
                sheet.blit(frame, col * 16, row_idx * 24)

    sheet.save_png("/home/andre-ste/Street-Fighter2-PSP/assets/world/world_chars.png")
    print("Generated assets/world/world_chars.png (192x384)")


if __name__ == "__main__":
    build_tileset()
    build_chars_sheet()
