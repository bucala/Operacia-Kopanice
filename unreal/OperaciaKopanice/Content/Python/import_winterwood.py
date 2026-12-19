"""Replace the Winterwood mesh only. Keep the project's PBR graph and textures."""
from pathlib import Path
import unreal as ue

root = '/Game/Kopanice/Supplied/CabinAlt'
tools = ue.AssetToolsHelpers.get_asset_tools()
name = 'SM_OK_CabinAlt'
source = Path(ue.Paths.project_saved_dir())/'TerrainReview'/(name+'.fbx')
assert source.is_file()
material = ue.load_asset(root+'/M_CabinAlt')
assert material
task = ue.AssetImportTask()
task.filename = str(source)
task.destination_path = root
task.destination_name = name
task.automated = True
task.replace_existing = True
task.save = False
options = ue.FbxImportUI()
options.import_mesh = True
options.import_materials = False
options.import_textures = False
options.import_as_skeletal = False
options.automated_import_should_detect_type = False
options.mesh_type_to_import = ue.FBXImportType.FBXIT_STATIC_MESH
options.static_mesh_import_data.combine_meshes = True
options.static_mesh_import_data.generate_lightmap_u_vs = False
options.static_mesh_import_data.auto_generate_collision = False
options.static_mesh_import_data.build_nanite = True
task.options = options
tools.import_asset_tasks([task])
mesh = ue.load_asset(root+'/'+name)
bounds = mesh.get_bounds()
ue.log('OK_HOUSE %s' % bounds)
assert abs(bounds.box_extent.x*2 - 720) < 10, 'Check FBX centimetre conversion'
assert len(mesh.get_editor_property('static_materials')) == 1
mesh.set_material(0, material)
settings = mesh.get_editor_property('nanite_settings')
settings.enabled = True
settings.fallback_relative_error = .15
mesh.set_editor_property('nanite_settings', settings)
assert ue.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)
