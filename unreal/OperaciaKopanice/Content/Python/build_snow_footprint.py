"""Build a deferred decal for compressed powder and individual boot treads."""
import unreal as ue

root = '/Game/Kopanice/WinterGround'
name = 'M_SnowFootprint'
path = root + '/' + name
lib = ue.MaterialEditingLibrary
material = (ue.load_asset(path) if ue.EditorAssetLibrary.does_asset_exist(path)
            else ue.AssetToolsHelpers.get_asset_tools().create_asset(name, root, ue.Material, ue.MaterialFactoryNew()))
assert isinstance(material, ue.Material)
lib.delete_all_material_expressions(material)
material.set_editor_property('material_domain', ue.MaterialDomain.MD_DEFERRED_DECAL)
material.set_editor_property('blend_mode', ue.BlendMode.BLEND_TRANSLUCENT)

uv = lib.create_material_expression(material, ue.MaterialExpressionTextureCoordinate)
fade = lib.create_material_expression(material, ue.MaterialExpressionDecalLifetimeOpacity)
node = lib.create_material_expression(material, ue.MaterialExpressionCustom)
node.set_editor_property('output_type', ue.CustomMaterialOutputType.CMOT_FLOAT4)
pins = []
for key in ('UV', 'Fade'):
    pin = ue.CustomInput()
    pin.set_editor_property('input_name', key)
    pins.append(pin)
node.set_editor_property('inputs', pins)
assert lib.connect_material_expressions(uv, '', node, 'UV')
assert lib.connect_material_expressions(fade, '', node, 'Fade')
node.set_editor_property('code', '''
float2 p = (UV.yx-.5)*2;
float toe = length((p-float2(.30,0))/float2(.52,.43));
float heel = length((p+float2(.46,0))/float2(.36,.35));
float edge = min(toe,heel) + .038*sin(p.x*24+p.y*35);
float aa = max(fwidth(edge),.015);
float imprint = 1-smoothstep(.86-aa,.98+aa,edge);
float rim = smoothstep(.72,.93,edge)*(1-smoothstep(1.0,1.22,edge));
float tread = abs(frac((p.x-.20*abs(p.y))*5+.5)-.5);
float detail = 1-smoothstep(.02,.18,fwidth(p.x));
float groove = (1-smoothstep(.10,.18,tread))*detail;
float3 compressed = lerp(float3(.41,.50,.61),float3(.24,.33,.43),groove);
return float4(lerp(compressed,float3(.86,.91,.97),rim),max(imprint*.58,rim*.37)*Fade);
''')
for prop, channels in [(ue.MaterialProperty.MP_BASE_COLOR, 'rgb'), (ue.MaterialProperty.MP_OPACITY, 'a')]:
    mask = lib.create_material_expression(material, ue.MaterialExpressionComponentMask)
    for channel in 'rgba':
        mask.set_editor_property(channel, channel in channels)
    assert lib.connect_material_expressions(node, '', mask, '')
    assert lib.connect_material_property(mask, '', prop)
lib.layout_material_expressions(material)
lib.recompile_material(material)
assert ue.EditorAssetLibrary.save_loaded_asset(material, only_if_is_dirty=False)
