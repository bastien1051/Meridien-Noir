"""A lancer avec l'editeur Unreal, pas avec python.exe.

Duplique les mannequins MoverTests vers /Game (les references restent valides)
et importe les textures CC0.
"""

import os
import unreal

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
CONTENT = os.path.join(ROOT, "Content")
SRC = "/MoverTests/Characters/Mannequins"
DST = "/Game/Characters/Mannequins"
SENTINEL = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"


def copy_tree(src, dst, sentinel):
    lib = unreal.EditorAssetLibrary
    if lib.does_asset_exist(sentinel):
        unreal.log("deja present " + sentinel)
        return True
    if not lib.does_directory_exist(src):
        unreal.log_warning("Dossier absent : " + src)
        return False
    if lib.does_directory_exist(dst):
        lib.delete_directory(dst)
    ok = lib.duplicate_directory(src, dst)
    unreal.log("duplicate_directory %s -> %s : %s" % (src, dst, ok))
    return bool(ok)


def copy_mannequin():
    bodies = copy_tree(SRC, DST, "/Game/Characters/Mannequins/Meshes/SKM_Manny")
    # Certaines references internes du mannequin pointent encore vers ce dossier.
    copy_tree(
        "/MoverTests/Characters/Heroes",
        "/Game/Characters/Heroes",
        "/Game/Characters/Heroes/Mannequin/Meshes/SKM_Manny",
    )
    return bodies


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


def import_models():
    root = os.path.join(CONTENT, "External", "Models")
    if not os.path.isdir(root):
        print("Pas de Content/External/Models")
        return
    tasks = []
    for dirpath, _, files in os.walk(root):
        for name in files:
            if not name.lower().endswith((".fbx", ".gltf", ".glb")):
                continue
            task = unreal.AssetImportTask()
            task.filename = os.path.join(dirpath, name)
            task.destination_path = "/Game/External/Models"
            task.destination_name = os.path.splitext(name)[0]
            task.automated = True
            task.save = True
            task.replace_existing = True
            tasks.append(task)
    if not tasks:
        return
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    print("Import modeles :", len(tasks))


def fix_normal_maps():
    lib = unreal.EditorAssetLibrary
    if not lib.does_directory_exist("/Game/External"):
        return
    for path in lib.list_assets("/Game/External", True, False):
        low = path.lower()
        if "nor" not in low and "normal" not in low:
            continue
        asset = lib.load_asset(path)
        if not asset:
            continue
        try:
            asset.set_editor_property("srgb", False)
            lib.save_asset(path)
        except Exception as exc:
            print("sRGB", path, exc)


def try_material():
    lib = unreal.EditorAssetLibrary
    path = "/Game/Materials/M_Surface"
    try:
        if lib.does_asset_exist(path):
            lib.delete_asset(path)
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        mat = tools.create_asset("M_Surface", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
        mel = unreal.MaterialEditingLibrary

        def scalar(name, default, x, y):
            node = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, x, y)
            node.set_editor_property("parameter_name", name)
            node.set_editor_property("default_value", default)
            return node

        def vector(name, color, x, y):
            node = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, x, y)
            node.set_editor_property("parameter_name", name)
            node.set_editor_property("default_value", color)
            return node

        def tex(name, x, y, normal=False):
            node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, x, y)
            node.set_editor_property("parameter_name", name)
            if normal:
                node.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
            return node

        uv = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -1500, 0)
        scale = scalar("UVScale", 1.0, -1500, 220)
        tiled = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -1200, 40)
        mel.connect_material_expressions(uv, "", tiled, "A")
        mel.connect_material_expressions(scale, "", tiled, "B")

        base_tex = tex("BaseColorTex", -900, -180)
        mel.connect_material_expressions(tiled, "", base_tex, "UVs")
        white = lib.load_asset("/Engine/EngineResources/WhiteSquareTexture")
        if white:
            base_tex.set_editor_property("texture", white)
        tint = vector("BaseColor", unreal.LinearColor(1, 1, 1, 1), -900, 80)
        tinted = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -500, -40)
        mel.connect_material_expressions(base_tex, "RGB", tinted, "A")
        mel.connect_material_expressions(tint, "", tinted, "B")
        mel.connect_material_property(tinted, "", unreal.MaterialProperty.MP_BASE_COLOR)

        normal = tex("NormalTex", -900, 300, True)
        mel.connect_material_expressions(tiled, "", normal, "UVs")
        mel.connect_material_property(normal, "RGB", unreal.MaterialProperty.MP_NORMAL)

        rough_value = scalar("Roughness", 0.75, -900, 560)
        rough_tex = tex("RoughnessTex", -900, 720)
        mel.connect_material_expressions(tiled, "", rough_tex, "UVs")
        use_rough = scalar("UseRoughTex", 0.0, -900, 920)
        blend = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -480, 680)
        mel.connect_material_expressions(rough_value, "", blend, "A")
        mel.connect_material_expressions(rough_tex, "R", blend, "B")
        mel.connect_material_expressions(use_rough, "", blend, "Alpha")
        mel.connect_material_property(blend, "", unreal.MaterialProperty.MP_ROUGHNESS)

        metal = scalar("Metallic", 0.0, -480, 920)
        mel.connect_material_property(metal, "", unreal.MaterialProperty.MP_METALLIC)
        emissive = vector("Emissive", unreal.LinearColor(0, 0, 0, 1), -480, 1080)
        mel.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

        mel.recompile_material(mat)
        lib.save_asset(path)
        print("M_Surface reconstruit (textures, UV, rugosite, emissif).")
    except Exception as exc:
        print("Materiau non cree (le jeu reste jouable avec les materiaux moteur) :", exc)


def main():
    os.makedirs(CONTENT, exist_ok=True)
    copy_mannequin()
    import_external()
    import_models()
    fix_normal_maps()
    try_material()
    unreal.EditorAssetLibrary.save_directory("/Game")
    print("Setup termine. Les MetaHumans se branchent plus tard : voir BUILD.md.")


if __name__ == "__main__":
    main()
