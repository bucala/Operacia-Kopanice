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
// At pitch -90, decal Z (U) runs along the boot and Y (V) across it.
// Projection half-extents are 20 cm and 9 cm respectively.
float2 p = (UV-.5)*2;
float toe = length((p-float2(.34,0))/float2(.47,.63));
float heel = length((p+float2(.51,0))/float2(.29,.51));
float arch = length((p+float2(.15,0))/float2(.39,.39));
float d = min(arch,min(toe,heel));
float pixel = max(fwidth(d),.015);
float detail = 1-smoothstep(.04,.18,fwidth(p.x));
d += detail*(.032*sin(p.x*24+p.y*35)+.021*sin(p.y*18-p.x*42));
float imprint = 1-smoothstep(.91-.5*pixel,1.0+.5*pixel,d);
float lip = smoothstep(.91-.5*pixel,1.08,d)*(1-smoothstep(1.08,1.32+.5*pixel,d));
float tread = abs(frac((p.x-.18*abs(p.y))*5+.5)-.5);
float groove = (1-smoothstep(.09,.18,tread))*detail;
float wall = smoothstep(.47,.91,d);
float3 powder = lerp(float3(.34,.44,.56),float3(.14,.21,.33),saturate(.67*wall+.72*groove));
float opacity = .72*imprint + .48*lip;
float3 color = lerp(powder,float3(.95,.97,1),.48*lip/max(opacity,.001));
return float4(color,saturate(opacity)*Fade);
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
