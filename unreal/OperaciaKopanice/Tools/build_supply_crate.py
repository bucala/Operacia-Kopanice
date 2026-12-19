"""Build the winter supply chest in Blender. Pass the FBX directory after --."""
import sys
from pathlib import Path
import bpy

folder = Path(sys.argv[sys.argv.index('--') + 1])
folder.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
wood, iron = (bpy.data.materials.new(name) for name in ('Wood', 'Iron'))
parts = []


def part(x, y, z, w, d, h, material=wood):
    bpy.ops.mesh.primitive_cube_add(size=1, location=(x/100, y/100, z/100))
    obj = bpy.context.object
    obj.dimensions = (w/100, d/100, h/100)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.data.materials.append(material)
    edge = obj.modifiers.new('Worn edges', 'BEVEL')
    edge.width = .0035 if material == wood else .0012
    bpy.ops.object.modifier_apply(modifier=edge.name)
    parts.append(obj)


for i in range(5):
    part(0, (i-2)*9.6, 21, 58, 9.42, 3)
for i in range(4):
    part(0, 0, -16.8+i*10.4, 56, 48, 10.25)
for side in (-1, 1):
    for z in (-18, 15.5):
        part(0, side*24.75, z, 58, 1.5, 6)
        part(side*28.75, 0, z, 1.5, 48, 6)
    part(side*29, 0, 7, 2, 20, 3)
    part(0, side*25.55, 17, 7, .85, 11, iron)
    part(0, side*25.65, 14, 3, 1.4, 2, iron)
    part(side*20, 0, 23, 3.6, 51, 1, iron)
    for face in (-1, 1):
        part(side*20, face*25.65, .75, 3.6, .7, 44.5, iron)
        part(side*20, face*24.75, -1, 4, 1.5, 27)
        for z in (-18, 15.5):
            part(side*20, face*26, z, 1.5, .7, 1.5, iron)

bpy.ops.object.select_all(action='SELECT')
bpy.context.view_layer.objects.active = parts[0]
bpy.ops.object.join()
bpy.ops.object.origin_set(type='ORIGIN_CURSOR')
name = 'SM_OK_SupplyCrate'
parts[0].name = name
bpy.ops.object.editmode_toggle()
bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.uv.smart_project(island_margin=.003)
bpy.ops.object.editmode_toggle()
bpy.ops.export_scene.fbx(filepath=str(folder / (name+'.fbx')), use_selection=True,
                         mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z', bake_anim=False)
