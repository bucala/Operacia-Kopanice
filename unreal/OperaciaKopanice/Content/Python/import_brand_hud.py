"""Import the Operacia Kopanice logo from the repository into the native UI."""
from pathlib import Path
import unreal as ue

image = Path(ue.Paths.project_dir()).resolve().parents[1] / 'attached_assets/operacia-kopanice_logo_1785595255850.png'
assert image.is_file(), image
task = ue.AssetImportTask()
task.filename = str(image)
task.destination_path = '/Game/Kopanice/ReferenceHUD'
task.destination_name = 'T_OperaciaLogo'
task.automated = True
task.replace_existing = True
task.save = True
ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
texture = ue.load_asset(task.destination_path + '/' + task.destination_name)
assert isinstance(texture, ue.Texture2D)
texture.set_editor_property('compression_settings', ue.TextureCompressionSettings.TC_EDITOR_ICON)
texture.set_editor_property('lod_group', ue.TextureGroup.TEXTUREGROUP_UI)
texture.set_editor_property('mip_gen_settings', ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
texture.set_editor_property('srgb', True)
texture.set_editor_property('never_stream', True)
ue.EditorAssetLibrary.save_loaded_asset(texture, only_if_is_dirty=False)
ue.log('OK_BRAND_IMPORTED: repository logo')
