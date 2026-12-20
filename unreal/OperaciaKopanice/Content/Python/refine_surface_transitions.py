"""Refine existing terrain materials without reimporting terrain or textures."""
import unreal as ue
lib=ue.MaterialEditingLibrary
root='/Game/Kopanice/WinterGround/'
# Shared authored road centre lines, in world centimetres, match build_winter_ground.py.
segments=[(-1300,1260,540,1260),(540,1260,790,760),(790,760,1450,720),
          (1450,720,1620,180),(1620,180,2800,-400),(540,1260,400,780),
          (400,780,300,450),(1450,720,1660,1260),(1660,1260,2500,1600),
          (900,450,900,990),(1260,450,1260,990)]
road='float d=100000;\n'
for ax,ay,bx,by in segments:
    road+='{{ float2 a=float2({0},{1}), v=float2({2},{3}); d=min(d,length(P.xy-a-v*saturate(dot(P.xy-a,v)/dot(v,v)))); }}\n'.format(ax,ay,bx-ax,by-ay)

snow='''float2 q=P.xy*.004; float2 i=floor(q), f=frac(q); f=f*f*(3-2*f);
float4 h=frac(sin(float4(dot(i,float2(127.1,311.7)),dot(i+float2(1,0),float2(127.1,311.7)),dot(i+float2(0,1),float2(127.1,311.7)),dot(i+1,float2(127.1,311.7))))*43758.5453);
float n=lerp(lerp(h.x,h.y,f.x),lerp(h.z,h.w,f.x),f.y);
float drifts=.5+.5*sin(P.x*.018+P.y*.012+sin(P.y*.008)*2.1)*cos(P.y*.016);
float3 snow=lerp(float3(.59,.69,.82),float3(.89,.93,.97),.33+n*.43+drifts*.24);
'''
# Value noise and analytic XY slope. Continuous gradients avoid repeating wave bands.
powder = """
struct SnowField {
    float3 sampleField(float2 p) {
        float2 i=floor(p), u=frac(p);
        float2 f=u*u*(3-2*u);
        float4 hx=frac(float4(i.x,i.x+1,i.x,i.x+1)*.1031);
        float4 hy=frac(float4(i.y,i.y,i.y+1,i.y+1)*.0973);
        float4 mixSeed=hx*(hy+33.33)+hy*(hx+19.19);
        float4 v=frac((hx+mixSeed)*(hy+mixSeed));
        float2 rows=lerp(v.xz,v.yw,f.x);
        float2 grad=float2(lerp(v.y-v.x,v.w-v.z,f.y),rows.y-rows.x);
        return float3(lerp(rows.x,rows.y,f.y),grad*6*u*(1-u));
    }
};
SnowField field;
float pixelSpan=max(length(ddx(P.xy)),length(ddy(P.xy)));
float3 broad=field.sampleField(P.xy*float2(.009,.013));
float2 wind=float2(.8*P.x+.6*P.y,-.6*P.x+.8*P.y);
float3 ridges=field.sampleField(wind*float2(.014,.036)+broad.x*.65);
float3 crust=field.sampleField(P.xy*.093+3.1);
float fineFade=1-smoothstep(2,8,pixelSpan);
float drift=.50*broad.x+.34*ridges.x+.16*lerp(.5,crust.x,fineFade);
"""
snow_normal=powder+"""
float2 slope=broad.yz*float2(.046,.060)+crust.yz*.041*fineFade;
float2 r=ridges.yz*float2(.026,.078);
slope+=float2(.8*r.x-.6*r.y,.6*r.x+.8*r.y);
return normalize(float3(-slope,1));
"""
channel="""
float centre=1080+saturate(max(-90-P.y,P.y-1530)/600)*230*sin(P.y*.0025);
float x=P.x-centre;
float side=sign(x);
float shoal=sin(P.y*.023+side*2.7)+.58*sin(P.y*.054-side*1.6)+.35*cos(P.y*.087+side);
float away= smoothstep(122,245,abs(P.y-720));
"""
# Only displace submerged slope vertices. Keep roads, bridge and outer hills fixed.
bank_offset=channel+"""
float slopeBand=(1-smoothstep(89,112,abs(x)))*smoothstep(45,69,abs(x));
float inset=away*slopeBand*(4.5+5.5*shoal);
return float3(0,0,inset);
"""
codes={
'Wood':snow+'''
float grain=.72+.25*sin(P.x*.12+sin(P.y*.011)*2)*sin(P.x*.34+P.y*.004)+.09*sin(P.y*.043);
float dust=smoothstep(.68,.94,n+.08*sin(P.x*.021+P.y*.035));
float upward=abs(normalize(cross(ddy(P),ddx(P))).z);
float weather=.5+.5*cos(P.y*.062+sin(P.x*.074));
float3 timber=lerp(float3(.135,.092,.069),float3(.235,.175,.136),weather)*grain;
return lerp(timber,snow,dust*(.09+.66*upward));
''',
'PlankPath':snow+powder+'''
// Rotate into the nearest boardwalk's grain (layout in Tools/build_paving.py).
float2 board=0;
float nearest=1e9;
''' + ''.join('''
{{
    float2 v=P.xy-float2({},{});
    if (dot(v,v)<nearest) {{
        nearest=dot(v,v);
        float a=radians({}.0);
        board=float2(dot(v,float2(cos(a),sin(a))),dot(v,float2(-sin(a),cos(a))));
    }}
}}
'''.format(x,y,angle) for x,y,angle in
    [(180,1080,12),(540,1440,-8),(1440,900,22),(1620,360,-12),(1800,1080,10)])+'''
float id=floor((board.x+10)/20);
float lateral=board.x-20*id;
float grainCoord=lateral+1.15*sin(board.y*.054+id)+.4*sin(board.y*.16);
float grain=field.sampleField(float2(grainCoord*.74+id*13,board.y*.034)).x;
float wear=field.sampleField(board*float2(.21,.045)).x;
float3 oak=lerp(float3(.105,.074,.064),float3(.295,.233,.202),
    .28*frac(id*.618+.32)+.37*wear+.35*lerp(.5,grain,1-smoothstep(.55,2.4,pixelSpan)));
float edge=max(abs(board.x)-66,abs(board.y)-77);
float seam=smoothstep(5,9,abs(lateral));
float cover=smoothstep(-19,10,edge+38*(drift-.5)+24*(wear-.5)+9*sin(id*3.7));
float frost=saturate(.025+.60*cover+.18*seam*drift+.24*smoothstep(.59,.87,drift));
return lerp(oak,snow+float3(.31,.28,.23)*(drift-.5),frost);
''',
'Stone':road+snow+powder+'''
float coarse=field.sampleField(P.xy*.049).x;
float grit=lerp(.5,field.sampleField(P.xy*.26).x,1-smoothstep(1,4,pixelSpan));
float3 rock=lerp(float3(.122,.129,.15),float3(.38,.337,.31),.65*coarse+.35*grit);
float shoulder=smoothstep(49,131,d+47*(drift-.5)+23*(n-.5)+31*(coarse-.5));
float slope=abs(normalize(cross(ddy(P),ddx(P))).z);
float packed=.025+.105*drift+.135*(1-smoothstep(.72,.99,slope));
float cover=saturate(lerp(packed,1,shoulder)+.12*(grit-.5)*(1-shoulder));
return lerp(rock,snow+float3(.31,.28,.23)*(drift-.5),cover);
''',
'Snow':road+snow+powder+channel+'''
float brokenEdge=abs(x)+away*(shoal*6+13*(drift-.5));
float bank=1-smoothstep(82,137,brokenEdge);
float wet=1-smoothstep(-39,-17,P.z+9*(drift-.5));
float3 shelf=lerp(float3(.55,.66,.79),float3(.115,.17,.205),wet);
float lane=1-smoothstep(38,150,d+47*(drift-.5)+23*(n-.5));
float3 packed=lerp(float3(.23,.255,.30),float3(.54,.60,.69),n);
float3 surface=lerp(snow,packed,lane*.63);
return lerp(surface,shelf,bank*.92)+float3(.31,.28,.23)*(drift-.5);
''',
'ForestSnow':snow+powder+'''
return snow+float3(.31,.28,.23)*(drift-.5);
''',
}

