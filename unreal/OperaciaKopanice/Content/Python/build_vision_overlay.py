"""Build the native guard overlay. UV0 is guard-local ground position in cm."""
import unreal as ue

root = '/Game/Kopanice/WinterGround'
name = 'M_GuardVision'
path = root + '/' + name
library = ue.MaterialEditingLibrary
material = (ue.load_asset(path) if ue.EditorAssetLibrary.does_asset_exist(path)
            else ue.AssetToolsHelpers.get_asset_tools().create_asset(name, root, ue.Material, ue.MaterialFactoryNew()))
assert isinstance(material, ue.Material)
library.delete_all_material_expressions(material)
material.set_editor_property('blend_mode', ue.BlendMode.BLEND_TRANSLUCENT)
material.set_editor_property('shading_model', ue.MaterialShadingModel.MSM_UNLIT)
material.set_editor_property('two_sided', True)

colour = library.create_material_expression(material, ue.MaterialExpressionVectorParameter)
colour.set_editor_property('parameter_name', 'GuardTint')
colour.set_editor_property('default_value', ue.LinearColor(.22, .58, .38, 1))
assert library.connect_material_property(colour, '', ue.MaterialProperty.MP_EMISSIVE_COLOR)

def scalar(name, value):
    parameter = library.create_material_expression(material, ue.MaterialExpressionScalarParameter)
    parameter.set_editor_property('parameter_name', name)
    parameter.set_editor_property('default_value', value)
    return parameter

mask = library.create_material_expression(material, ue.MaterialExpressionCustom)
mask.set_editor_property('output_type', ue.CustomMaterialOutputType.CMOT_FLOAT1)
sources = {'XY': library.create_material_expression(material, ue.MaterialExpressionTextureCoordinate),
           'NearCm': scalar('NearCm', 330.), 'NearCos': scalar('NearCos', .819152)}
pins = []
for key in sources:
    pin = ue.CustomInput()
    pin.set_editor_property('input_name', key)
    pins.append(pin)
mask.set_editor_property('inputs', pins)
for key, source in sources.items():
    assert library.connect_material_expressions(source, '', mask, key)
mask.set_editor_property('code', '''
float radius = length(XY);
float forward = XY.x / max(radius, .001);
float radialAA = max(fwidth(radius), .1);
float angularAA = max(fwidth(forward), .0001);
float core = (1-smoothstep(NearCm-radialAA, NearCm+radialAA, radius))
           * smoothstep(NearCos-angularAA, NearCos+angularAA, forward);
float phase = dot(XY, float2(.6,.8)) / 54;
float aa = max(fwidth(phase), .001);
float stripe = 1-smoothstep(.15-aa*.5,.15+aa*.5,abs(frac(phase+.5)-.5));
stripe = lerp(stripe,.30,smoothstep(.25,.65,aa));
return lerp(.085+.24*stripe,.38,core);
''')
assert library.connect_material_property(mask, '', ue.MaterialProperty.MP_OPACITY)
library.layout_material_expressions(material)
library.recompile_material(material)
assert ue.EditorAssetLibrary.save_loaded_asset(material, only_if_is_dirty=False)
ue.log('OK_GUARD_VISION_MATERIAL')
