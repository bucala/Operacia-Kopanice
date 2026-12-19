"""Run in Blender with Winterwood_Cabin open. Supply the output folder after --."""
import sys
from pathlib import Path
import bpy
import numpy as np

obj, = [o for o in bpy.context.scene.objects if o.type == 'MESH']
bpy.context.view_layer.objects.active = obj
bpy.ops.object.select_all(action='DESELECT')
obj.select_set(True)
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
vertices = obj.data.vertices
xyz = np.empty((len(vertices), 3), dtype=np.float32)
vertices.foreach_get('co', xyz.ravel())
low, high = xyz.min(axis=0), xyz.max(axis=0)
xyz -= [(low[0]+high[0])/2, (low[1]+high[1])/2, low[2]]
xyz *= 7.2/(high[0]-low[0])
vertices.foreach_set('co', xyz.ravel())
obj.data.update()
# Dense tree branches otherwise consume nearly all of the collapse budget.
shell = obj.vertex_groups.new(name='House')
core = (np.abs(xyz[:, 0]) < 2.45) & (np.abs(xyz[:, 1]) < 2.15) & (xyz[:, 2] > .55)
shell.add(np.flatnonzero(core).tolist(), 1., 'REPLACE')
modifier = obj.modifiers.new('Preserve roof and windows', 'DECIMATE')
modifier.vertex_group = shell.name
modifier.invert_vertex_group = True
modifier.vertex_group_factor = 25
modifier.ratio = min(1., 340000 / len(obj.data.polygons))
bpy.ops.object.modifier_apply(modifier=modifier.name)
obj.vertex_groups.clear()
modifier = obj.modifiers.new('Final budget', 'DECIMATE')
modifier.ratio = min(1., 400000 / len(obj.data.polygons))
bpy.ops.object.modifier_apply(modifier=modifier.name)

obj.name = 'SM_OK_CabinAlt'
bpy.context.scene.unit_settings.scale_length = 1.
folder = Path(sys.argv[sys.argv.index('--')+1])
folder.mkdir(parents=True, exist_ok=True)
print('OK_HOUSE', obj.dimensions[:], len(obj.data.polygons))
bpy.ops.export_scene.fbx(filepath=str(folder / (obj.name+'.fbx')), use_selection=True,
                         mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z', bake_anim=False)
