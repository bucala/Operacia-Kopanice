"""Import the field pack with olive canvas and dark hardware."""
from pathlib import Path
import unreal as ue

root = '/Game/Kopanice/WinterGround'
tools = ue.AssetToolsHelpers.get_asset_tools()
name = 'SM_OK_FieldPack'
source = Path(ue.Paths.project_saved_dir())/'TerrainReview'/(name+'.fbx')
assert source.is_file()
iron = ue.load_asset(root+'/M_BlackIron')
assert iron
if ue.EditorAssetLibrary.does_asset_exist(root+'/M_FieldCanvas'):
    canvas = ue.load_asset(root+'/M_FieldCanvas')
else:
    canvas = tools.create_asset('M_FieldCanvas', root, ue.Material, ue.MaterialFactoryNew())
    edit = ue.MaterialEditingLibrary
    tint = edit.create_material_expression(canvas, ue.MaterialExpressionConstant3Vector, -320, 0)
    tint.set_editor_property('constant', ue.LinearColor(.145, .156, .095, 1))
    rough = edit.create_material_expression(canvas, ue.MaterialExpressionConstant, -320, 170)
    rough.set_editor_property('r', .89)
    assert edit.connect_material_property(tint, '', ue.MaterialProperty.MP_BASE_COLOR)
    assert edit.connect_material_property(rough, '', ue.MaterialProperty.MP_ROUGHNESS)
    edit.recompile_material(canvas)
    assert ue.EditorAssetLibrary.save_loaded_asset(canvas, only_if_is_dirty=False)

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
options.static_mesh_import_data.build_nanite = False
task.options = options
tools.import_asset_tasks([task])
mesh = ue.load_asset(root+'/'+name)
slots = mesh.get_editor_property('static_materials')
ue.log('OK_PACK %s %s' % (mesh.get_bounds(), slots))
assert [str(slot.get_editor_property('material_slot_name')) for slot in slots] == ['Canvas', 'Iron']
mesh.set_material(0, canvas)
mesh.set_material(1, iron)
assert ue.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)
