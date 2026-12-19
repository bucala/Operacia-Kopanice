"""Import the three mission preview images from Saved/MissionPreviews."""
from pathlib import Path
import unreal as ue

for index in range(3):
    image = Path(ue.Paths.project_saved_dir()) / 'MissionPreviews' / f'Mission{index}.png'
    assert image.is_file(), image
    task = ue.AssetImportTask()
    task.filename = str(image)
    task.destination_path = '/Game/Kopanice/ReferenceHUD'
    task.destination_name = f'T_MissionPreview{index}'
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
    ue.log(f'OK_MISSION_PREVIEW_IMPORTED {index}')
