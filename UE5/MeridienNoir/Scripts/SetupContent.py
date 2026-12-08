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


def import_characters():
    """FBX Mixamo : Content/External/Characters/{Hero,Guard,Hostage}/Nom.fbx

    Noms attendus : Hero.fbx ou Guard.fbx ou Hostage.fbx (mesh),
    Idle.fbx, Walk.fbx, Run.fbx, Crouch_Walk.fbx, Death.fbx.
    Pas de limite de 8 Mo : un perso skinné est plus lourd qu'un prop.
    """
    roles = ("Hero", "Guard", "Hostage")
    tasks = []
    for role in roles:
        folder = os.path.join(CONTENT, "External", "Characters", role)
        if not os.path.isdir(folder):
            print("Personnages : dossier absent", folder)
            continue
        for name in sorted(os.listdir(folder)):
            if not name.lower().endswith(".fbx"):
                continue
            task = unreal.AssetImportTask()
            task.filename = os.path.join(folder, name)
            task.destination_path = "/Game/Characters/Custom/" + role
            task.destination_name = os.path.splitext(name)[0]
            task.automated = True
            task.save = True
            task.replace_existing = True
            tasks.append(task)
            print("Personnage", role, name)
    if not tasks:
        print("Aucun FBX dans Content/External/Characters/{Hero,Guard,Hostage}")
        return
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    print("Import personnages :", len(tasks))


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
            full = os.path.join(dirpath, name)
            if os.path.getsize(full) > 8 * 1024 * 1024:
                print("ignore FBX trop lourd", name)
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

        def tex_object(name, x, y):
            node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureObjectParameter, x, y)
            node.set_editor_property("parameter_name", name)
            return node

        def world_tex(name, x, y, normal=False):
            obj = tex_object(name, x, y)
            if not normal:
                white = lib.load_asset("/Engine/EngineResources/WhiteSquareTexture")
                if white:
                    obj.set_editor_property("texture", white)
            sample = mel.create_material_expression(mat, unreal.MaterialExpressionWorldAlignedTexture, x + 400, y)
            if normal:
                sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
            try:
                sample.set_editor_property("texture_size", 200.0)
            except Exception:
                pass
            mel.connect_material_expressions(obj, "", sample, "TextureObject")
            mel.connect_material_expressions(tile, "", sample, "TextureSize")
            return sample

        tile = scalar("UVScale", 250.0, -1700, 0)
        base_sample = world_tex("BaseColorTex", -1500, -200)
        tint = vector("BaseColor", unreal.LinearColor(1, 1, 1, 1), -900, 40)
        tinted = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -400, -80)
        mel.connect_material_expressions(base_sample, "RGB", tinted, "A")
        mel.connect_material_expressions(tint, "", tinted, "B")
        mel.connect_material_property(tinted, "", unreal.MaterialProperty.MP_BASE_COLOR)

        normal_sample = world_tex("NormalTex", -1500, 280, True)
        vertex_n = mel.create_material_expression(mat, unreal.MaterialExpressionVertexNormalWS, -900, 480)
        use_normal = scalar("UseNormal", 1.0, -900, 640)
        normal_blend = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -400, 360)
        mel.connect_material_expressions(vertex_n, "", normal_blend, "A")
        mel.connect_material_expressions(normal_sample, "RGB", normal_blend, "B")
        mel.connect_material_expressions(use_normal, "", normal_blend, "Alpha")
        mel.connect_material_property(normal_blend, "", unreal.MaterialProperty.MP_NORMAL)

        rough_value = scalar("Roughness", 0.75, -1500, 700)
        rough_sample = world_tex("RoughnessTex", -1500, 860)
        use_rough = scalar("UseRoughTex", 0.0, -900, 1040)
        blend = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -400, 860)
        mel.connect_material_expressions(rough_value, "", blend, "A")
        mel.connect_material_expressions(rough_sample, "R", blend, "B")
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
    import_characters()
    fix_normal_maps()
    try_material()
    unreal.EditorAssetLibrary.save_directory("/Game")
    print("Setup termine. Les MetaHumans se branchent plus tard : voir BUILD.md.")


if __name__ == "__main__":
    main()
