#!/usr/bin/env python3
"""
Procedural Pixel-Art Sprite & PBR Normal-Map Texture Generator for Chronicles 2DHD.
Generates crisp, shaded medieval-fantasy 16-bit/32-bit spritesheets and tileable
Diffuse + Normal maps ready for Unreal Engine 5 Paper2D & Lumen HD-2D rendering.
"""

import math
import os
import random
from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
ART_DIR = ROOT / "Content" / "Art"
SPRITES_CHAR = ART_DIR / "Sprites" / "Characters"
SPRITES_NPC = ART_DIR / "Sprites" / "NPCs"
SPRITES_ENEMY = ART_DIR / "Sprites" / "Enemies"
SPRITES_PROP = ART_DIR / "Sprites" / "Props"
TEXTURES_DIR = ART_DIR / "Textures"

for d in (SPRITES_CHAR, SPRITES_NPC, SPRITES_ENEMY, SPRITES_PROP, TEXTURES_DIR):
    d.mkdir(parents=True, exist_ok=True)


def clamp(v, lo=0, hi=255):
    return max(lo, min(hi, int(v)))


def px(img, x, y, color):
    if 0 <= x < img.width and 0 <= y < img.height:
        img.putpixel((int(x), int(y)), color)


def rect(img, x0, y0, x1, y1, color):
    for y in range(int(y0), int(y1) + 1):
        for x in range(int(x0), int(x1) + 1):
            px(img, x, y, color)


def add_outline(img, outline_color=(24, 18, 22, 255)):
    """Adds a crisp 1px dark outline around opaque pixels for signature HD-2D readability."""
    w, h = img.size
    src = img.load()
    out = img.copy()
    dst = out.load()
    for y in range(h):
        for x in range(w):
            if src[x, y][3] == 0:
                for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1)):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < w and 0 <= ny < h and src[nx, ny][3] > 200:
                        dst[x, y] = outline_color
                        break
    return out


