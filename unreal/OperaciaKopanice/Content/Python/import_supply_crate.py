"""Import the Blender chest and assign the shared timber and iron finishes."""
from pathlib import Path
import unreal as ue

root = '/Game/Kopanice/WinterGround'
tools = ue.AssetToolsHelpers.get_asset_tools()
name = 'SM_OK_SupplyCrate'
source = Path(ue.Paths.project_saved_dir())/'TerrainReview'/(name+'.fbx')
assert source.is_file()
wood = ue.load_asset(root+'/M_Wood')
assert wood
if ue.EditorAssetLibrary.does_asset_exist(root+'/M_BlackIron'):
    iron = ue.load_asset(root+'/M_BlackIron')
else:
    iron = tools.create_asset('M_BlackIron', root, ue.Material, ue.MaterialFactoryNew())
    edit = ue.MaterialEditingLibrary
    for i, (prop, value) in enumerate([(ue.MaterialProperty.MP_BASE_COLOR, .085),
                                       (ue.MaterialProperty.MP_METALLIC, .72),
                                       (ue.MaterialProperty.MP_ROUGHNESS, .52)]):
        node = edit.create_material_expression(iron, ue.MaterialExpressionConstant, -340, i*160)
        node.set_editor_property('r', value)
        assert edit.connect_material_property(node, '', prop)
ue.MaterialEditingLibrary.set_material_usage(iron, ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
ue.MaterialEditingLibrary.recompile_material(iron)
assert ue.EditorAssetLibrary.save_loaded_asset(iron, only_if_is_dirty=False)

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
ue.log('OK_CHEST %s %s' % (mesh.get_bounds(), slots))
assert [str(slot.get_editor_property('material_slot_name')) for slot in slots] == ['Wood', 'Iron']
mesh.set_material(0, wood)
mesh.set_material(1, iron)
assert ue.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)
