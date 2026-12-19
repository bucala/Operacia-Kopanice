"""Build the canvas field pack in Blender. Pass the FBX directory after --."""
import sys
from pathlib import Path
import bpy

folder = Path(sys.argv[sys.argv.index('--') + 1])
folder.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
canvas, iron = (bpy.data.materials.new(name) for name in ('Canvas', 'Iron'))
parts = []


def part(x, y, z, w, d, h, material=canvas):
    bpy.ops.mesh.primitive_cube_add(size=1, location=(x/100, y/100, z/100))
    obj = bpy.context.object
    obj.dimensions = (w/100, d/100, h/100)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.data.materials.append(material)
    edge = obj.modifiers.new('Worn edges', 'BEVEL')
    edge.segments = 3
    edge.width = .014 if material == canvas else .0012
    bpy.ops.object.modifier_apply(modifier=edge.name)
    parts.append(obj)


# Rear face points along -X. The pivot sits at the centre of the back panel.
part(-7, 0, 0, 15, 33, 35)
part(-14.6, 0, 10, 4, 34, 12)
part(-15.5, 0, -6, 6, 22, 16)
part(-18, 0, -1, 2, 23, 6)
for side in (-1, 1):
    part(-7, 17*side, -4, 12, 6, 19)
    part(-7, 17*side, 4, 13, 7, 5)
    y = side*8
    part(-8, y, 17.4, 16, 3, 1, iron)
    part(-16.9, y, 9.5, 1, 3, 16, iron)
    part(-19.1, y, -6, 1, 3, 17, iron)
    for z in (-3, 1):
        part(-19.8, y, z, 1, 5, .8)
    for dy in (-2, 2):
        part(-19.8, y+dy, -1, 1, .8, 4)

bpy.ops.object.select_all(action='SELECT')
bpy.context.view_layer.objects.active = parts[0]
bpy.ops.object.join()
bpy.ops.object.origin_set(type='ORIGIN_CURSOR')
name = 'SM_OK_FieldPack'
parts[0].name = name
bpy.ops.object.editmode_toggle()
bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.uv.smart_project(island_margin=.003)
bpy.ops.object.editmode_toggle()
bpy.ops.export_scene.fbx(filepath=str(folder / (name+'.fbx')), use_selection=True,
                         mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z', bake_anim=False)
