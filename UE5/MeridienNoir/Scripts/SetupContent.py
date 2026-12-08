"""A lancer avec l'editeur Unreal, pas avec python.exe.

Copie Manny depuis le template UE 5.8 et tente d'importer les textures CC0.
"""

import os
import shutil
import unreal

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
CONTENT = os.path.join(ROOT, "Content")
ENGINE_CANDIDATES = [
    r"C:\Users\basti\Epic Games\UE_5.8\Templates\TP_ThirdPerson\Content\Characters",
    r"C:\Users\basti\Epic Games\UE_5.8\Templates\TP_ThirdPersonBP\Content\Characters",
    r"C:\Users\basti\Epic Games\UE_5.8\Engine\Templates\TP_ThirdPerson\Content\Characters",
]


def copy_mannequin():
    dest = os.path.join(CONTENT, "Characters")
    for src in ENGINE_CANDIDATES:
        if os.path.isdir(src):
            print("Copie des mannequins depuis", src)
            shutil.copytree(src, dest, dirs_exist_ok=True)
            return True
    print("Mannequins introuvables. Verifiez le chemin du template Third Person.")
    return False


def import_external():
    folder = os.path.join(CONTENT, "External")
    if not os.path.isdir(folder):
        print("Pas de Content/External. Lancez d'abord DownloadAssets.py")
        return
    tasks = []
    for name in os.listdir(folder):
        if not name.lower().endswith((".jpg", ".png", ".hdr", ".exr")):
            continue
        task = unreal.AssetImportTask()
        task.filename = os.path.join(folder, name)
        task.destination_path = "/Game/External"
        task.automated = True
        task.save = True
        task.replace_existing = True
        tasks.append(task)
    if not tasks:
        return
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    print("Import textures :", len(tasks))


def try_material():
    try:
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        if unreal.EditorAssetLibrary.does_asset_exist("/Game/Materials/M_Surface"):
            print("M_Surface existe deja")
            return
        mat = tools.create_asset("M_Surface", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
        mel = unreal.MaterialEditingLibrary
        color = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -300, 0)
        color.set_editor_property("parameter_name", "BaseColor")
        color.set_editor_property("default_value", unreal.LinearColor(0.15, 0.15, 0.16, 1))
        mel.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
        rough = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -300, 180)
        rough.set_editor_property("parameter_name", "Roughness")
        rough.set_editor_property("default_value", 0.18)
        mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
        unreal.EditorAssetLibrary.save_asset("/Game/Materials/M_Surface")
        print("Materiau M_Surface cree (sol mouille, faible roughness).")
    except Exception as exc:
        print("Materiau non cree (le jeu reste jouable avec les materiaux moteur) :", exc)


def main():
    os.makedirs(CONTENT, exist_ok=True)
    copy_mannequin()
    import_external()
    try_material()
    unreal.EditorAssetLibrary.save_directory("/Game")
    print("Setup termine. Les MetaHumans se branchent plus tard : voir BUILD.md.")


if __name__ == "__main__":
    main()
