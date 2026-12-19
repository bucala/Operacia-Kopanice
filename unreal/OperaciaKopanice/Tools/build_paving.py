"""Blender background build. Pass the UE terrain export directory after --."""
import csv
import math
import random
import sys
from pathlib import Path
import bpy

folder = Path(sys.argv[sys.argv.index('--') + 1])
with (folder / 'heights.csv').open() as stream:
    heights = {(int(x), int(y)): float(z) for x, y, z in csv.reader(stream)}
assert len(heights) == 401 * 401
rng = random.Random(1944)
bpy.ops.wm.read_factory_settings(use_empty=True)
vertices, faces = [], []


def ground(x, y):
    i, j = math.floor(x / 30) * 30, math.floor(y / 30) * 30
    u, v = (x - i) / 30, (y - j) / 30
    south = heights[i, j] * (1-u) + heights[i+30, j] * u
    north = heights[i, j+30] * (1-u) + heights[i+30, j+30] * u
    return south * (1-v) + north * v


def export(name):
    data = bpy.data.meshes.new(name)
    data.from_pydata([(x/100, -y/100, z/100) for x,y,z in vertices], [],
                     [tuple(reversed(f)) for f in faces])
    data.update()
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(folder / (name+'.fbx')), use_selection=True,
                             mesh_smooth_type='FACE', axis_forward='-Y', axis_up='Z', bake_anim=False)
    print(name, len(vertices), len(faces))
    vertices.clear()
    faces.clear()


roads = [[(-1300,1260),(540,1260),(790,760),(1450,720),(1620,180),(2800,-400)],
         [(540,1260),(400,780),(300,450)], [(1450,720),(1660,1260),(2500,1600)],
         [(900,450),(900,990)], [(1260,450),(1260,990)]]


def distance(x,y):
    best = math.inf
    for route in roads:
        for (ax,ay),(bx,by) in zip(route,route[1:]):
            dx,dy = bx-ax,by-ay
            t = max(0,min(1,((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy)))
            best = min(best,math.hypot(x-ax-t*dx,y-ay-t*dy))
    return best


def rounded(v):
    return math.copysign(abs(v)**.58,v)


# Irregular courses, rounded shoulders and shallow crowns, in centimetres.
y = -640
while y < 1860:
    depth = rng.uniform(19,25)
    x = -1480 + rng.uniform(-18,18)
    while x < 2980:
        width = rng.uniform(21,34)
        x += width
        d = distance(x,y)
        if d > rng.uniform(112,153) or 950 < x < 1210 or (90<x<810 and -90<y<630):
            continue
        w,h = width*.465,depth*.455
        # The advancing course start determines the centre of this stone.
        cx = x-width/2
        cy = y+depth/2
        edge = max(0,(d-65)/80)
        lift = rng.uniform(1.35,2.4)-2.7*edge
        base = len(vertices)
        for k in range(10):
            a = math.tau*k/10 + .14
            dx = w*rounded(math.cos(a))*rng.uniform(.94,1.04)
            dy = h*rounded(math.sin(a))*rng.uniform(.94,1.04)
            for scale, dz in [(1,-2),(.84,lift-.38)]:
                px,py = cx+dx*scale,cy+dy*scale
                vertices.append((px,py,ground(px,py)+dz))
        vertices.append((cx,cy,ground(cx,cy)+lift))
        for k in range(10):
            a,b = base+2*k,base+2*((k+1)%10)
            faces.extend([(a,b,b+1,a+1),(a+1,b+1,base+20)])
    y += depth
export('SM_OK_WinterCobbles')

for cx,cy,degrees in [(180,1080,12),(540,1440,-8),(1440,900,22),(1620,360,-12),(1800,1080,10)]:
    a = math.radians(degrees)
    for plank in range(7):
        px = (plank-3)*20
        half = rng.uniform(77,86)
        top = rng.uniform(4.4,5.1)
        # Subdivide along the grain so uneven snow cannot swallow the board.
        for j in range(9):
            dy = half*(j/4-1)
            base = len(vertices)
            for dx,dz in [(-9,-1),(9,-1),(9,top-.6),(8.3,top),(-8.3,top),(-9,top-.6)]:
                x = cx+(px+dx)*math.cos(a)-dy*math.sin(a)
                y = cy+(px+dx)*math.sin(a)+dy*math.cos(a)
                vertices.append((x,y,ground(x,y)+dz))
            if j:
                for k in range(5):
                    faces.append((base-6+k,base+k,base+k+1,base-5+k))
            if j in (0,8):
                cap = tuple(range(base,base+6))
                faces.append(cap if j==0 else cap[::-1])
export('SM_OK_WoodenPaths')