def draw_humanoid_frame(
    direction: str,
    step: int,
    palette: dict,
    has_sword: bool = False,
    has_staff: bool = False,
    has_bow: bool = False,
    has_beard: bool = False,
    hood: bool = False,
) -> Image.Image:
    """Draws a 32x48 medieval RPG sprite with shaded pixel lighting and animated stride."""
    img = Image.new("RGBA", (32, 48), (0, 0, 0, 0))

    # Subtle vertical walk bob
    bob = -1 if step in (1, 3) else 0
    stride_l = -2 if step == 1 else (2 if step == 3 else 0)
    stride_r = -stride_l

    skin = palette["skin"]
    skin_sh = palette["skin_sh"]
    hair = palette["hair"]
    hair_hi = palette["hair_hi"]
    tunic = palette["tunic"]
    tunic_sh = palette["tunic_sh"]
    tunic_hi = palette["tunic_hi"]
    cloak = palette["cloak"]
    cloak_sh = palette["cloak_sh"]
    trim = palette["trim"]
    boot = palette["boot"]
    eye = (28, 24, 34, 255)

    # Soft ground contact shadow (semi-transparent)
    for x in range(9, 23):
        px(img, x, 45, (15, 12, 18, 95))
    for x in range(11, 21):
        px(img, x, 46, (15, 12, 18, 70))

    # Boots / Legs
    if direction == "side":
        rect(img, 12 + stride_l // 2, 36 + bob, 15 + stride_l // 2, 43, boot)
        rect(img, 16 + stride_r // 2, 36 + bob, 19 + stride_r // 2, 43, boot)
    else:
        rect(img, 11, 36 + bob + max(0, stride_l // 2), 14, 43 + min(0, stride_l // 2), boot)
        rect(img, 17, 36 + bob + max(0, stride_r // 2), 20, 43 + min(0, stride_r // 2), boot)
        # Knee highlight
        rect(img, 12, 37 + bob, 13, 38 + bob, tunic_sh)
        rect(img, 18, 37 + bob, 19, 38 + bob, tunic_sh)

    # Cloak back layer
    cloak_sway = -1 if step == 1 else (1 if step == 3 else 0)
    if direction == "down":
        rect(img, 9, 20 + bob, 22, 36 + bob, cloak_sh)
        rect(img, 10 + cloak_sway, 22 + bob, 21 + cloak_sway, 35 + bob, cloak)
    elif direction == "up":
        rect(img, 9, 19 + bob, 22, 37 + bob, cloak)
        rect(img, 10, 20 + bob, 21, 36 + bob, cloak)
        rect(img, 19, 21 + bob, 22, 36 + bob, cloak_sh)
        rect(img, 10, 35 + bob, 21, 36 + bob, trim)
    else:  # side
        rect(img, 8 + cloak_sway, 20 + bob, 15, 36 + bob, cloak)
        rect(img, 8 + cloak_sway, 22 + bob, 11 + cloak_sway, 36 + bob, cloak_sh)

    # Torso / Armor / Robe
    if direction != "up":
        tx0, tx1 = (11, 20) if direction == "down" else (12, 20)
        rect(img, tx0, 20 + bob, tx1, 35 + bob, tunic)
        rect(img, tx0, 20 + bob, tx0 + 2, 34 + bob, tunic_hi)
        rect(img, tx1 - 2, 21 + bob, tx1, 35 + bob, tunic_sh)
        # Belt + golden buckle
        rect(img, tx0, 29 + bob, tx1, 31 + bob, boot)
        rect(img, 15, 29 + bob, 16, 31 + bob, trim)
        # Shoulder pauldrons
        rect(img, tx0 - 1, 20 + bob, tx0 + 1, 23 + bob, trim)
        rect(img, tx1 - 1, 20 + bob, tx1 + 1, 23 + bob, trim)
    else:
        # Back shoulders
        rect(img, 10, 20 + bob, 21, 22 + bob, trim)

    # Arms
    if direction == "down":
        rect(img, 9, 22 + bob, 10, 31 + bob + (stride_r // 2), tunic_sh)
        px(img, 9, 32 + bob + (stride_r // 2), skin)
        rect(img, 21, 22 + bob, 22, 31 + bob + (stride_l // 2), tunic)
        px(img, 22, 32 + bob + (stride_l // 2), skin)
    elif direction == "side":
        rect(img, 15 + stride_r // 2, 23 + bob, 17 + stride_r // 2, 31 + bob, tunic_hi)
        rect(img, 16 + stride_r // 2, 31 + bob, 17 + stride_r // 2, 32 + bob, skin)

    # Head
    hx0, hx1 = (11, 20) if direction != "side" else (12, 20)
    rect(img, hx0, 9 + bob, hx1, 19 + bob, skin)
    rect(img, hx1 - 2, 11 + bob, hx1, 19 + bob, skin_sh)

    # Face features
    if direction == "down":
        rect(img, 13, 14 + bob, 13, 16 + bob, eye)
        rect(img, 18, 14 + bob, 18, 16 + bob, eye)
        if has_beard:
            rect(img, 12, 17 + bob, 19, 22 + bob, (235, 232, 226, 255))
            rect(img, 14, 21 + bob, 17, 23 + bob, (205, 200, 194, 255))
    elif direction == "side":
        rect(img, 18, 14 + bob, 18, 16 + bob, eye)
        if has_beard:
            rect(img, 17, 17 + bob, 21, 21 + bob, (235, 232, 226, 255))

    # Hair or Hood
    if hood:
        rect(img, hx0 - 1, 7 + bob, hx1 + 1, 12 + bob, cloak)
        rect(img, hx0 - 1, 10 + bob, hx0, 19 + bob, cloak_sh)
        if direction != "side":
            rect(img, hx1, 10 + bob, hx1 + 1, 19 + bob, cloak_sh)
        rect(img, hx0, 7 + bob, hx1, 8 + bob, trim)
    else:
        rect(img, hx0 - 1, 7 + bob, hx1 + 1, 12 + bob, hair)
        rect(img, hx0, 8 + bob, hx0 + 4, 10 + bob, hair_hi)
        if direction == "up":
            rect(img, hx0 - 1, 10 + bob, hx1 + 1, 19 + bob, hair)
            rect(img, hx0 + 1, 10 + bob, hx0 + 5, 13 + bob, hair_hi)
        elif direction == "side":
            rect(img, hx0 - 2, 10 + bob, hx0 + 2, 17 + bob, hair)
        else:
            rect(img, hx0 - 1, 11 + bob, hx0, 15 + bob, hair)
            rect(img, hx1, 11 + bob, hx1 + 1, 15 + bob, hair)

    # Weapons / Accessories
    if has_sword:
        blade = (218, 228, 240, 255)
        blade_sh = (140, 156, 178, 255)
        if direction == "down":
            rect(img, 23, 18 + bob, 24, 31 + bob, blade)
            px(img, 24, 19 + bob, blade_sh)
            rect(img, 22, 31 + bob, 25, 32 + bob, trim)
            rect(img, 23, 33 + bob, 24, 35 + bob, boot)
        elif direction == "side":
            rect(img, 21, 22 + bob, 26, 23 + bob, blade)
            rect(img, 20, 21 + bob, 20, 24 + bob, trim)
        else:  # up — sword sheath across cloak
            rect(img, 12, 23 + bob, 19, 25 + bob, trim)
            rect(img, 14, 21 + bob, 16, 22 + bob, blade)

    if has_staff:
        wood = (132, 86, 46, 255)
        gem = (255, 220, 92, 255)
        rect(img, 23, 13 + bob, 24, 41 + bob, wood)
        rect(img, 22, 10 + bob, 25, 13 + bob, trim)
        rect(img, 23, 11 + bob, 24, 12 + bob, gem)

    if has_bow:
        wood = (146, 94, 48, 255)
        string = (224, 216, 195, 255)
        rect(img, 23, 16 + bob, 24, 34 + bob, wood)
        rect(img, 22, 18 + bob, 22, 32 + bob, string)

    return add_outline(img)


def make_strip(frames):
    w, h = frames[0].size
    sheet = Image.new("RGBA", (w * len(frames), h), (0, 0, 0, 0))
    for i, frame in enumerate(frames):
        sheet.paste(frame, (i * w, 0))
    return sheet


def generate_characters_and_npcs():
    # Aelric — Knight of Valdor (Silver armor + Crimson cloak + Golden trim)
    aelric_pal = {
        "skin": (244, 204, 174, 255),
        "skin_sh": (208, 160, 130, 255),
        "hair": (78, 52, 36, 255),
        "hair_hi": (124, 86, 58, 255),
        "tunic": (176, 190, 208, 255),
        "tunic_hi": (224, 234, 246, 255),
        "tunic_sh": (108, 122, 146, 255),
        "cloak": (178, 42, 48, 255),
        "cloak_sh": (118, 24, 34, 255),
        "trim": (232, 188, 72, 255),
        "boot": (74, 48, 36, 255),
    }
    for d, fname in (("down", "T_Hero_Aelric_WalkDown.png"), ("up", "T_Hero_Aelric_WalkUp.png"), ("side", "T_Hero_Aelric_WalkSide.png")):
        frames = [draw_humanoid_frame(d, s, aelric_pal, has_sword=True) for s in range(4)]
        make_strip(frames).save(SPRITES_CHAR / fname)

    # Lyra — Solar Cleric
    lyra_pal = {
        "skin": (248, 214, 188, 255),
        "skin_sh": (214, 172, 146, 255),
        "hair": (228, 188, 96, 255),
        "hair_hi": (252, 232, 156, 255),
        "tunic": (236, 232, 218, 255),
        "tunic_hi": (254, 252, 246, 255),
        "tunic_sh": (178, 170, 158, 255),
        "cloak": (54, 118, 176, 255),
        "cloak_sh": (34, 76, 122, 255),
        "trim": (244, 198, 74, 255),
        "boot": (104, 72, 48, 255),
    }
    make_strip([draw_humanoid_frame("down", s, lyra_pal, has_staff=True) for s in (0, 1)]).save(SPRITES_CHAR / "T_Hero_Lyra_Idle.png")

    # Kael — Emerald Ranger
    kael_pal = {
        "skin": (236, 192, 160, 255),
        "skin_sh": (196, 148, 118, 255),
        "hair": (52, 40, 36, 255),
        "hair_hi": (92, 74, 66, 255),
        "tunic": (64, 126, 76, 255),
        "tunic_hi": (102, 168, 108, 255),
        "tunic_sh": (38, 82, 48, 255),
        "cloak": (42, 92, 58, 255),
        "cloak_sh": (24, 58, 38, 255),
        "trim": (198, 156, 86, 255),
        "boot": (78, 52, 34, 255),
    }
    make_strip([draw_humanoid_frame("down", s, kael_pal, has_bow=True, hood=True) for s in (0, 1)]).save(SPRITES_CHAR / "T_Hero_Kael_Idle.png")

    # NPCs: Village Elder, Blacksmith, Sanctuary Cleric
    elder_pal = {
        "skin": (238, 200, 172, 255),
        "skin_sh": (198, 158, 134, 255),
        "hair": (224, 222, 218, 255),
        "hair_hi": (250, 250, 246, 255),
        "tunic": (58, 78, 128, 255),
        "tunic_hi": (94, 118, 172, 255),
        "tunic_sh": (36, 48, 84, 255),
        "cloak": (92, 52, 114, 255),
        "cloak_sh": (58, 32, 76, 255),
        "trim": (238, 192, 76, 255),
        "boot": (68, 48, 34, 255),
    }
    make_strip([draw_humanoid_frame("down", s, elder_pal, has_staff=True, has_beard=True) for s in (0, 1)]).save(SPRITES_NPC / "T_NPC_Elder.png")

    smith_pal = {
        "skin": (224, 174, 140, 255),
        "skin_sh": (182, 132, 102, 255),
        "hair": (98, 58, 34, 255),
        "hair_hi": (146, 92, 54, 255),
        "tunic": (122, 76, 46, 255),
        "tunic_hi": (162, 108, 68, 255),
        "tunic_sh": (78, 46, 28, 255),
        "cloak": (78, 72, 70, 255),
        "cloak_sh": (48, 44, 44, 255),
        "trim": (188, 162, 116, 255),
        "boot": (52, 36, 28, 255),
    }
    make_strip([draw_humanoid_frame("down", s, smith_pal, has_beard=True) for s in (0, 1)]).save(SPRITES_NPC / "T_NPC_Blacksmith.png")

    cleric_pal = dict(lyra_pal)
    cleric_pal["cloak"] = (220, 172, 62, 255)
    cleric_pal["cloak_sh"] = (158, 114, 34, 255)
    make_strip([draw_humanoid_frame("down", s, cleric_pal, has_staff=True, hood=True) for s in (0, 1)]).save(SPRITES_NPC / "T_NPC_Cleric.png")


def generate_enemies():
    # 1. Emerald Slime (32x32, 2 frames)
    slime_frames = []
    for f in range(2):
        img = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
        squish = 2 if f == 1 else 0
        for y in range(10 + squish, 28):
            for x in range(5 - squish // 2, 27 + squish // 2):
                dx = (x - 16) / (11.0 + squish)
                dy = (y - (22 + squish // 2)) / (10.0 - squish * 0.5)
                if dx * dx + dy * dy <= 1.0:
                    c = (54, 186, 112, 255)
                    if dy > 0.35:
                        c = (28, 128, 78, 255)
                    elif dx < -0.25 and dy < -0.15:
                        c = (142, 242, 174, 255)
                    px(img, x, y, c)
        # Eyes & shine
        rect(img, 11, 18 + squish, 12, 20 + squish, (20, 28, 24, 255))
        rect(img, 19, 18 + squish, 20, 20 + squish, (20, 28, 24, 255))
        px(img, 10, 14 + squish, (226, 255, 236, 255))
        px(img, 11, 14 + squish, (226, 255, 236, 255))
        slime_frames.append(add_outline(img))
    make_strip(slime_frames).save(SPRITES_ENEMY / "T_Enemy_Slime.png")

    # 2. Forest Goblin (32x40, 2 frames)
    gob_frames = []
    for f in range(2):
        img = Image.new("RGBA", (32, 40), (0, 0, 0, 0))
        bob = -1 if f == 1 else 0
        g_skin = (104, 158, 72, 255)
        g_sh = (64, 108, 44, 255)
        rag = (118, 72, 44, 255)
        rag_sh = (78, 44, 26, 255)
        # Ears
        rect(img, 6, 11 + bob, 10, 13 + bob, g_skin)
        rect(img, 21, 11 + bob, 25, 13 + bob, g_skin)
        # Head
        rect(img, 10, 9 + bob, 21, 18 + bob, g_skin)
        rect(img, 18, 11 + bob, 21, 18 + bob, g_sh)
        # Red eyes
        rect(img, 12, 13 + bob, 13, 14 + bob, (238, 64, 52, 255))
        rect(img, 18, 13 + bob, 19, 14 + bob, (238, 64, 52, 255))
        # Torso & Legs
        rect(img, 10, 19 + bob, 21, 31 + bob, rag)
        rect(img, 17, 20 + bob, 21, 31 + bob, rag_sh)
        rect(img, 11, 32, 14, 37, g_sh)
        rect(img, 17, 32, 20, 37, g_sh)
        # Dagger
        rect(img, 23, 17 + bob, 24, 25 + bob, (206, 214, 224, 255))
        rect(img, 22, 25 + bob, 25, 26 + bob, (164, 120, 56, 255))
        gob_frames.append(add_outline(img))
    make_strip(gob_frames).save(SPRITES_ENEMY / "T_Enemy_Goblin.png")

    # 3. Ruin Skeleton Knight (36x48, 2 frames)
    skel_frames = []
    for f in range(2):
        img = Image.new("RGBA", (36, 48), (0, 0, 0, 0))
        bob = -1 if f == 1 else 0
        bone = (232, 226, 208, 255)
        bone_sh = (168, 160, 142, 255)
        armor = (74, 82, 98, 255)
        armor_hi = (118, 128, 148, 255)
        glow = (82, 216, 255, 255)
        # Skull
        rect(img, 13, 7 + bob, 22, 16 + bob, bone)
        rect(img, 19, 9 + bob, 22, 16 + bob, bone_sh)
        rect(img, 15, 11 + bob, 16, 12 + bob, glow)
        rect(img, 19, 11 + bob, 20, 12 + bob, glow)
        # Armor & Ribs
        rect(img, 11, 18 + bob, 24, 32 + bob, armor)
        rect(img, 12, 19 + bob, 15, 29 + bob, armor_hi)
        rect(img, 14, 21 + bob, 21, 22 + bob, bone)
        rect(img, 14, 25 + bob, 21, 26 + bob, bone)
        # Legs
        rect(img, 13, 33, 16, 44, bone_sh)
        rect(img, 19, 33, 22, 44, bone_sh)
        # Greatsword
        rect(img, 26, 11 + bob, 29, 32 + bob, (192, 202, 218, 255))
        rect(img, 24, 32 + bob, 31, 34 + bob, (214, 168, 66, 255))
        skel_frames.append(add_outline(img))
    make_strip(skel_frames).save(SPRITES_ENEMY / "T_Enemy_Skeleton.png")

    # 4. Ancient Solar Golem Boss (64x64, 2 frames)
    golem_frames = []
    for f in range(2):
        img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
        bob = -2 if f == 1 else 0
        stone = (132, 126, 118, 255)
        stone_hi = (176, 170, 158, 255)
        stone_sh = (82, 78, 76, 255)
        moss = (66, 138, 72, 255)
        rune = (255, 206, 72, 255) if f == 0 else (255, 238, 142, 255)
        # Massive stone body
        rect(img, 16, 16 + bob, 47, 44 + bob, stone)
        rect(img, 16, 16 + bob, 24, 42 + bob, stone_hi)
        rect(img, 40, 18 + bob, 47, 44 + bob, stone_sh)
        # Moss on shoulders
        rect(img, 15, 14 + bob, 27, 19 + bob, moss)
        rect(img, 38, 15 + bob, 48, 18 + bob, moss)
        # Head monolith
        rect(img, 23, 6 + bob, 40, 16 + bob, stone_hi)
        rect(img, 34, 8 + bob, 40, 16 + bob, stone_sh)
        # Glowing solar eye & chest core
        rect(img, 28, 10 + bob, 35, 13 + bob, rune)
        rect(img, 27, 25 + bob, 36, 34 + bob, (62, 48, 26, 255))
        rect(img, 29, 27 + bob, 34, 32 + bob, rune)
        # Arms
        rect(img, 7, 20 + bob, 15, 44 + bob, stone)
        rect(img, 48, 20 + bob, 56, 44 + bob, stone_sh)
        rect(img, 9, 28 + bob, 13, 30 + bob, rune)
        rect(img, 50, 28 + bob, 54, 30 + bob, rune)
        # Legs
        rect(img, 18, 45, 28, 59, stone)
        rect(img, 35, 45, 45, 59, stone_sh)
        golem_frames.append(add_outline(img))
    make_strip(golem_frames).save(SPRITES_ENEMY / "T_Enemy_SolarGolem.png")


def generate_props():
    # 1. Animated Torch Flame (4 frames x 16x24)
    flame_frames = []
    for f in range(4):
        img = Image.new("RGBA", (16, 24), (0, 0, 0, 0))
        sway = int(math.sin(f * math.pi * 0.5) * 2)
        for y in range(4, 21):
            t = (y - 4) / 17.0
            half_w = int(math.sin(t * math.pi) * 5.2) + 1
            cx = 8 + int((1.0 - t) * sway)
            for x in range(cx - half_w, cx + half_w + 1):
                dist = abs(x - cx) / max(1, half_w)
                if dist < 0.35 and t > 0.35:
                    c = (255, 248, 186, 255)
                elif dist < 0.72:
                    c = (255, 178, 52, 255)
                else:
                    c = (232, 86, 28, 225)
                px(img, x, y, c)
        flame_frames.append(img)
    make_strip(flame_frames).save(SPRITES_PROP / "T_Prop_TorchFlame.png")

    # 2. Treasure Chest (Closed & Open, 32x32)
    for opened, name in ((False, "T_Prop_Chest_Closed.png"), (True, "T_Prop_Chest_Open.png")):
        img = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
        wood = (138, 82, 42, 255)
        wood_hi = (176, 114, 62, 255)
        wood_sh = (88, 48, 24, 255)
        gold = (238, 194, 72, 255)
        gold_sh = (176, 130, 38, 255)
        # Base box
        rect(img, 5, 16, 26, 28, wood)
        rect(img, 5, 16, 26, 18, wood_hi)
        rect(img, 20, 17, 26, 28, wood_sh)
        # Gold bands
        rect(img, 5, 16, 7, 28, gold)
        rect(img, 24, 16, 26, 28, gold_sh)
        rect(img, 5, 26, 26, 28, gold_sh)
        if not opened:
            rect(img, 5, 9, 26, 16, wood_hi)
            rect(img, 5, 9, 26, 11, gold)
            rect(img, 14, 14, 17, 19, gold)
        else:
            rect(img, 5, 5, 26, 11, wood_sh)
            rect(img, 5, 5, 26, 6, gold)
            # Glowing treasure inside!
            rect(img, 8, 12, 23, 16, (255, 232, 112, 255))
            rect(img, 11, 11, 20, 13, (255, 250, 196, 255))
        add_outline(img).save(SPRITES_PROP / name)

    # 3. Layered HD-2D Oak Tree (64x80)
    tree = Image.new("RGBA", (64, 80), (0, 0, 0, 0))
    rng = random.Random(42)
    # Trunk & roots
    rect(tree, 26, 42, 37, 75, (108, 68, 42, 255))
    rect(tree, 26, 44, 29, 75, (142, 96, 58, 255))
    rect(tree, 34, 44, 37, 75, (72, 42, 26, 255))
    rect(tree, 22, 72, 41, 76, (88, 54, 34, 255))
    # Leaf clusters with sunlight top-left shading
    clusters = [
        (32, 28, 22, 18), (18, 34, 13, 12), (46, 34, 13, 12),
        (24, 18, 14, 12), (40, 20, 13, 11), (32, 38, 18, 10)
    ]
    for cx, cy, rx, ry in clusters:
        for y in range(cy - ry, cy + ry + 1):
            for x in range(cx - rx, cx + rx + 1):
                d = ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2
                if d <= 1.0 + rng.uniform(-0.12, 0.08):
                    if y < cy - ry * 0.25 and x < cx + rx * 0.3:
                        c = (114, 188, 86, 255)
                    elif y > cy + ry * 0.35 or x > cx + rx * 0.45:
                        c = (36, 92, 52, 255)
                    else:
                        c = (64, 142, 72, 255)
                    px(tree, x, y, c)
    add_outline(tree, (20, 32, 24, 255)).save(SPRITES_PROP / "T_Prop_OakTree.png")

    # 4. Pine Tree (48x80)
    pine = Image.new("RGBA", (48, 80), (0, 0, 0, 0))
    rect(pine, 20, 56, 27, 76, (94, 58, 36, 255))
    for tier in range(4):
        top_y = 6 + tier * 13
        bot_y = top_y + 20
        max_w = 10 + tier * 4
        for y in range(top_y, bot_y):
            frac = (y - top_y) / 20.0
            hw = int(frac * max_w)
            for x in range(24 - hw, 24 + hw + 1):
                if x < 22 and frac < 0.65:
                    c = (74, 148, 92, 255)
                elif x > 26 or frac > 0.8:
                    c = (28, 72, 54, 255)
                else:
                    c = (44, 112, 74, 255)
                px(pine, x, y, c)
    add_outline(pine, (18, 30, 24, 255)).save(SPRITES_PROP / "T_Prop_PineTree.png")

    # 5. Ancient Solar Ruins Pillar (32x64)
    pillar = Image.new("RGBA", (32, 64), (0, 0, 0, 0))
    rect(pillar, 6, 54, 25, 61, (162, 152, 134, 255))
    rect(pillar, 9, 10, 22, 54, (192, 182, 160, 255))
    rect(pillar, 9, 10, 12, 54, (224, 214, 192, 255))
    rect(pillar, 19, 10, 22, 54, (128, 120, 106, 255))
    rect(pillar, 6, 6, 25, 11, (206, 196, 174, 255))
    # Glowing solar rune carving
    rect(pillar, 14, 22, 17, 25, (255, 212, 86, 255))
    rect(pillar, 15, 26, 16, 38, (255, 212, 86, 255))
    # Moss patches
    rect(pillar, 7, 10, 13, 14, (64, 136, 68, 255))
    rect(pillar, 16, 48, 24, 55, (52, 114, 58, 255))
    add_outline(pillar).save(SPRITES_PROP / "T_Prop_RuinsPillar.png")

    # 6. Meadow Wildflowers (32x24)
    fl = Image.new("RGBA", (32, 24), (0, 0, 0, 0))
    for fx, fy, col in ((7, 14, (255, 214, 72, 255)), (15, 11, (112, 196, 255, 255)), (23, 15, (255, 136, 148, 255))):
        rect(fl, fx, fy + 2, fx, 21, (56, 138, 62, 255))
        rect(fl, fx - 1, fy, fx + 1, fy + 2, col)
        px(fl, fx, fy + 1, (255, 248, 214, 255))
    add_outline(fl, (24, 48, 28, 255)).save(SPRITES_PROP / "T_Prop_Wildflowers.png")


def heightmap_to_normal(height_grid, strength=2.6) -> Image.Image:
    """Converts a 2D heightfield [0..1] into a tangent-space Unreal Normal Map PNG."""
    h = len(height_grid)
    w = len(height_grid[0])
    normal_img = Image.new("RGB", (w, h))
    for y in range(h):
        for x in range(w):
            l = height_grid[y][(x - 1) % w]
            r = height_grid[y][(x + 1) % w]
            u = height_grid[(y - 1) % h][x]
            d = height_grid[(y + 1) % h][x]
            dx = (l - r) * strength
            dy = (u - d) * strength
            dz = 1.0
            inv_len = 1.0 / math.sqrt(dx * dx + dy * dy + dz * dz)
            nx = clamp((dx * inv_len * 0.5 + 0.5) * 255.0)
            ny = clamp((dy * inv_len * 0.5 + 0.5) * 255.0)
            nz = clamp((dz * inv_len * 0.5 + 0.5) * 255.0)
            normal_img.putpixel((x, y), (nx, ny, nz))
    return normal_img


def generate_tile_textures():
    size = 64

    # 1. Lush Meadow Grass (Diffuse + Normal)
    rng = random.Random(101)
    grass_d = Image.new("RGB", (size, size))
    grass_h = [[0.5 for _ in range(size)] for _ in range(size)]
    for y in range(size):
        for x in range(size):
            n = rng.random()
            if n < 0.14:
                c, hv = (44, 108, 52), 0.35
            elif n < 0.32:
                c, hv = (88, 162, 74), 0.72
            elif n < 0.36:
                c, hv = (128, 192, 92), 0.85
            else:
                c, hv = (64, 134, 62), 0.55
            grass_d.putpixel((x, y), c)
            grass_h[y][x] = hv
    grass_d.save(TEXTURES_DIR / "T_Tile_Grass_D.png")
    heightmap_to_normal(grass_h, 1.8).save(TEXTURES_DIR / "T_Tile_Grass_N.png")

    # 2. Medieval Village Cobblestone (Diffuse + Normal)
    rng = random.Random(202)
    cob_d = Image.new("RGB", (size, size))
    cob_h = [[0.2 for _ in range(size)] for _ in range(size)]
    # Mortar base
    for y in range(size):
        for x in range(size):
            cob_d.putpixel((x, y), (66, 60, 56))
    rows = 4
    row_h = size // rows
    for r in range(rows):
        offset = (r % 2) * 8
        for c_idx in range(4):
            sx = (c_idx * 16 + offset) % size
            sy = r * row_h
            tone = rng.randint(-14, 14)
            base = (clamp(138 + tone), clamp(128 + tone), clamp(114 + tone))
            hi = (clamp(base[0] + 24), clamp(base[1] + 22), clamp(base[2] + 18))
            sh = (clamp(base[0] - 26), clamp(base[1] - 24), clamp(base[2] - 22))
            for dy in range(1, row_h - 1):
                for dx in range(1, 15):
                    px_x = (sx + dx) % size
                    px_y = (sy + dy) % size
                    if dy == 1 or dx == 1:
                        cob_d.putpixel((px_x, px_y), hi)
                        cob_h[px_y][px_x] = 0.78
                    elif dy == row_h - 2 or dx == 14:
                        cob_d.putpixel((px_x, px_y), sh)
                        cob_h[px_y][px_x] = 0.62
                    else:
                        cob_d.putpixel((px_x, px_y), base)
                        cob_h[px_y][px_x] = 0.90
    cob_d.save(TEXTURES_DIR / "T_Tile_Cobble_D.png")
    heightmap_to_normal(cob_h, 3.2).save(TEXTURES_DIR / "T_Tile_Cobble_N.png")

    # 3. Ancient Solar Ruins Stone (Diffuse + Normal)
    rng = random.Random(303)
    ruin_d = Image.new("RGB", (size, size))
    ruin_h = [[0.3 for _ in range(size)] for _ in range(size)]
    for y in range(size):
        for x in range(size):
            border = (x % 32 == 0) or (y % 32 == 0)
            inner = (x % 32 in (1, 31)) or (y % 32 in (1, 31))
            if border:
                ruin_d.putpixel((x, y), (78, 72, 62))
                ruin_h[y][x] = 0.15
            elif inner:
                ruin_d.putpixel((x, y), (194, 174, 128))
                ruin_h[y][x] = 0.72
            else:
                v = rng.randint(-10, 10)
                if rng.random() < 0.04:
                    ruin_d.putpixel((x, y), (66, 122, 62))  # Moss speck
                    ruin_h[y][x] = 0.85
                else:
                    ruin_d.putpixel((x, y), (clamp(174 + v), clamp(158 + v), clamp(124 + v)))
                    ruin_h[y][x] = 0.88
    ruin_d.save(TEXTURES_DIR / "T_Tile_RuinsStone_D.png")
    heightmap_to_normal(ruin_h, 2.8).save(TEXTURES_DIR / "T_Tile_RuinsStone_N.png")

    # 4. Medieval Half-Timbered Plaster Wall (Diffuse + Normal)
    wall_d = Image.new("RGB", (size, size))
    wall_h = [[0.55 for _ in range(size)] for _ in range(size)]
    for y in range(size):
        for x in range(size):
            is_beam = (x < 6 or x >= size - 6 or y < 6 or y >= size - 6 or abs(x - y) < 4)
            if is_beam:
                grain = ((x * 3 + y) % 5) * 4
                wall_d.putpixel((x, y), (92 + grain, 58 + grain // 2, 34))
                wall_h[y][x] = 0.92
            else:
                v = ((x * 7 + y * 13) % 9) - 4
                wall_d.putpixel((x, y), (clamp(232 + v), clamp(220 + v), clamp(194 + v)))
                wall_h[y][x] = 0.45
    wall_d.save(TEXTURES_DIR / "T_Tile_TimberWall_D.png")
    heightmap_to_normal(wall_h, 3.0).save(TEXTURES_DIR / "T_Tile_TimberWall_N.png")

    # 5. Medieval Slate Roof Tiles (Diffuse + Normal)
    roof_d = Image.new("RGB", (size, size))
    roof_h = [[0.4 for _ in range(size)] for _ in range(size)]
    for y in range(size):
        row = y // 8
        off = (row % 2) * 8
        for x in range(size):
            lx = (x + off) % 16
            ly = y % 8
            if ly == 7 or lx == 0:
                roof_d.putpixel((x, y), (52, 42, 46))
                roof_h[y][x] = 0.2
            else:
                shade = 18 if ly < 2 else (0 if ly < 5 else -12)
                roof_d.putpixel((x, y), (clamp(138 + shade), clamp(64 + shade), clamp(56 + shade)))
                roof_h[y][x] = 0.55 + (1.0 - ly / 8.0) * 0.35
    roof_d.save(TEXTURES_DIR / "T_Tile_RoofSlate_D.png")
    heightmap_to_normal(roof_h, 2.8).save(TEXTURES_DIR / "T_Tile_RoofSlate_N.png")


if __name__ == "__main__":
    generate_characters_and_npcs()
    generate_enemies()
    generate_props()
    generate_tile_textures()
    print(f"Successfully generated all HD-2D pixel sprites and PBR textures in {ART_DIR}")
