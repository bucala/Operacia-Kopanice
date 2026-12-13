"""Remove the square display plinth from the supplied Snowy Wooden Cabin."""
import unreal as ue

path = '/Game/Kopanice/Supplied/Cabin/SM_OK_Cabin'
asset = ue.load_asset(path)
assert isinstance(asset, ue.StaticMesh)
read = ue.GeometryScriptMeshReadLOD()
read.lod_type = ue.GeometryScriptLODType.SOURCE_MODEL
mesh, result = ue.GeometryScript_AssetUtils.copy_mesh_from_static_mesh_v2(
    asset, ue.DynamicMesh(), ue.GeometryScriptCopyMeshFromAssetOptions(), read)
assert result == ue.GeometryScriptOutcomePins.SUCCESS, result
cut_height = 42.5
bounds = ue.GeometryScript_MeshQueries.get_mesh_bounding_box(mesh)
if bounds.min.z < cut_height - .1:
    frame = ue.Transform(location=ue.Vector(0, 0, cut_height))
    options = ue.GeometryScriptMeshPlaneCutOptions()
    options.flip_cut_side = True
    options.fill_holes = False
    ue.GeometryScript_MeshBooleans.apply_mesh_plane_cut(mesh, frame, options)
    trimmed = ue.GeometryScript_MeshQueries.get_mesh_bounding_box(mesh)
    assert abs(trimmed.min.z-cut_height) < .1 and abs(trimmed.max.z-bounds.max.z) < .1, trimmed
    # Keep the existing UVs and hard edges while reducing the distributable mesh.
    ue.GeometryScript_MeshSimplification.apply_simplify_to_triangle_count(
        mesh, 220_000, ue.GeometryScriptSimplifyMeshOptions())
    write = ue.GeometryScriptMeshWriteLOD()
    _, result = ue.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(
        mesh, asset, ue.GeometryScriptCopyMeshToAssetOptions(), write)
    assert result == ue.GeometryScriptOutcomePins.SUCCESS, result
    assert asset.get_editor_property('nanite_settings').enabled
    assert ue.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)
    ue.log(f'OK_TRIMMED_CABIN {trimmed}')
