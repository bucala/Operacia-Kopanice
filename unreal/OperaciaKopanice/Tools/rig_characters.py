"""Blender: derive lightweight skinned meshes from the reviewed FBX sources.

blender -b --python rig_characters.py -- <Supplied directory> <output directory>
Original meshes and textures are left intact. Coordinates are metres, facing +X.
"""
import bpy
import json
import sys
from pathlib import Path

source, output = map(Path, sys.argv[sys.argv.index('--') + 1:])
output.mkdir(parents=True, exist_ok=True)
report = []
for name in ('Partisan', 'Officer'):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(source/name/('SM_OK_'+name+'.fbx')))
    obj = next(o for o in bpy.context.scene.objects if o.type == 'MESH')
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    original = len(obj.data.polygons)
    reduction = obj.modifiers.new('Runtime topology', 'DECIMATE')
    reduction.ratio = min(1.0, 28000 / original)
    bpy.ops.object.modifier_apply(modifier=reduction.name)
    coords = [v.co for v in obj.data.vertices]
    minimum = min(v.z for v in coords)
    height = max(v.z for v in coords)-minimum
    for v in obj.data.vertices:
        v.co.z -= minimum
        v.co *= 1.8 / height
    # The scanned FBX origins are outside the anatomical centre. Align the
    # waist and straighten the asymmetric boot stance into the shared bind pose.
    partisan = name == 'Partisan'
    for v in obj.data.vertices:
        point = v.co
        point.x -= .18 if partisan else .29
        point.y -= .23 if partisan else .01
        lower = 1.0 - min(1., max(0., (point.z - .12) / .64))
        lower = lower * lower * (3 - 2 * lower)
        if partisan:
            point.x += lower * (.10 if point.y > 0 else .025)
            point.y *= 1 - .30 * lower
        else:
            side = max(-1., min(1., point.y / .11))
            point.x += lower * (.055 - .09 * side)
            point.y -= .025 * lower
    bones = [('root', None, (0,0,0), (0,0,.1)),
             ('pelvis', 'root', (0,0,.91), (0,0,1.1)),
             ('chest', 'pelvis', (0,0,1.1), (0,0,1.48)),
             ('head', 'chest', (0,0,1.48), (0,0,1.77))]
    for side, sign in [('l',1), ('r',-1)]:
        bones += [(f'thigh_{side}', 'pelvis', (0,.105*sign,.91), (0,.12*sign,.48)),
                  (f'calf_{side}', f'thigh_{side}', (0,.12*sign,.48), (0,.13*sign,.10)),
                  (f'foot_{side}', f'calf_{side}', (0,.13*sign,.10), (.17,.13*sign,.05)),
                  (f'arm_{side}', 'chest', (0,.22*sign,1.43), (0,.29*sign,1.12)),
                  (f'forearm_{side}', f'arm_{side}', (0,.29*sign,1.12), (.02,.31*sign,.84))]
    arm_data = bpy.data.armatures.new('OK_Humanoid')
    rig = bpy.data.objects.new('OK_Rig', arm_data)
    bpy.context.collection.objects.link(rig)
    bpy.context.view_layer.objects.active = rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    for bone_name, parent, head, tail in bones:
        bone = arm_data.edit_bones.new(bone_name)
        bone.head, bone.tail = head, tail
        if parent:
            bone.parent = arm_data.edit_bones[parent]
    bpy.ops.object.mode_set(mode='OBJECT')
    groups = {b[0]: obj.vertex_groups.new(name=b[0]) for b in bones}
    def smooth(lo, hi, value):
        t = min(1., max(0., (value - lo) / (hi - lo)))
        return t*t*(3-2*t)

    for vertex in obj.data.vertices:
        x, y, z = vertex.co
        weights = {}
        def add(bone, amount):
            if amount > .0001:
                weights[bone] = amount

        side = 'l' if y >= 0 else 'r'
        # Keep the hands and their equipment together below the sleeve cuff.
        outer = smooth(.18, .252, abs(y))
        arm = outer * (1-smooth(1.33, 1.49, z)) * smooth(.40, .60, z)
        elbow = smooth(1.04, 1.20, z)
        add('arm_'+side, arm*elbow)
        add('forearm_'+side, arm*(1-elbow))
        torso = smooth(.69, .94, z)
        chest = smooth(.94, 1.18, z)
        head = smooth(1.43, 1.56, z)
        add('head', (1-arm)*head)
        add('chest', (1-arm)*chest*(1-head))
        add('pelvis', (1-arm)*torso*(1-chest))
        # Blend the centre of the greatcoat across both thighs. Each boot
        # follows only its own ankle, including the toe and heel.
        seam = .025 if partisan else .025+.145*smooth(.10,.30,z)
        left = smooth(-seam, seam, y)
        knee = smooth(.37, .59, z)
        ankle = 1-smooth(.075,.19,z)
        for suffix, influence in (('l',left),('r',1-left)):
            leg = influence*(1-arm)*(1-torso)
            add('thigh_'+suffix, leg*knee)
            add('calf_'+suffix, leg*(1-knee)*(1-ankle))
            add('foot_'+suffix, leg*ankle)
        total = sum(weights.values())
        for bone, weight in weights.items():
            groups[bone].add([vertex.index], weight/total, 'REPLACE')
    modifier=obj.modifiers.new('Humanoid skin','ARMATURE')
    modifier.object=rig
    obj.parent=rig
    obj.name='SK_OK_'+name
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    rig.select_set(True)
    bpy.context.view_layer.objects.active=rig
    bpy.ops.export_scene.fbx(filepath=str(output/(obj.name+'.fbx')),use_selection=True,
        object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=False,
        axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',path_mode='STRIP')
    bpy.ops.wm.save_as_mainfile(filepath=str(output/(name+'_Rig.blend')))
    report.append(dict(name=name,height_cm=180,source_polygons=original,
                       runtime_polygons=len(obj.data.polygons),bones=len(bones)))
    print('OK_RIG_EXPORTED',report[-1],flush=True)
(output/'character_sizes.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
