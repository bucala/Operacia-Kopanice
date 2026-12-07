"""Author a camera-facing winter dust plume for a single bridge collapse."""
import unreal as ue

root = '/Game/Kopanice/WinterGround'
name = 'M_CollapseDust'
path = root + '/' + name
lib = ue.MaterialEditingLibrary
material = (ue.load_asset(path) if ue.EditorAssetLibrary.does_asset_exist(path)
            else ue.AssetToolsHelpers.get_asset_tools().create_asset(name, root, ue.Material, ue.MaterialFactoryNew()))
assert isinstance(material, ue.Material)
lib.delete_all_material_expressions(material)
material.set_editor_property('blend_mode', ue.BlendMode.BLEND_TRANSLUCENT)
material.set_editor_property('shading_model', ue.MaterialShadingModel.MSM_UNLIT)
material.set_editor_property('two_sided', True)

uv = lib.create_material_expression(material, ue.MaterialExpressionTextureCoordinate)
age = lib.create_material_expression(material, ue.MaterialExpressionScalarParameter)
age.set_editor_property('parameter_name', 'Age')
node = lib.create_material_expression(material, ue.MaterialExpressionCustom)
sources = {'UV': uv, 'Age': age}
pins = []
for key in sources:
    pin = ue.CustomInput()
    pin.set_editor_property('input_name', key)
    pins.append(pin)
node.set_editor_property('inputs', pins)
node.set_editor_property('output_type', ue.CustomMaterialOutputType.CMOT_FLOAT4)
node.set_editor_property('code', '''
float age = Age;
float2 p = float2(UV.x-.5,.77-UV.y);
float lift = 1-exp(-age*.68);
float2 flow = p*27 + float2(-age*.45, -age*.72);
float warp = sin(flow.x+sin(flow.y*.82))*cos(flow.y+sin(flow.x*.55));
float2 core = p-float2(.07*lift,.36*lift);
float cloud = length(core/float2(.08+.21*lift,.09+.20*lift));
float dust = (1-smoothstep(.48,1.05,cloud+.21*warp)) *
    smoothstep(0,.15,age)*(1-smoothstep(.65,3.8,age));
float spread = 1-exp(-age*3.1);
float2 fringe = float2(abs(p.x)-.27*spread,p.y-.04-.035*spread);
float spray = (1-smoothstep(.28,1.0,length(fringe/float2(.09+.08*spread,.035+.06*spread))+.18*warp)) *
    smoothstep(0,.06,age)*(1-smoothstep(.23,1.45,age));
float3 smoke = lerp(float3(.14,.155,.16),float3(.48,.50,.51),saturate(.51+.29*warp+core.y));
float alpha = saturate(.76*dust+.57*spray);
return float4(lerp(smoke,float3(.80,.87,.91),spray),alpha);
''')
for key, source in sources.items():
    assert lib.connect_material_expressions(source, '', node, key)
for prop, channels in [(ue.MaterialProperty.MP_EMISSIVE_COLOR, 'rgb'), (ue.MaterialProperty.MP_OPACITY, 'a')]:
    mask = lib.create_material_expression(material, ue.MaterialExpressionComponentMask)
    for channel in 'rgba':
        mask.set_editor_property(channel, channel in channels)
    assert lib.connect_material_expressions(node, '', mask, '')
    assert lib.connect_material_property(mask, '', prop)
lib.layout_material_expressions(material)
lib.recompile_material(material)
assert ue.EditorAssetLibrary.save_loaded_asset(material, only_if_is_dirty=False)
