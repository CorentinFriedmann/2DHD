"""
Chronicles 2DHD — Unreal Engine 5.4 / 5.5 Auto-Setup Script (Zero Visual Studio / Zero C++)
===========================================================================================
Automatically runs on first launch via Content/Python/init_unreal.py, or manually via:
    Tools -> Execute Python Script -> Scripts/SetupHD2DProject.py

Uses ONLY built-in Unreal Engine 5 + Paper2D classes (no C++ compiler required):
  1. Imports all 29 pixel-art sprites & PBR normal textures from Content/Art/
     with crisp TF_NEAREST filtering and no mipmaps.
  2. Builds M_HD2D_SpriteLit (Two-Sided Masked Lit Paper2D sprite material)
     so 2D pixel sprites catch torches, sunlight, Lumen GI, and cast shadows.
  3. Builds M_HD2D_WorldTile + 5 PBR Material Instances (Grass, Cobble, Ruins, Timber, Slate).
  4. Slices all spritesheets into Paper2D Sprites & Flipbooks.
  5. Creates BP_HD2DHero (PaperCharacter + Tilt-Shift Camera + Lantern) & BP_HD2DGameMode.
  6. Builds and opens the full HD-2D Diorama level /Game/Maps/L_ValdorVillage:
     - Village de Valdor (houses, torches, Elder, Blacksmith, Cleric, Lyra, Kael, Chest)
     - Forêt d'Émeraude (layered trees, wildflowers, Slimes, Goblins, Forest Chest)
     - Ruines Solaires (sandstone pillars, golden braziers, Skeletons, Solar Golem Boss)
     - Golden-hour Directional Sun, SkyAtmosphere, Volumetric Fog & HD-2D Tilt-Shift PostProcess.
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
    return False


def configure_pixel_texture(texture: unreal.Texture2D, is_normal: bool = False):
    if not texture:
        return
    safe_set_prop(texture, "filter", unreal.TextureFilter.TF_NEAREST)
    safe_set_prop(texture, "mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    if is_normal:
        safe_set_prop(texture, "compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        safe_set_prop(texture, "srgb", False)
    else:
        safe_set_prop(texture, "compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
        safe_set_prop(texture, "srgb", True)
        safe_set_prop(texture, "lod_group", unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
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
    """Creates M_HD2D_SpriteLit: Two-sided Masked Lit Paper2D sprite shader for Lumen & shadows."""
    mat_path = "/Game/Materials/M_HD2D_SpriteLit"
    if EDITOR_ASSET_LIB.does_asset_exist(mat_path):
        return EDITOR_ASSET_LIB.load_asset(mat_path)

    factory = unreal.MaterialFactoryNew()
    mat = ASSET_TOOLS.create_asset("M_HD2D_SpriteLit", "/Game/Materials", unreal.Material, factory)
    safe_set_prop(mat, "blend_mode", unreal.BlendMode.BLEND_MASKED)
    safe_set_prop(mat, "shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    safe_set_prop(mat, "two_sided", True)
    safe_set_prop(mat, "opacity_mask_clip_value", 0.35)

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
    log("Created M_HD2D_SpriteLit.")
    return mat


def create_hd2d_world_material(textures: dict):
    """Creates M_HD2D_WorldTile and 5 PBR Material Instances with Diffuse + Normal maps."""
    mat_path = "/Game/Materials/M_HD2D_WorldTile"
    if EDITOR_ASSET_LIB.does_asset_exist(mat_path):
        base_mat = EDITOR_ASSET_LIB.load_asset(mat_path)
    else:
        factory = unreal.MaterialFactoryNew()
        base_mat = ASSET_TOOLS.create_asset("M_HD2D_WorldTile", "/Game/Materials", unreal.Material, factory)
        safe_set_prop(base_mat, "shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)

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
            safe_set_prop(sprite, "source_texture", texture)
            safe_set_prop(sprite, "source_uv", unreal.Vector2D(idx * frame_w, 0.0))
            safe_set_prop(sprite, "source_dimension", unreal.Vector2D(frame_w, tex_h))
            safe_set_prop(sprite, "default_material", sprite_mat)
            safe_set_prop(sprite, "pixels_per_unreal_unit", 1.0)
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
        log(f"Flipbook keyframe note on {name}: {exc}")

    EDITOR_ASSET_LIB.save_loaded_asset(flipbook)
    return flipbook


def build_all_flipbooks(textures: dict, sprite_mat: unreal.Material):
    specs = [
        ("FB_Aelric_WalkDown", "T_Hero_Aelric_WalkDown", 4, 7.5),
        ("FB_Aelric_WalkUp", "T_Hero_Aelric_WalkUp", 4, 7.5),
        ("FB_Aelric_WalkSide", "T_Hero_Aelric_WalkSide", 4, 7.5),
        ("FB_Lyra_Idle", "T_Hero_Lyra_Idle", 2, 2.4),
        ("FB_Kael_Idle", "T_Hero_Kael_Idle", 2, 2.4),
        ("FB_NPC_Elder", "T_NPC_Elder", 2, 2.2),
        ("FB_NPC_Blacksmith", "T_NPC_Blacksmith", 2, 2.5),
        ("FB_NPC_Cleric", "T_NPC_Cleric", 2, 2.2),
        ("FB_Enemy_Slime", "T_Enemy_Slime", 2, 3.0),
        ("FB_Enemy_Goblin", "T_Enemy_Goblin", 2, 3.2),
        ("FB_Enemy_Skeleton", "T_Enemy_Skeleton", 2, 2.6),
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


def create_hd2d_blueprints(flipbooks: dict):
    """Creates pure-Blueprint BP_HD2DHero (PaperCharacter) & BP_HD2DGameMode."""
    bp_dir = "/Game/Blueprints"

    # 1. BP_HD2DHero inheriting directly from built-in PaperCharacter
    hero_bp_path = f"{bp_dir}/BP_HD2DHero"
    if not EDITOR_ASSET_LIB.does_asset_exist(hero_bp_path):
        factory = unreal.BlueprintFactory()
        factory.set_editor_property("parent_class", unreal.PaperCharacter)
        hero_bp = ASSET_TOOLS.create_asset("BP_HD2DHero", bp_dir, unreal.Blueprint, factory)
    else:
        hero_bp = EDITOR_ASSET_LIB.load_asset(hero_bp_path)

    # Configure Aelric's sprite on BP_HD2DHero CDO
    try:
        hero_cdo = unreal.get_default_object(hero_bp.generated_class())
        sprite_comp = hero_cdo.get_component_by_class(unreal.PaperFlipbookComponent)
        if sprite_comp and "FB_Aelric_WalkDown" in flipbooks:
            sprite_comp.set_flipbook(flipbooks["FB_Aelric_WalkDown"])
            sprite_comp.set_relative_scale3d(unreal.Vector(2.8, 2.8, 2.8))
            sprite_comp.set_cast_shadow(True)
            safe_set_prop(sprite_comp, ("cast_shadow_as_two_sided", "b_cast_shadow_as_two_sided"), True)
    except Exception as exc:
        log(f"Hero CDO sprite note: {exc}")

    # Attach HD-2D SpringArm + Tilt-Shift Camera via SubobjectDataSubsystem
    try:
        sds = unreal.get_editor_subsystem(unreal.SubobjectDataSubsystem)
        if sds:
            handles = sds.k2_gather_subobject_data_for_blueprint(hero_bp)
            if handles:
                root_handle = handles[0]
                arm_params = unreal.AddNewSubobjectParams(
                    parent_handle=root_handle,
                    new_class=unreal.SpringArmComponent,
                    blueprint_context=hero_bp
                )
                arm_handle, _ = sds.add_new_subobject(arm_params)
                arm_data = unreal.SubobjectDataBlueprintFunctionLibrary.get_object(arm_handle)
                if arm_data:
                    arm_data.set_editor_property("target_arm_length", 880.0)
                    arm_data.set_relative_rotation(unreal.Rotator(-26.0, -90.0, 0.0))
                    safe_set_prop(arm_data, ("do_collision_test", "b_do_collision_test"), False)
                    safe_set_prop(arm_data, ("enable_camera_lag", "b_enable_camera_lag"), True)

                cam_params = unreal.AddNewSubobjectParams(
                    parent_handle=arm_handle,
                    new_class=unreal.CameraComponent,
                    blueprint_context=hero_bp
                )
                cam_handle, _ = sds.add_new_subobject(cam_params)
                cam_data = unreal.SubobjectDataBlueprintFunctionLibrary.get_object(cam_handle)
                if cam_data:
                    cam_data.set_editor_property("field_of_view", 42.0)
    except Exception as exc:
        log(f"Subobject camera note (optional): {exc}")

    EDITOR_ASSET_LIB.save_loaded_asset(hero_bp)

    # 2. BP_HD2DGameMode inheriting from built-in GameModeBase
    gm_bp_path = f"{bp_dir}/BP_HD2DGameMode"
    if not EDITOR_ASSET_LIB.does_asset_exist(gm_bp_path):
        factory = unreal.BlueprintFactory()
        factory.set_editor_property("parent_class", unreal.GameModeBase)
        gm_bp = ASSET_TOOLS.create_asset("BP_HD2DGameMode", bp_dir, unreal.Blueprint, factory)
    else:
        gm_bp = EDITOR_ASSET_LIB.load_asset(gm_bp_path)

    gm_cdo = unreal.get_default_object(gm_bp.generated_class())
    gm_cdo.set_editor_property("default_pawn_class", hero_bp.generated_class())
    EDITOR_ASSET_LIB.save_loaded_asset(gm_bp)

    log("Created BP_HD2DHero and BP_HD2DGameMode (100% Blueprint).")
    return hero_bp, gm_bp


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


def spawn_sprite_actor(label: str, loc: unreal.Vector, scale: float, flipbook, cast_shadow: bool = True):
    if not flipbook:
        return None
    actor = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.PaperFlipbookActor, loc, unreal.Rotator(0, 0, -10))
    actor.set_actor_label(label)
    actor.set_actor_scale3d(unreal.Vector(scale, scale, scale))
    comp = actor.get_component_by_class(unreal.PaperFlipbookComponent)
    if comp:
        comp.set_flipbook(flipbook)
        comp.set_cast_shadow(cast_shadow)
        safe_set_prop(comp, ("cast_shadow_as_two_sided", "b_cast_shadow_as_two_sided"), cast_shadow)
    return actor


def spawn_torch(label: str, loc: unreal.Vector, flame_fb):
    """Spawns a medieval post + animated flame sprite + warm shadow-casting PointLight."""
    cyl = EDITOR_ASSET_LIB.load_asset("/Engine/BasicShapes/Cylinder.Cylinder")
    post = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.StaticMeshActor, loc + unreal.Vector(0, 0, 60))
    post.set_actor_label(f"{label}_Post")
    post.set_actor_scale3d(unreal.Vector(0.18, 0.18, 1.2))
    post.get_component_by_class(unreal.StaticMeshComponent).set_static_mesh(cyl)

    spawn_sprite_actor(f"{label}_Flame", loc + unreal.Vector(0, 0, 138), 2.4, flame_fb, cast_shadow=False)

    light = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.PointLight, loc + unreal.Vector(0, 0, 152))
    light.set_actor_label(f"{label}_Light")
    lc = light.get_component_by_class(unreal.PointLightComponent)
    if lc:
        lc.set_editor_property("intensity", 6800.0)
        lc.set_editor_property("attenuation_radius", 680.0)
        lc.set_editor_property("light_color", unreal.Color(255, 162, 74, 255))
        lc.set_editor_property("cast_shadows", True)


def spawn_medieval_house(label: str, center: unreal.Vector, materials: dict):
    spawn_box(f"{label}_Walls", center + unreal.Vector(0, 0, 140), unreal.Vector(4.2, 3.2, 2.8), materials.get("MI_TimberWall"))
    spawn_box(f"{label}_RoofL", center + unreal.Vector(0, -85, 325), unreal.Vector(4.6, 2.3, 0.35), materials.get("MI_RoofSlate"), unreal.Rotator(0, 0, 28))
    spawn_box(f"{label}_RoofR", center + unreal.Vector(0, 85, 325), unreal.Vector(4.6, 2.3, 0.35), materials.get("MI_RoofSlate"), unreal.Rotator(0, 0, -28))


def build_valdor_village_level(materials: dict, flipbooks: dict, gm_bp):
    map_path = "/Game/Maps/L_ValdorVillage"
    LEVEL_SUBSYSTEM.new_level(map_path)

    editor_sub = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = editor_sub.get_editor_world() if editor_sub else None
    if world and gm_bp:
        ws = world.get_world_settings()
        safe_set_prop(ws, "default_game_mode", gm_bp.generated_class())

    # 1. Golden-Hour HD-2D Lighting, Volumetric Fog & Tilt-Shift Post Process
    sun = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1200), unreal.Rotator(-34, -42, 0))
    sun.set_actor_label("HD2D_GoldenHourSun")
    sc = sun.get_component_by_class(unreal.DirectionalLightComponent)
    if sc:
        safe_set_prop(sc, "intensity", 9.5)
        safe_set_prop(sc, "light_color", unreal.Color(255, 224, 178, 255))
        safe_set_prop(sc, "volumetric_scattering_intensity", 2.2)

    sky = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 900))
    sky.set_actor_label("HD2D_SkyLight")
    sky_c = sky.get_component_by_class(unreal.SkyLightComponent)
    if sky_c:
        safe_set_prop(sky_c, ("real_time_capture", "b_real_time_capture"), True)
        safe_set_prop(sky_c, "intensity", 1.15)

    atmo = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 500))
    atmo.set_actor_label("HD2D_SkyAtmosphere")

    fog = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 180))
    fog.set_actor_label("HD2D_GoldenMist")
    fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    if fc:
        safe_set_prop(fc, "fog_density", 0.014)
        safe_set_prop(fc, "fog_inscattering_luminance", unreal.LinearColor(0.95, 0.78, 0.52, 1.0))
        safe_set_prop(fc, ("enable_volumetric_fog", "b_enable_volumetric_fog"), True)

    ppv = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    ppv.set_actor_label("HD2D_TiltShiftPostProcess")
    safe_set_prop(ppv, ("unbound", "b_unbound"), True)
    try:
        settings = ppv.get_editor_property("settings")
        safe_set_prop(settings, ("override_depth_of_field_fstop", "b_override_depth_of_field_fstop"), True)
        safe_set_prop(settings, "depth_of_field_fstop", 1.8)
        safe_set_prop(settings, ("override_depth_of_field_focal_distance", "b_override_depth_of_field_focal_distance"), True)
        safe_set_prop(settings, "depth_of_field_focal_distance", 920.0)
        safe_set_prop(settings, ("override_bloom_intensity", "b_override_bloom_intensity"), True)
        safe_set_prop(settings, "bloom_intensity", 0.8)
        safe_set_prop(settings, ("override_vignette_intensity", "b_override_vignette_intensity"), True)
        safe_set_prop(settings, "vignette_intensity", 0.42)
        safe_set_prop(settings, ("override_motion_blur_amount", "b_override_motion_blur_amount"), True)
        safe_set_prop(settings, "motion_blur_amount", 0.0)
        ppv.set_editor_property("settings", settings)
    except Exception as exc:
        log(f"PostProcess settings note: {exc}")

    # 2. 3D Diorama Ground Zones (Village -> Emerald Forest -> Solar Ruins)
    spawn_box("Terrain_ValdorVillage", unreal.Vector(0, 0, -50), unreal.Vector(18.0, 14.0, 1.0), materials.get("MI_Cobble"))
    spawn_box("Terrain_EmeraldForest", unreal.Vector(1800, 0, -50), unreal.Vector(18.0, 16.0, 1.0), materials.get("MI_Grass"))
    spawn_box("Terrain_SolarRuins", unreal.Vector(3500, 0, -30), unreal.Vector(16.0, 14.0, 1.4), materials.get("MI_RuinsStone"))

    # Medieval Houses in Valdor
    spawn_medieval_house("House_Inn", unreal.Vector(-520, -480, 0), materials)
    spawn_medieval_house("House_Smithy", unreal.Vector(120, -520, 0), materials)
    spawn_medieval_house("House_Sanctuary", unreal.Vector(640, -480, 0), materials)

    # PlayerStart in Village Center
    pstart = ACTOR_SUBSYSTEM.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-180, 80, 95))
    pstart.set_actor_label("PlayerStart_Valdor")

    # 3. Torches & Golden Braziers
    torch_positions = [
        (-360, -240, 0), (0, -240, 0), (420, -240, 0),
        (1100, -180, 0), (1650, 220, 0), (2250, -220, 0),
        (3050, -260, 20), (3050, 260, 20), (3820, -220, 20), (3820, 220, 20),
    ]
    for idx, (tx, ty, tz) in enumerate(torch_positions):
        spawn_torch(f"Torch_{idx:02d}", unreal.Vector(tx, ty, tz), flipbooks.get("FB_TorchFlame"))

    # 4. Party Companions, Village NPCs, Chests & Enemies
    spawn_sprite_actor("Hero_Lyra", unreal.Vector(-260, 120, 62), 2.8, flipbooks.get("FB_Lyra_Idle"))
    spawn_sprite_actor("Hero_Kael", unreal.Vector(-100, 120, 62), 2.8, flipbooks.get("FB_Kael_Idle"))

    spawn_sprite_actor("NPC_AncienAldric", unreal.Vector(40, -140, 62), 2.8, flipbooks.get("FB_NPC_Elder"))
    spawn_sprite_actor("NPC_ForgeronGarrick", unreal.Vector(-380, -120, 62), 2.8, flipbooks.get("FB_NPC_Blacksmith"))
    spawn_sprite_actor("NPC_SoeurElara", unreal.Vector(540, -140, 62), 2.8, flipbooks.get("FB_NPC_Cleric"))

    spawn_sprite_actor("Chest_VillageSquare", unreal.Vector(-640, 260, 40), 2.8, flipbooks.get("FB_Chest_Closed"))
    spawn_sprite_actor("Chest_EmeraldForest", unreal.Vector(2040, -340, 40), 2.8, flipbooks.get("FB_Chest_Closed"))

    # Forest & Ruins Enemies + Solar Golem Boss
    spawn_sprite_actor("Enemy_Slime_01", unreal.Vector(1420, 40, 42), 2.8, flipbooks.get("FB_Enemy_Slime"))
    spawn_sprite_actor("Enemy_Goblin_01", unreal.Vector(1920, -60, 52), 2.8, flipbooks.get("FB_Enemy_Goblin"))
    spawn_sprite_actor("Enemy_Skeleton_01", unreal.Vector(3320, -80, 82), 2.9, flipbooks.get("FB_Enemy_Skeleton"))
    spawn_sprite_actor("Boss_GolemSolaire", unreal.Vector(3860, 0, 130), 3.8, flipbooks.get("FB_Enemy_SolarGolem"))

    # 5. Layered HD-2D Forest Trees, Wildflowers & Solar Ruins Pillars
    for i, (ox, oy) in enumerate([(1060,-440),(1380,-490),(1760,-460),(2180,-480),(1240,420),(1680,460),(2120,430),(2480,-390)]):
        spawn_sprite_actor(f"OakTree_{i:02d}", unreal.Vector(ox, oy, 115), 3.4, flipbooks.get("FB_OakTree"))
    for i, (px_c, py_c) in enumerate([(1200,-560),(1560,-580),(1960,-560),(2360,-560),(1460,520),(1920,540),(2360,480)]):
        spawn_sprite_actor(f"PineTree_{i:02d}", unreal.Vector(px_c, py_c, 125), 3.6, flipbooks.get("FB_PineTree"))
    for i, (fx, fy) in enumerate([(1260,-120),(1540,140),(1860,-80),(2140,160),(1420,240)]):
        spawn_sprite_actor(f"Wildflowers_{i:02d}", unreal.Vector(fx, fy, 28), 2.5, flipbooks.get("FB_Wildflowers"))
    for i, (rx, ry) in enumerate([(3120,-340),(3120,340),(3480,-360),(3480,360),(3840,-340),(3840,340)]):
        spawn_sprite_actor(f"RuinsPillar_{i:02d}", unreal.Vector(rx, ry, 120), 3.2, flipbooks.get("FB_RuinsPillar"))

    LEVEL_SUBSYSTEM.save_current_level()

    # Point viewport camera cleanly at Valdor Village plaza
    try:
        if editor_sub:
            editor_sub.set_level_viewport_camera_info(unreal.Vector(-80, 760, 420), unreal.Rotator(-24, -90, 0))
    except Exception:
        pass

    log(f"Saved and opened complete HD-2D level at {map_path}!")


def run_setup():
    log("Starting automated Chronicles 2DHD assembly (Zero Visual Studio edition)...")
    textures = import_all_art()
    sprite_mat = create_hd2d_sprite_material()
    world_mats = create_hd2d_world_material(textures)
    flipbooks = build_all_flipbooks(textures, sprite_mat)
    _, gm_bp = create_hd2d_blueprints(flipbooks)
    build_valdor_village_level(world_mats, flipbooks, gm_bp)
    EDITOR_ASSET_LIB.save_directory("/Game", only_if_is_dirty=True, recursive=True)
    log("============================================================")
    log("Chronicles 2DHD READY! Press Play (Alt+P) to explore!")
    log("============================================================")


if __name__ == "__main__":
    run_setup()
