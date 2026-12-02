"""
Auto-runs Chronicles 2DHD setup ONCE on first project launch inside Unreal Editor,
once the Asset Registry finishes booting — zero manual steps required!
"""

import os
import sys
import unreal

_tick_handle = None
_tick_counter = 0


def _on_editor_tick(_delta_seconds):
    global _tick_handle, _tick_counter
    _tick_counter += 1

    # Wait ~30 editor ticks so AssetRegistry & Viewport are fully initialized
    if _tick_counter < 30:
        return

    asset_registry = unreal.AssetRegistryHelpers.get_asset_registry()
    if asset_registry and asset_registry.is_loading_assets():
        return

    if _tick_handle is not None:
        unreal.unregister_slate_post_tick_callback(_tick_handle)
        _tick_handle = None

    if unreal.EditorAssetLibrary.does_asset_exist("/Game/Maps/L_ValdorVillage"):
        unreal.log("[Chronicles2DHD] L_ValdorVillage already exists. Opening map...")
        try:
            unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level("/Game/Maps/L_ValdorVillage")
        except Exception:
            pass
        return

    scripts_dir = os.path.join(unreal.Paths.project_dir(), "Scripts")
    if scripts_dir not in sys.path:
        sys.path.insert(0, scripts_dir)

    try:
        import SetupHD2DProject
        SetupHD2DProject.run_setup()
    except Exception as exc:
        unreal.log_error(f"[Chronicles2DHD] Auto-setup failed: {exc}")


_tick_handle = unreal.register_slate_post_tick_callback(_on_editor_tick)
