"""
Chronicles 2DHD — Unreal Engine 5.4 / 5.5 Editor Auto-Setup Script
==================================================================
Run inside Unreal Editor via:
    Tools -> Execute Python Script -> Scripts/SetupHD2DProject.py

What this script automates:
  1. Imports all pixel-art sprites & PBR textures from Content/Art/ with crisp
     Nearest-Neighbor filtering and disabled mipmaps.
  2. Builds the HD-2D Lit Masked Sprite Material (M_HD2D_SpriteLit) so 2D sprites
     receive Lumen GI, cast dynamic shadows, and react to torches & sunlight.
  3. Builds the HD-2D PBR 3D World Tile Material (M_HD2D_WorldTile) & Material Instances
     (Grass, Cobblestone, Ruins Stone, Timber Wall, Slate Roof) with Normal Maps.
  4. Generates Paper2D Sprites & Flipbooks for Aelric, NPCs, Enemies, Torches, Chests & Props.
  5. Creates BP_HD2DPlayerCharacter and BP_HD2DGameMode wired to the Flipbooks.
  6. Builds the complete playable demo level /Game/Maps/L_ValdorVillage featuring:
     - Village de Valdor (safe zone, houses, torches, Elder, Blacksmith, Healer Cleric, chest)
     - Forêt d'Émeraude (layered trees, wildflowers, random encounter zone, chest)
     - Ruines Solaires (sandstone pillars, Skeleton zone, Solar Golem Boss encounter)
     - Golden-hour Directional Sun, SkyAtmosphere, Volumetric Fog & HD-2D PostProcess.
"""

import os
import unreal

ASSET_TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
EDITOR_ASSET_LIB = unreal.EditorAssetLibrary
MAT_LIB = unreal.MaterialEditingLibrary
LEVEL_SUBSYSTEM = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ACTOR_SUBSYSTEM = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

PROJECT_DIR = unreal.Paths.project_dir()
ART_DISK_DIR = os.path.join(PROJECT_DIR, "Content", "Art")


def log(msg: str):
    unreal.log(f"[Chronicles2DHD Setup] {msg}")


def safe_set_prop(obj, prop_names, value):
    if isinstance(prop_names, str):
        prop_names = (prop_names,)
    for name in prop_names:
        try:
            obj.set_editor_property(name, value)
            return True
        except Exception:
            continue
    log(f"Warning: could not set property {prop_names} on {obj.get_name()}")
    return False


def configure_pixel_texture(texture: unreal.Texture2D, is_normal: bool = False):
    if not texture:
        return
    texture.set_editor_property("filter", unreal.TextureFilter.TF_NEAREST)
    texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    if is_normal:
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        texture.set_editor_property("srgb", False)
    else:
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
        texture.set_editor_property("srgb", True)
        texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
    texture.post_edit_change()
    EDITOR_ASSET_LIB.save_loaded_asset(texture)


def import_all_art():
    """Imports all PNGs under Content/Art/ into /Game/Art/ with crisp pixel-art settings."""
    tasks = []
    imported_meta = []

    for root, _, files in os.walk(ART_DISK_DIR):
        for fname in sorted(files):
            if not fname.lower().endswith(".png"):
                continue
            full_path = os.path.join(root, fname)
            rel_dir = os.path.relpath(root, ART_DISK_DIR).replace("\\", "/")
            dest_path = f"/Game/Art/{rel_dir}" if rel_dir != "." else "/Game/Art"
            asset_name = os.path.splitext(fname)[0]

            task = unreal.AssetImportTask()
            task.filename = full_path
            task.destination_path = dest_path
            task.destination_name = asset_name
            task.replace_existing = True
            task.automated = True
            task.save = True
            tasks.append(task)
            imported_meta.append((f"{dest_path}/{asset_name}", fname.endswith("_N.png")))

    if tasks:
        log(f"Importing {len(tasks)} pixel-art textures & spritesheets...")
        ASSET_TOOLS.import_asset_tasks(tasks)

    textures = {}
    for asset_path, is_normal in imported_meta:
        tex = EDITOR_ASSET_LIB.load_asset(asset_path)
        if isinstance(tex, unreal.Texture2D):
            configure_pixel_texture(tex, is_normal=is_normal)
            textures[os.path.basename(asset_path)] = tex

    log(f"Configured {len(textures)} pixel-art Texture2D assets.")
    return textures