# Stationary ice fingers share their shoreline with the displaced snow mesh.
flow = channel+'''
float edge=abs(x)+away*(4+5.5*shoal)+2.5*cos(P.y*.157+x*.043);
float shallows=smoothstep(35,84,edge);
float ice=smoothstep(68,86,edge+3*sin(x*.31+P.y*.18));
float2 q=float2(x,P.y-T*32);
float2 cell=q*float2(.048,.026);
float2 f=frac(cell);
f=f*f*(3-2*f);
// Hash each lattice corner from integer coordinates so adjacent cells agree.
float2 lattice=floor(cell);
float4 u=frac(float4(lattice.x,lattice.x+1,lattice.x,lattice.x+1)*.1031);
float4 v=frac(float4(lattice.y,lattice.y,lattice.y+1,lattice.y+1)*.0973);
float4 seed=u*(v+33.33)+v*(u+19.19);
float4 corners=frac((u+seed)*(v+seed));
float bend=2*lerp(lerp(corners.x,corners.y,f.x),lerp(corners.z,corners.w,f.x),f.y)-1;
float ripple=sin(q.y*.146+x*.061+bend*3.1)*.52+cos(q.y*.097-x*.13+bend*2.1)*.48;
float fine=cos((P.y-T*44)*.221-x*.164+bend*3.1);
float detail=1-smoothstep(2,10,max(length(ddx(q)),length(ddy(q))));
'''
codes['Water']=flow+'''
float3 water=lerp(float3(.036,.090,.115),float3(.126,.227,.249),shallows);
float glint=smoothstep(.70,1.,ripple)*smoothstep(.15,.98,fine)*detail;
float foam=smoothstep(.74,.99,fine)*shallows*detail*(.5+.5*ripple);
float fringe=smoothstep(.04,.40,ice)*(1-smoothstep(.43,.92,ice));
water+=.014*bend+.007*ripple+.085*glint+.115*foam+.056*fringe;
return lerp(water,float3(.46,.60,.69),ice*.83);
'''
water_normal=flow+'''
float2 slope=float2(.018*bend,.013*sin(q.y*.025+x*.05+bend));
slope+=float2(.024*ripple-.017*fine,.017*ripple+.019*fine)*detail;
return normalize(float3(slope*(1-.85*ice),1));
'''
# Crates retain their own wood shading, independent of the footpath layout.
if not ue.EditorAssetLibrary.does_asset_exist(root+'M_PlankPath'):
    assert ue.EditorAssetLibrary.duplicate_asset(root+'M_Wood',root+'M_PlankPath')
