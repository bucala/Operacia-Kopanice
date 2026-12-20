"""Run once to export terrain heights, then with -OKImportPaving after Blender."""
from pathlib import Path
import unreal as ue

root='/Game/Kopanice/WinterGround'
source=Path(ue.Paths.project_saved_dir())/'TerrainReview'
source.mkdir(exist_ok=True)
tools=ue.AssetToolsHelpers.get_asset_tools()
if '-OKImportPaving' not in ue.SystemLibrary.get_command_line():
    asset=ue.load_asset(root+'/SM_OK_WinterGround')
    lod=ue.GeometryScriptMeshReadLOD()
    lod.lod_type=ue.GeometryScriptLODType.SOURCE_MODEL
    mesh,result=ue.GeometryScript_AssetUtils.copy_mesh_from_static_mesh_v2(
        asset,ue.DynamicMesh(),ue.GeometryScriptCopyMeshFromAssetOptions(),lod)
    assert result==ue.GeometryScriptOutcomePins.SUCCESS
    _,positions,_=ue.GeometryScript_MeshQueries.get_all_vertex_positions(mesh,True)
    points=ue.GeometryScript_List.convert_vector_list_to_array(positions)
    assert len(points)==401*401
    with (source/'heights.csv').open('w') as stream:
        for point in points:
            print(round(point.x),round(point.y),round(point.z,4),sep=',',file=stream)
else:
    for name,material in [('SM_OK_WinterCobbles','M_Stone'),('SM_OK_WoodenPaths','M_PlankPath')]:
        mat=ue.load_asset(root+'/'+material)
        assert mat and (source/(name+'.fbx')).is_file()
        task=ue.AssetImportTask()
        task.filename=str(source/(name+'.fbx'))
        task.destination_path=root
        task.destination_name=name
        task.automated=True
        task.replace_existing=True
        task.save=True
        options=ue.FbxImportUI()
        options.import_mesh=True
        options.import_materials=False
        options.import_textures=False
        options.import_as_skeletal=False
        options.automated_import_should_detect_type=False
        options.mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH
        options.static_mesh_import_data.combine_meshes=True
        options.static_mesh_import_data.generate_lightmap_u_vs=False
        options.static_mesh_import_data.auto_generate_collision=False
        # Keep the shallow terrain/cobble surface exact. Detailed supplied buildings
        # still use Nanite; these modest terrain meshes do not need cluster reduction.
        options.static_mesh_import_data.build_nanite=False
        task.options=options
        tools.import_asset_tasks([task])
        mesh=ue.load_asset(root+'/'+name)
        assert isinstance(mesh,ue.StaticMesh),name
        settings=mesh.get_editor_property('nanite_settings')
        settings.enabled=False
        mesh.set_editor_property('nanite_settings',settings)
        mesh.set_material(0,mat)
        assert ue.EditorAssetLibrary.save_loaded_asset(mesh,only_if_is_dirty=False)
        ue.log('OK_GROUND_BOUNDS %s %s'%(name,mesh.get_bounds()))
