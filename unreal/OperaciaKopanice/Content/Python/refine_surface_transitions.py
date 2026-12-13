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
codes={
'Wood':snow+'''
float grain=.72+.25*sin(P.x*.12+sin(P.y*.011)*2)*sin(P.x*.34+P.y*.004)+.09*sin(P.y*.043);
float dust=smoothstep(.68,.94,n+.08*sin(P.x*.021+P.y*.035));
float upward=abs(normalize(cross(ddy(P),ddx(P))).z);
float weather=.5+.5*cos(P.y*.062+sin(P.x*.074));
float3 timber=lerp(float3(.135,.092,.069),float3(.235,.175,.136),weather)*grain;
return lerp(timber,snow,dust*(.09+.66*upward));
''',
'Stone':road+snow+'''
float wornEdge = smoothstep(48,142,d + 38*(n-.5) + 10*sin(P.y*.041+P.x*.021));
float footprint = max(length(ddx(P.xy)),length(ddy(P.xy)));
float grain = sin(P.x*.29+sin(P.y*.17))*sin(P.y*.23);
grain *= 1-smoothstep(2,9,footprint);
float mottling = .5+.5*sin(P.x*.059+1.6*sin(P.y*.073))*cos(P.y*.048);
float3 rock = lerp(float3(.18,.19,.19),float3(.34,.32,.29),mottling) + grain*.018;
float powder = saturate(.03+.18*n+.84*wornEdge+.16*(mottling-.5));
return lerp(rock,snow,powder);
''',
'Snow':road+snow+'''
float river=abs(P.x-(1080+saturate(max(-90-P.y,P.y-1530)/600)*230*sin(P.y*.0025)));
float bank = 1-smoothstep(74,132,river+9*sin(P.y*.047)+14*(n-.5));
float lane = 1-smoothstep(50,149,d+32*(n-.5));
float3 packed = lerp(float3(.26,.28,.29),float3(.51,.55,.57),n);
return lerp(lerp(snow,packed,lane*.87),float3(.38,.47,.51),bank*.61);
''',
'Water':'''float centre=1080+saturate(max(-90-P.y,P.y-1530)/600)*230*sin(P.y*.0025);
float x = P.x-centre;
float edge = abs(x)+5*sin(P.y*.047)+3*sin(P.y*.115+x*.024);
float shoal = smoothstep(38,88,edge);
float ice = smoothstep(72,88,edge);
float2 q = float2(x,P.y-T*22);
float eddy = sin(q.y*.031+x*.048+1.4*sin(q.x*.033+q.y*.013))+cos(q.x*.067-q.y*.029);
float ripple = sin(q.x*.14+q.y*.095+eddy*2.7);
float detail = 1-smoothstep(2,13,max(length(ddx(q)),length(ddy(q))));
float glint = smoothstep(.60,1,ripple)*smoothstep(.15,1.35,eddy)*detail;
float3 water = lerp(float3(.032,.077,.090),float3(.106,.178,.182),shoal);
return lerp(water+.003*eddy+.014*glint,float3(.49,.61,.65),ice*.88);
'''}

water_normal = '''
float centre=1080+saturate(max(-90-P.y,P.y-1530)/600)*230*sin(P.y*.0025);
float2 q=float2(P.x-centre,P.y-T*22);
float eddy=sin(q.y*.031+q.x*.048+1.4*sin(q.x*.033+q.y*.013))+cos(q.x*.067-q.y*.029);
float detail=1-smoothstep(2,13,max(length(ddx(q)),length(ddy(q))));
float shortWave=detail*cos(q.x*.14+q.y*.095+eddy*2.7);
float2 tilt=float2(.026*cos(q.x*.067-q.y*.029),.025*sin(q.y*.031+eddy));
tilt += float2(.036,.024)*shortWave;
return normalize(float3(tilt*(1-.8*smoothstep(65,85,abs(q.x))),1));
'''
for name,code in codes.items():
    mat=ue.load_asset(root+'M_'+name)
    assert mat
    node=lib.get_material_property_input_node(mat,ue.MaterialProperty.MP_BASE_COLOR)
    assert isinstance(node,ue.MaterialExpressionCustom),name
    changed = False
    edits = [(node, code)]
    if name == 'Water':
        normal = lib.get_material_property_input_node(mat,ue.MaterialProperty.MP_NORMAL)
        assert isinstance(normal,ue.MaterialExpressionCustom)
        edits.append((normal, water_normal))
    for expression, source in edits:
        if expression.get_editor_property('code') != source:
            expression.set_editor_property('code',source)
            changed = True
    if name == 'Stone':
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