for name,code in codes.items():
    mat=ue.load_asset(root+'M_'+name)
    assert mat
    node=lib.get_material_property_input_node(mat,ue.MaterialProperty.MP_BASE_COLOR)
    assert isinstance(node,ue.MaterialExpressionCustom),name
    changed = False
    edits = [(node, code)]
    if name in ('Snow','ForestSnow'):
        normal=lib.get_material_property_input_node(mat,ue.MaterialProperty.MP_NORMAL)
        assert isinstance(normal,ue.MaterialExpressionCustom)
        edits.append((normal,snow_normal))
    if name == 'Snow':
        prop=ue.MaterialProperty.MP_WORLD_POSITION_OFFSET
        offset=lib.get_material_property_input_node(mat,prop)
        if offset is None:
            position,=lib.get_inputs_for_material_expression(mat,node)
            offset=lib.create_material_expression(mat,ue.MaterialExpressionCustom,-380,600)
            inp=ue.CustomInput()
            inp.set_editor_property('input_name','P')
            offset.set_editor_property('inputs',[inp])
            offset.set_editor_property('output_type',ue.CustomMaterialOutputType.CMOT_FLOAT3)
            assert lib.connect_material_expressions(position,'',offset,'P')
            assert lib.connect_material_property(offset,'',prop)
        assert isinstance(offset,ue.MaterialExpressionCustom)
        edits.append((offset,bank_offset))
    if name == 'Water':
        normal = lib.get_material_property_input_node(mat,ue.MaterialProperty.MP_NORMAL)
        assert isinstance(normal,ue.MaterialExpressionCustom)
        edits.append((normal, water_normal))
    for expression, source in edits:
        if expression.get_editor_property('code') != source:
            expression.set_editor_property('code',source)
            changed = True
    if name in ('Stone','PlankPath'):
        # Additional missions reposition and scale this same authored road mesh.
        # Use its original coordinates for centre lines and powder everywhere.
        position, = lib.get_inputs_for_material_expression(mat,node)
        if isinstance(position,ue.MaterialExpressionWorldPosition):
            local = lib.create_material_expression(mat,ue.MaterialExpressionTransformPosition)
            transform = ue.MaterialPositionTransformSource
            local.set_editor_property('transform_source_type',transform.TRANSFORMPOSSOURCE_WORLD)
            local.set_editor_property('transform_type',transform.TRANSFORMPOSSOURCE_LOCAL)
            assert lib.connect_material_expressions(position,'',local,'')
            assert lib.connect_material_expressions(local,'',node,'P')
            changed = True
        else:
            assert isinstance(position,ue.MaterialExpressionTransformPosition)
    if not changed:
        continue
    lib.recompile_material(mat)
    assert ue.EditorAssetLibrary.save_loaded_asset(mat,only_if_is_dirty=False)
    ue.log('OK_SURFACE_REFINED '+name)

paths=ue.load_asset(root+'SM_OK_WoodenPaths')
planks=ue.load_asset(root+'M_PlankPath')
if paths.get_material(0)!=planks:
    paths.set_material(0,planks)
    assert ue.EditorAssetLibrary.save_loaded_asset(paths,only_if_is_dirty=False)
