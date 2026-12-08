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

        def mask(src, r, g, b, x, y):
            node = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, x, y)
            node.set_editor_property("r", r)
            node.set_editor_property("g", g)
            node.set_editor_property("b", b)
            node.set_editor_property("a", False)
            mel.connect_material_expressions(src, "", node, "Input")
            return node

        def divide(a, b, x, y):
            node = mel.create_material_expression(mat, unreal.MaterialExpressionDivide, x, y)
            mel.connect_material_expressions(a, "", node, "A")
            mel.connect_material_expressions(b, "", node, "B")
            return node

        def mul(a, a_pin, b, x, y):
            node = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, x, y)
            mel.connect_material_expressions(a, a_pin, node, "A")
            mel.connect_material_expressions(b, "", node, "B")
            return node

        def add(a, b, x, y):
            node = mel.create_material_expression(mat, unreal.MaterialExpressionAdd, x, y)
            mel.connect_material_expressions(a, "", node, "A")
            mel.connect_material_expressions(b, "", node, "B")
            return node

        wp = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -2400, 0)
        tile = scalar("UVScale", 200.0, -2400, 220)
        uv_yz = divide(mask(wp, False, True, True, -2100, -80), tile, -1800, -80)
        uv_xz = divide(mask(wp, True, False, True, -2100, 40), tile, -1800, 40)
        uv_xy = divide(mask(wp, True, True, False, -2100, 160), tile, -1800, 160)

        normal_ws = mel.create_material_expression(mat, unreal.MaterialExpressionPixelNormalWS, -2400, 420)
        normal_abs = mel.create_material_expression(mat, unreal.MaterialExpressionAbs, -2200, 420)
        mel.connect_material_expressions(normal_ws, "", normal_abs, "Input")
        axis_x = mask(normal_abs, True, False, False, -1900, 360)
        axis_y = mask(normal_abs, False, True, False, -1900, 460)
        axis_z = mask(normal_abs, False, False, True, -1900, 560)
        weight_sum = add(add(axis_x, axis_y, -1600, 420), axis_z, -1400, 460)
        weight_x = divide(axis_x, weight_sum, -1200, 360)
        weight_y = divide(axis_y, weight_sum, -1200, 460)
        weight_z = divide(axis_z, weight_sum, -1200, 560)

        def triplanar(name, y, normal=False):
            obj = tex_object(name, -1700, y)
            if not normal:
                white = lib.load_asset("/Engine/EngineResources/WhiteSquareTexture")
                if white:
                    obj.set_editor_property("texture", white)
            blended = None
            for uv, weight, yy in ((uv_yz, weight_x, y), (uv_xz, weight_y, y + 70), (uv_xy, weight_z, y + 140)):
                sample = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -700, yy)
                if normal:
                    sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
                mel.connect_material_expressions(obj, "", sample, "TextureObject")
                mel.connect_material_expressions(uv, "", sample, "Coordinates")
                weighted = mul(sample, "RGB", weight, -350, yy)
                blended = weighted if blended is None else add(blended, weighted, -120, yy)
            return blended

        base_sample = triplanar("BaseColorTex", -200)
        tint = vector("BaseColor", unreal.LinearColor(1, 1, 1, 1), -200, 40)
        tinted = mul(base_sample, "", tint, 80, -40)
        mel.connect_material_property(tinted, "", unreal.MaterialProperty.MP_BASE_COLOR)

        normal_sample = triplanar("NormalTex", 280, True)
        vertex_n = mel.create_material_expression(mat, unreal.MaterialExpressionVertexNormalWS, -200, 520)
        use_normal = scalar("UseNormal", 1.0, -200, 680)
        normal_blend = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 80, 400)
        mel.connect_material_expressions(vertex_n, "", normal_blend, "A")
        mel.connect_material_expressions(normal_sample, "", normal_blend, "B")
        mel.connect_material_expressions(use_normal, "", normal_blend, "Alpha")
        mel.connect_material_property(normal_blend, "", unreal.MaterialProperty.MP_NORMAL)

        rough_value = scalar("Roughness", 0.75, -200, 820)
        rough_sample = triplanar("RoughnessTex", 900)
        rough_r = mask(rough_sample, True, False, False, 40, 900)
        use_rough = scalar("UseRoughTex", 0.0, -200, 1040)
        blend = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 200, 900)
        mel.connect_material_expressions(rough_value, "", blend, "A")
        mel.connect_material_expressions(rough_r, "", blend, "B")
        mel.connect_material_expressions(use_rough, "", blend, "Alpha")
        mel.connect_material_property(blend, "", unreal.MaterialProperty.MP_ROUGHNESS)

        metal = scalar("Metallic", 0.0, -480, 920)
        mel.connect_material_property(metal, "", unreal.MaterialProperty.MP_METALLIC)
        emissive = vector("Emissive", unreal.LinearColor(0, 0, 0, 1), -480, 1080)
        mel.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

        mel.recompile_material(mat)
        lib.save_asset(path)
        print("M_Surface triplanaire : UVScale en centimetres, normal et roughness branches.")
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