def create_hd2d_sprite_material():
    """Creates M_HD2D_SpriteLit: Two-sided Masked Lit Paper2D sprite material for Lumen & shadows."""
    mat_path = "/Game/Materials/M_HD2D_SpriteLit"
    if EDITOR_ASSET_LIB.does_asset_exist(mat_path):
        return EDITOR_ASSET_LIB.load_asset(mat_path)

    factory = unreal.MaterialFactoryNew()
    mat = ASSET_TOOLS.create_asset("M_HD2D_SpriteLit", "/Game/Materials", unreal.Material, factory)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("opacity_mask_clip_value", 0.35)

    tex_param = MAT_LIB.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -520, -120)
    tex_param.set_editor_property("parameter_name", "SpriteTexture")

    vcol = MAT_LIB.create_material_expression(mat, unreal.MaterialExpressionVertexColor, -520, 160)
    mult = MAT_LIB.create_material_expression(mat, unreal.MaterialExpressionMultiply, -240, -60)

    rough = MAT_LIB.create_material_expression(mat, unreal.MaterialExpressionConstant, -240, 140)
    rough.set_editor_property("r", 0.88)

    spec = MAT_LIB.create_material_expression(mat, unreal.MaterialExpressionConstant, -240, 220)
    spec.set_editor_property("r", 0.08)

    MAT_LIB.connect_material_expressions(tex_param, "RGB", mult, "A")
    MAT_LIB.connect_material_expressions(vcol, "RGB", mult, "B")

    MAT_LIB.connect_material_property(mult, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MAT_LIB.connect_material_property(tex_param, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
    MAT_LIB.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MAT_LIB.connect_material_property(spec, "", unreal.MaterialProperty.MP_SPECULAR)

    MAT_LIB.recompile_material(mat)
    EDITOR_ASSET_LIB.save_loaded_asset(mat)
    log("Created M_HD2D_SpriteLit (Masked Lit Two-Sided HD-2D sprite shader).")
    return mat


def create_hd2d_world_material(textures: dict):
    """Creates M_HD2D_WorldTile and PBR Material Instances with pixel Diffuse + Normal maps."""
    mat_path = "/Game/Materials/M_HD2D_WorldTile"
    if EDITOR_ASSET_LIB.does_asset_exist(mat_path):
        base_mat = EDITOR_ASSET_LIB.load_asset(mat_path)
    else:
        factory = unreal.MaterialFactoryNew()
        base_mat = ASSET_TOOLS.create_asset("M_HD2D_WorldTile", "/Game/Materials", unreal.Material, factory)
        base_mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)

        uv = MAT_LIB.create_material_expression(base_mat, unreal.MaterialExpressionTextureCoordinate, -820, 0)
        uv_scale = MAT_LIB.create_material_expression(base_mat, unreal.MaterialExpressionScalarParameter, -820, 120)
        uv_scale.set_editor_property("parameter_name", "UVScale")
        uv_scale.set_editor_property("default_value", 2.0)

        uv_mult = MAT_LIB.create_material_expression(base_mat, unreal.MaterialExpressionMultiply, -600, 40)
        MAT_LIB.connect_material_expressions(uv, "", uv_mult, "A")
        MAT_LIB.connect_material_expressions(uv_scale, "", uv_mult, "B")

        diff = MAT_LIB.create_material_expression(base_mat, unreal.MaterialExpressionTextureSampleParameter2D, -340, -140)
        diff.set_editor_property("parameter_name", "DiffuseTexture")
        MAT_LIB.connect_material_expressions(uv_mult, "", diff, "UVs")

        norm = MAT_LIB.create_material_expression(base_mat, unreal.MaterialExpressionTextureSampleParameter2D, -340, 120)
        norm.set_editor_property("parameter_name", "NormalTexture")
        norm.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        MAT_LIB.connect_material_expressions(uv_mult, "", norm, "UVs")

        rough = MAT_LIB.create_material_expression(base_mat, unreal.MaterialExpressionScalarParameter, -340, 340)
        rough.set_editor_property("parameter_name", "Roughness")
        rough.set_editor_property("default_value", 0.82)

        MAT_LIB.connect_material_property(diff, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
        MAT_LIB.connect_material_property(norm, "RGB", unreal.MaterialProperty.MP_NORMAL)
        MAT_LIB.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)

        MAT_LIB.recompile_material(base_mat)
        EDITOR_ASSET_LIB.save_loaded_asset(base_mat)

    instances = {}
    specs = [
        ("MI_Grass", "T_Tile_Grass_D", "T_Tile_Grass_N", 10.0, 0.88),
        ("MI_Cobble", "T_Tile_Cobble_D", "T_Tile_Cobble_N", 8.0, 0.72),
        ("MI_RuinsStone", "T_Tile_RuinsStone_D", "T_Tile_RuinsStone_N", 6.0, 0.75),
        ("MI_TimberWall", "T_Tile_TimberWall_D", "T_Tile_TimberWall_N", 2.0, 0.84),
        ("MI_RoofSlate", "T_Tile_RoofSlate_D", "T_Tile_RoofSlate_N", 3.0, 0.68),
    ]

    for mi_name, diff_key, norm_key, tiling, rough_val in specs:
        mi_path = f"/Game/Materials/{mi_name}"
        if EDITOR_ASSET_LIB.does_asset_exist(mi_path):
            mi = EDITOR_ASSET_LIB.load_asset(mi_path)
        else:
            mi_factory = unreal.MaterialInstanceConstantFactoryNew()
            mi = ASSET_TOOLS.create_asset(mi_name, "/Game/Materials", unreal.MaterialInstanceConstant, mi_factory)
            mi.set_editor_property("parent", base_mat)

        if diff_key in textures:
            MAT_LIB.set_material_instance_texture_parameter_value(mi, "DiffuseTexture", textures[diff_key])
        if norm_key in textures:
            MAT_LIB.set_material_instance_texture_parameter_value(mi, "NormalTexture", textures[norm_key])
        MAT_LIB.set_material_instance_scalar_parameter_value(mi, "UVScale", tiling)
        MAT_LIB.set_material_instance_scalar_parameter_value(mi, "Roughness", rough_val)
        MAT_LIB.update_material_instance(mi)
        EDITOR_ASSET_LIB.save_loaded_asset(mi)
        instances[mi_name] = mi

    log(f"Built M_HD2D_WorldTile + {len(instances)} PBR Material Instances.")
    return instances


def create_sprite_and_flipbook(name: str, texture: unreal.Texture2D, sprite_mat: unreal.Material, frame_count: int = 1, fps: float = 6.0):
    """Creates a Paper2D Flipbook from a horizontal spritesheet texture."""
    if not texture:
        return None

    fb_dir = "/Game/Paper2D/Flipbooks"
    sp_dir = "/Game/Paper2D/Sprites"
    fb_path = f"{fb_dir}/{name}"

    if EDITOR_ASSET_LIB.does_asset_exist(fb_path):
        return EDITOR_ASSET_LIB.load_asset(fb_path)

    tex_w = texture.blueprint_get_size_x()
    tex_h = texture.blueprint_get_size_y()
    frame_w = max(1, tex_w // max(1, frame_count))

    created_sprites = []
    for idx in range(frame_count):
        sp_name = f"SP_{name}_{idx}"
        sp_path = f"{sp_dir}/{sp_name}"
        if EDITOR_ASSET_LIB.does_asset_exist(sp_path):
            sprite = EDITOR_ASSET_LIB.load_asset(sp_path)
        else:
            sp_factory = unreal.PaperSpriteFactory()
            sprite = ASSET_TOOLS.create_asset(sp_name, sp_dir, unreal.PaperSprite, sp_factory)
            try:
                sprite.set_editor_property("source_texture", texture)
                sprite.set_editor_property("source_uv", unreal.Vector2D(idx * frame_w, 0.0))
                sprite.set_editor_property("source_dimension", unreal.Vector2D(frame_w, tex_h))
                sprite.set_editor_property("default_material", sprite_mat)
                sprite.set_editor_property("pixels_per_unreal_unit", 1.0)
            except Exception as exc:
                log(f"Note: PaperSprite property fallback on {sp_name}: {exc}")
            EDITOR_ASSET_LIB.save_loaded_asset(sprite)
        created_sprites.append(sprite)

    fb_factory = unreal.PaperFlipbookFactory()
    flipbook = ASSET_TOOLS.create_asset(name, fb_dir, unreal.PaperFlipbook, fb_factory)
    try:
        keyframes = []
        for sp in created_sprites:
            kf = unreal.PaperFlipbookKeyFrame()
            kf.set_editor_property("sprite", sp)
            kf.set_editor_property("frame_run", 1)
            keyframes.append(kf)
        flipbook.set_editor_property("key_frames", keyframes)
        flipbook.set_editor_property("frames_per_second", fps)
        flipbook.set_editor_property("default_material", sprite_mat)
    except Exception as exc:
        log(f"Note: PaperFlipbook keyframe fallback on {name}: {exc}")

    EDITOR_ASSET_LIB.save_loaded_asset(flipbook)
    return flipbook


def build_all_flipbooks(textures: dict, sprite_mat: unreal.Material):
    specs = [
        ("FB_Aelric_WalkDown", "T_Hero_Aelric_WalkDown", 4, 7.5),
        ("FB_Aelric_WalkUp", "T_Hero_Aelric_WalkUp", 4, 7.5),
        ("FB_Aelric_WalkSide", "T_Hero_Aelric_WalkSide", 4, 7.5),
        ("FB_Aelric_IdleDown", "T_Hero_Aelric_WalkDown", 1, 2.0),
        ("FB_Aelric_IdleUp", "T_Hero_Aelric_WalkUp", 1, 2.0),
        ("FB_Aelric_IdleSide", "T_Hero_Aelric_WalkSide", 1, 2.0),
        ("FB_NPC_Elder", "T_NPC_Elder", 2, 2.2),
        ("FB_NPC_Blacksmith", "T_NPC_Blacksmith", 2, 2.5),
        ("FB_NPC_Cleric", "T_NPC_Cleric", 2, 2.2),
        ("FB_Enemy_SolarGolem", "T_Enemy_SolarGolem", 2, 2.0),
        ("FB_TorchFlame", "T_Prop_TorchFlame", 4, 9.0),
        ("FB_Chest_Closed", "T_Prop_Chest_Closed", 1, 1.0),
        ("FB_Chest_Open", "T_Prop_Chest_Open", 1, 1.0),
        ("FB_OakTree", "T_Prop_OakTree", 1, 1.0),
        ("FB_PineTree", "T_Prop_PineTree", 1, 1.0),
        ("FB_RuinsPillar", "T_Prop_RuinsPillar", 1, 1.0),
        ("FB_Wildflowers", "T_Prop_Wildflowers", 1, 1.0),
    ]
    flipbooks = {}
    for fb_name, tex_key, count, fps in specs:
        fb = create_sprite_and_flipbook(fb_name, textures.get(tex_key), sprite_mat, count, fps)
        if fb:
            flipbooks[fb_name] = fb
    log(f"Created {len(flipbooks)} Paper2D Flipbooks.")
    return flipbooks


def create_configured_blueprints(flipbooks: dict):
    """Creates BP_HD2DPlayerCharacter & BP_HD2DGameMode with Aelric's Flipbooks pre-wired."""
    bp_dir = "/Game/Blueprints"

    # 1. BP_HD2DPlayerCharacter
    char_bp_path = f"{bp_dir}/BP_HD2DPlayerCharacter"
    if not EDITOR_ASSET_LIB.does_asset_exist(char_bp_path):
        factory = unreal.BlueprintFactory()
        factory.set_editor_property("parent_class", unreal.HD2DPlayerCharacter)
        char_bp = ASSET_TOOLS.create_asset("BP_HD2DPlayerCharacter", bp_dir, unreal.Blueprint, factory)
    else:
        char_bp = EDITOR_ASSET_LIB.load_asset(char_bp_path)

    char_cdo = unreal.get_default_object(char_bp.generated_class())
    prop_map = {
        "idle_down_flipbook": "FB_Aelric_IdleDown",
        "idle_up_flipbook": "FB_Aelric_IdleUp",
        "idle_side_flipbook": "FB_Aelric_IdleSide",
        "walk_down_flipbook": "FB_Aelric_WalkDown",
        "walk_up_flipbook": "FB_Aelric_WalkUp",
        "walk_side_flipbook": "FB_Aelric_WalkSide",
    }
    for prop_name, fb_key in prop_map.items():
        if fb_key in flipbooks:
            char_cdo.set_editor_property(prop_name, flipbooks[fb_key])
    EDITOR_ASSET_LIB.save_loaded_asset(char_bp)

    # 2. BP_HD2DGameMode
    gm_bp_path = f"{bp_dir}/BP_HD2DGameMode"
    if not EDITOR_ASSET_LIB.does_asset_exist(gm_bp_path):
        factory = unreal.BlueprintFactory()
        factory.set_editor_property("parent_class", unreal.HD2DGameMode)
        gm_bp = ASSET_TOOLS.create_asset("BP_HD2DGameMode", bp_dir, unreal.Blueprint, factory)
    else:
        gm_bp = EDITOR_ASSET_LIB.load_asset(gm_bp_path)

    gm_cdo = unreal.get_default_object(gm_bp.generated_class())
    gm_cdo.set_editor_property("default_pawn_class", char_bp.generated_class())
    EDITOR_ASSET_LIB.save_loaded_asset(gm_bp)

    log("Wired BP_HD2DPlayerCharacter and BP_HD2DGameMode.")
    return char_bp, gm_bp


def spawn_box(label: str, loc: unreal.Vector, scale: unreal.Vector, material, rot: unreal.Rotator = None):
    cube_mesh = EDITOR_ASSET_LIB.load_asset("/Engine/BasicShapes/Cube.Cube")
    actor = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.StaticMeshActor, loc, rot or unreal.Rotator(0, 0, 0))
    actor.set_actor_label(label)
    actor.set_actor_scale3d(scale)
    smc = actor.get_component_by_class(unreal.StaticMeshComponent)
    smc.set_static_mesh(cube_mesh)
    if material:
        smc.set_material(0, material)
    return actor


def spawn_sprite_prop(label: str, loc: unreal.Vector, scale: float, flipbook):
    if not flipbook:
        return None
    actor = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.PaperFlipbookActor, loc, unreal.Rotator(0, 0, -10))
    actor.set_actor_label(label)
    actor.set_actor_scale3d(unreal.Vector(scale, scale, scale))
    comp = actor.get_component_by_class(unreal.PaperFlipbookComponent)
    if comp:
        comp.set_flipbook(flipbook)
        comp.set_cast_shadow(True)
    return actor


