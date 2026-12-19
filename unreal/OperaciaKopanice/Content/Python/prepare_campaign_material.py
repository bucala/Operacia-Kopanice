"""Derive neutral forest snow without Mission 1's world-space river mask."""
import runpy
from pathlib import Path
import unreal as ue

library = ue.EditorAssetLibrary
path = '/Game/Kopanice/WinterGround/M_ForestSnow'
material = ue.load_asset(path) if library.does_asset_exist(path) else library.duplicate_asset(
    '/Game/Kopanice/WinterGround/M_Snow', path)
if not material:
    raise RuntimeError('Forest snow material could not be created')
# A fresh duplicate can inherit the viaduct-only bank displacement.
lib = ue.MaterialEditingLibrary
offset = lib.get_material_property_input_node(material, ue.MaterialProperty.MP_WORLD_POSITION_OFFSET)
if offset:
    lib.delete_material_expression(material, offset)
    lib.recompile_material(material)
    library.save_loaded_asset(material, only_if_is_dirty=False)
# Apply the shared powder and normal code after creating the campaign copy.
runpy.run_path(str(Path(ue.Paths.project_content_dir()) / 'Python/refine_surface_transitions.py'))
for name in ('CabinAlt', 'CommandVan', 'Forest'):
    mat = ue.load_asset('/Game/Kopanice/Supplied/{0}/M_{0}'.format(name))
    if not mat:
        raise RuntimeError('Missing campaign material: ' + name)
    ue.MaterialEditingLibrary.set_material_usage(mat, ue.MaterialUsage.MATUSAGE_NANITE)
    if name == 'Forest':
        ue.MaterialEditingLibrary.set_material_usage(mat, ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    ue.MaterialEditingLibrary.recompile_material(mat)
    library.save_loaded_asset(mat, only_if_is_dirty=False)
    ue.log('OK_CAMPAIGN_MATERIAL: saved usage flags ' + name)