def spawn_medieval_house(label: str, center: unreal.Vector, materials: dict):
    """Builds a charming 3D half-timbered medieval house with pitched slate roof."""
    spawn_box(f"{label}_Walls", center + unreal.Vector(0, 0, 140), unreal.Vector(4.2, 3.2, 2.8), materials.get("MI_TimberWall"))
    spawn_box(f"{label}_RoofL", center + unreal.Vector(0, -85, 325), unreal.Vector(4.6, 2.3, 0.35), materials.get("MI_RoofSlate"), unreal.Rotator(0, 0, 28))
    spawn_box(f"{label}_RoofR", center + unreal.Vector(0, 85, 325), unreal.Vector(4.6, 2.3, 0.35), materials.get("MI_RoofSlate"), unreal.Rotator(0, 0, -28))


def build_valdor_village_level(materials: dict, flipbooks: dict, gm_bp):
    """Constructs the full HD-2D playable diorama level: Village -> Forest -> Solar Ruins."""
    map_path = "/Game/Maps/L_ValdorVillage"
    LEVEL_SUBSYSTEM.new_level(map_path)

    # Set World GameMode Override to BP_HD2DGameMode
    editor_sub = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = editor_sub.get_editor_world() if editor_sub else None
    if world and gm_bp:
        ws = world.get_world_settings()
        safe_set_prop(ws, "default_game_mode", gm_bp.generated_class())

    # ------------------------------------------------------------------
    # 1. GOLDEN-HOUR HD-2D LIGHTING & ATMOSPHERE
    # ------------------------------------------------------------------
    sun = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1200), unreal.Rotator(-34, -42, 0))
    sun.set_actor_label("HD2D_GoldenHourSun")
    sun_comp = sun.get_component_by_class(unreal.DirectionalLightComponent)
    sun_comp.set_editor_property("intensity", 9.5)
    sun_comp.set_editor_property("light_color", unreal.Color(255, 224, 178, 255))
    sun_comp.set_editor_property("volumetric_scattering_intensity", 2.2)

    sky_light = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 900))
    sky_light.set_actor_label("HD2D_SkyLight")
    sky_comp = sky_light.get_component_by_class(unreal.SkyLightComponent)
    sky_comp.set_editor_property("real_time_capture", True)
    sky_comp.set_editor_property("intensity", 1.15)

    atmo = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 500))
    atmo.set_actor_label("HD2D_SkyAtmosphere")

    fog = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 180))
    fog.set_actor_label("HD2D_GoldenMist")
    fog_comp = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fog_comp.set_editor_property("fog_density", 0.015)
    fog_comp.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.95, 0.78, 0.52, 1.0))
    fog_comp.set_editor_property("enable_volumetric_fog", True)

    ppv = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    ppv.set_actor_label("HD2D_GlobalPostProcess")
    ppv.set_editor_property("unbound", True)

    # ------------------------------------------------------------------
    # 2. 3D DIORAMA TERRAIN ZONES (Village -> Forest -> Solar Ruins)
    # ------------------------------------------------------------------
    # Village de Valdor (Cobblestone plaza)
    spawn_box("Terrain_ValdorVillage", unreal.Vector(0, 0, -50), unreal.Vector(18.0, 14.0, 1.0), materials.get("MI_Cobble"))
    # Forêt d'Émeraude (Lush grass meadow)
    spawn_box("Terrain_EmeraldForest", unreal.Vector(1800, 0, -50), unreal.Vector(18.0, 16.0, 1.0), materials.get("MI_Grass"))
    # Ruines Solaires (Elevated sandstone temple)
    spawn_box("Terrain_SolarRuins", unreal.Vector(3500, 0, -30), unreal.Vector(16.0, 14.0, 1.4), materials.get("MI_RuinsStone"))

    # Medieval Houses framing the northern edge of Valdor
    spawn_medieval_house("House_Inn", unreal.Vector(-520, -480, 0), materials)
    spawn_medieval_house("House_Smithy", unreal.Vector(120, -520, 0), materials)
    spawn_medieval_house("House_Sanctuary", unreal.Vector(640, -480, 0), materials)

    # PlayerStart in Village Center
    pstart = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-180, 80, 90))
    pstart.set_actor_label("PlayerStart_Valdor")

    # ------------------------------------------------------------------
    # 3. FLICKERING MEDIEVAL TORCHES (Warm HD-2D Rim Lighting)
    # ------------------------------------------------------------------
    torch_positions = [
        (-360, -240, 0), (0, -240, 0), (420, -240, 0),
        (1100, -180, 0), (1650, 220, 0), (2250, -220, 0),
        (3050, -260, 20), (3050, 260, 20), (3820, -220, 20), (3820, 220, 20),
    ]
    for idx, (tx, ty, tz) in enumerate(torch_positions):
        torch = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.HD2DTorchActor, unreal.Vector(tx, ty, tz))
        torch.set_actor_label(f"Torch_{idx:02d}")
        if "FB_TorchFlame" in flipbooks:
            torch.flame_sprite.set_flipbook(flipbooks["FB_TorchFlame"])

    # ------------------------------------------------------------------
    # 4. NPCs (Elder, Blacksmith, Healer Cleric, Solar Golem Boss)
    # ------------------------------------------------------------------
    def make_line(speaker: str, text: str):
        line = unreal.HD2DDialogueLine()
        line.set_editor_property("speaker_name", speaker)
        line.set_editor_property("text", text)
        return line

    # Village Elder
    elder = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.HD2DNPCActor, unreal.Vector(40, -140, 68))
    elder.set_actor_label("NPC_AncienAldric")
    elder.set_editor_property("npc_name", "Ancien Aldric")
    elder.set_editor_property("dialogue_lines", [
        make_line("Ancien Aldric", "Aelric ! La lumière des Ruines Solaires à l'est vacille depuis l'aube..."),
        make_line("Ancien Aldric", "Traverse la Forêt d'Émeraude avec Lyra et Kael. Exploitez les faiblesses et la jauge de BOOST pour briser les gardiens !"),
    ])
    if "FB_NPC_Elder" in flipbooks:
        elder.sprite_component.set_flipbook(flipbooks["FB_NPC_Elder"])

    # Blacksmith
    smith = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.HD2DNPCActor, unreal.Vector(-380, -120, 68))
    smith.set_actor_label("NPC_ForgeronGarrick")
    smith.set_editor_property("npc_name", "Garrick le Forgeron")
    smith.set_editor_property("dialogue_lines", [
        make_line("Garrick le Forgeron", "Tes lames brillent sous le soleil de Valdor ! N'oublie pas : l'Épée et le Feu percent les Slimes et Gobelins."),
        make_line("Garrick le Forgeron", "Dans les Ruines, la Lance et la Lumière de Lyra feront merveille contre les Squelettes."),
    ])
    if "FB_NPC_Blacksmith" in flipbooks:
        smith.sprite_component.set_flipbook(flipbooks["FB_NPC_Blacksmith"])

    # Sanctuary Cleric (Heals Party)
    cleric = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.HD2DNPCActor, unreal.Vector(540, -140, 68))
    cleric.set_actor_label("NPC_SoeurElara")
    cleric.set_editor_property("npc_name", "Sœur Élara (Sanctuaire)")
    safe_set_prop(cleric, ("heals_party_on_talk", "b_heals_party_on_talk"), True)
    cleric.set_editor_property("dialogue_lines", [
        make_line("Sœur Élara", "Que la grâce de l'Aube restaure vos forces ! Tous vos PV et PM ont été entièrement soignés."),
    ])
    if "FB_NPC_Cleric" in flipbooks:
        cleric.sprite_component.set_flipbook(flipbooks["FB_NPC_Cleric"])

    # Solar Golem Boss in the Eastern Ruins
    boss = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.HD2DNPCActor, unreal.Vector(3860, 0, 110))
    boss.set_actor_label("Boss_GolemSolaire")
    boss.set_editor_property("npc_name", "Golem Solaire Antique")
    boss.set_editor_property("trigger_battle_enemy_ids", ["Enemy_SolarGolem"])
    boss.set_editor_property("dialogue_lines", [
        make_line("Golem Solaire Antique", "INTRUS... LES RUNES SOLAIRES NE DOIVENT PAS ÊTRE PROFANÉES."),
        make_line("Aelric", "En garde, Lyra, Kael ! Brisons son bouclier de 6 points avec nos attaques Boostées !"),
    ])
    if "FB_Enemy_SolarGolem" in flipbooks:
        boss.sprite_component.set_flipbook(flipbooks["FB_Enemy_SolarGolem"])
        boss.sprite_component.set_relative_scale3d(unreal.Vector(3.8, 3.8, 3.8))

    # ------------------------------------------------------------------
    # 5. TREASURE CHESTS
    # ------------------------------------------------------------------
    chest1 = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.HD2DChestActor, unreal.Vector(-640, 260, 36))
    chest1.set_actor_label("Chest_VillageSquare")
    chest1.set_editor_property("chest_id", "Chest_Valdor_01")
    chest1.set_editor_property("gold_reward", 120)
    if "FB_Chest_Closed" in flipbooks:
        chest1.set_editor_property("closed_flipbook", flipbooks["FB_Chest_Closed"])
        chest1.sprite_component.set_flipbook(flipbooks["FB_Chest_Closed"])
    if "FB_Chest_Open" in flipbooks:
        chest1.set_editor_property("opened_flipbook", flipbooks["FB_Chest_Open"])

    chest2 = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.HD2DChestActor, unreal.Vector(2040, -340, 36))
    chest2.set_actor_label("Chest_EmeraldForest")
    chest2.set_editor_property("chest_id", "Chest_Forest_01")
    chest2.set_editor_property("gold_reward", 250)
    if "FB_Chest_Closed" in flipbooks:
        chest2.set_editor_property("closed_flipbook", flipbooks["FB_Chest_Closed"])
        chest2.sprite_component.set_flipbook(flipbooks["FB_Chest_Closed"])
    if "FB_Chest_Open" in flipbooks:
        chest2.set_editor_property("opened_flipbook", flipbooks["FB_Chest_Open"])

    # ------------------------------------------------------------------
    # 6. LAYERED HD-2D TREES, FLOWERS & RUINS PILLARS
    # ------------------------------------------------------------------
    oak_coords = [
        (1060, -440), (1380, -490), (1760, -460), (2180, -480),
        (1240, 420), (1680, 460), (2120, 430), (2480, -390),
    ]
    for i, (ox, oy) in enumerate(oak_coords):
        spawn_sprite_prop(f"OakTree_{i:02d}", unreal.Vector(ox, oy, 115), 3.4, flipbooks.get("FB_OakTree"))

    pine_coords = [
        (1200, -560), (1560, -580), (1960, -560), (2360, -560),
        (1460, 520), (1920, 540), (2360, 480),
    ]
    for i, (px_c, py_c) in enumerate(pine_coords):
        spawn_sprite_prop(f"PineTree_{i:02d}", unreal.Vector(px_c, py_c, 125), 3.6, flipbooks.get("FB_PineTree"))

    flower_coords = [(1260, -120), (1540, 140), (1860, -80), (2140, 160), (1420, 240)]
    for i, (fx, fy) in enumerate(flower_coords):
        spawn_sprite_prop(f"Wildflowers_{i:02d}", unreal.Vector(fx, fy, 28), 2.5, flipbooks.get("FB_Wildflowers"))

    pillar_coords = [
        (3120, -340), (3120, 340), (3480, -360), (3480, 360), (3840, -340), (3840, 340),
    ]
    for i, (rx, ry) in enumerate(pillar_coords):
        spawn_sprite_prop(f"RuinsPillar_{i:02d}", unreal.Vector(rx, ry, 120), 3.2, flipbooks.get("FB_RuinsPillar"))

    # ------------------------------------------------------------------
    # 7. NAMED AREA & RANDOM ENCOUNTER ZONES
    # ------------------------------------------------------------------
    zone_village = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.HD2DEncounterZone, unreal.Vector(0, 0, 100))
    zone_village.set_actor_label("Zone_VillageValdor")
    zone_village.set_editor_property("area_name", "Village de Valdor")
    safe_set_prop(zone_village, ("enable_random_encounters", "b_enable_random_encounters"), False)
    zone_village.zone_volume.set_box_extent(unreal.Vector(880, 680, 260))

    zone_forest = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.HD2DEncounterZone, unreal.Vector(1800, 0, 100))
    zone_forest.set_actor_label("Zone_ForetEmeraude")
    zone_forest.set_editor_property("area_name", "Forêt d'Émeraude")
    safe_set_prop(zone_forest, ("enable_random_encounters", "b_enable_random_encounters"), True)
    zone_forest.set_editor_property("distance_per_encounter", 1250.0)
    zone_forest.zone_volume.set_box_extent(unreal.Vector(880, 740, 260))

    zone_ruins = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.HD2DEncounterZone, unreal.Vector(3480, 0, 120))
    zone_ruins.set_actor_label("Zone_RuinesSolaires")
    zone_ruins.set_editor_property("area_name", "Ruines Solaires")
    safe_set_prop(zone_ruins, ("enable_random_encounters", "b_enable_random_encounters"), True)
    zone_ruins.set_editor_property("distance_per_encounter", 1100.0)
    skel_entry = unreal.HD2DEncounterEntry()
    skel_entry.set_editor_property("enemy_id", "Enemy_Skeleton")
    skel_entry.set_editor_property("min_count", 1)
    skel_entry.set_editor_property("max_count", 2)
    zone_ruins.set_editor_property("possible_enemies", [skel_entry])
    zone_ruins.zone_volume.set_box_extent(unreal.Vector(760, 660, 260))

    LEVEL_SUBSYSTEM.save_current_level()
    log(f"Saved complete playable HD-2D level at {map_path}!")


def run_setup():
    log("Starting automated Chronicles 2DHD project assembly...")
    textures = import_all_art()
    sprite_mat = create_hd2d_sprite_material()
    world_mats = create_hd2d_world_material(textures)
    flipbooks = build_all_flipbooks(textures, sprite_mat)
    _, gm_bp = create_configured_blueprints(flipbooks)
    build_valdor_village_level(world_mats, flipbooks, gm_bp)
    EDITOR_ASSET_LIB.save_directory("/Game", only_if_is_dirty=True, recursive=True)
    log("============================================================")
    log("Chronicles 2DHD setup COMPLETE! Press Play (Alt+P) to start!")
    log("============================================================")


if __name__ == "__main__":
    run_setup()
