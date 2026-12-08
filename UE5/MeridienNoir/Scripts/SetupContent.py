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


def already_imported(destination_path, asset_name):
    """True if this import would only create a renamed duplicate (crate_011, lamp_011)."""
    lib = unreal.EditorAssetLibrary
    exact = destination_path.rstrip("/") + "/" + asset_name
    if lib.does_asset_exist(exact):
        unreal.log("deja present, import ignore : " + exact)
        return True
    if not lib.does_directory_exist(destination_path):
        return False
    for path in lib.list_assets(destination_path, True, False):
        leaf = path.rstrip("/").split("/")[-1].split(".")[0]
        if leaf == asset_name or leaf.startswith(asset_name):
            unreal.log("deja present (ou doublon renomme), import ignore : " + path)
            return True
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
        asset_name = os.path.splitext(name)[0]
        if already_imported("/Game/External", asset_name):
            continue
        task = unreal.AssetImportTask()
        task.filename = os.path.join(folder, name)
        task.destination_path = "/Game/External"
        task.destination_name = asset_name
        task.automated = True
        task.save = True
        task.replace_existing = False
        tasks.append(task)
    if not tasks:
        print("Textures : rien de nouveau a importer")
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
            asset_name = os.path.splitext(name)[0]
            dest = "/Game/Characters/Custom/" + role
            if already_imported(dest, asset_name):
                continue
            task = unreal.AssetImportTask()
            task.filename = os.path.join(folder, name)
            task.destination_path = dest
            task.destination_name = asset_name
            task.automated = True
            task.save = True
            task.replace_existing = False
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
            asset_name = os.path.splitext(name)[0]
            if already_imported("/Game/External/Models", asset_name):
                continue
            task = unreal.AssetImportTask()
            task.filename = full
            task.destination_path = "/Game/External/Models"
            task.destination_name = asset_name
            task.automated = True
            task.save = True
            task.replace_existing = False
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

        failed_links = []

        def connect(src, dst, label, src_pins, dst_pins):
            """UE 5.8 : une entree sans nom se branche avec ''. 'Input' n'existe pas sur ComponentMask."""
            src_name = src.get_class().get_name() if src else "?"
            dst_name = dst.get_class().get_name() if dst else "?"
            for src_pin in src_pins:
                for dst_pin in dst_pins:
                    ok = mel.connect_material_expressions(src, src_pin, dst, dst_pin)
                    unreal.log("connect %s | %s.'%s' -> %s.'%s' = %s" % (label, src_name, src_pin, dst_name, dst_pin, ok))
                    if ok:
                        return True
            failed_links.append(label)
            unreal.log_error("ECHEC connexion %s (%s -> %s)" % (label, src_name, dst_name))
            return False

        def mask(src, r, g, b, x, y, label):
            node = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, x, y)
            node.set_editor_property("r", r)
            node.set_editor_property("g", g)
            node.set_editor_property("b", b)
            node.set_editor_property("a", False)
            connect(src, node, label, ("", "XYZ", "Output"), ("", "Input"))
            return node

        def divide(a, b, x, y, label):
            node = mel.create_material_expression(mat, unreal.MaterialExpressionDivide, x, y)
            connect(a, node, label + ".A", ("", "RGB", "Output"), ("A", ""))
            connect(b, node, label + ".B", ("", "RGB", "Output"), ("B", ""))
            return node

        def mul(a, a_pin, b, x, y, label):
            node = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, x, y)
            connect(a, node, label + ".A", (a_pin, "", "RGB"), ("A", ""))
            connect(b, node, label + ".B", ("", "RGB", "Output"), ("B", ""))
            return node

        def add(a, b, x, y, label):
            node = mel.create_material_expression(mat, unreal.MaterialExpressionAdd, x, y)
            connect(a, node, label + ".A", ("", "RGB", "Output"), ("A", ""))
            connect(b, node, label + ".B", ("", "RGB", "Output"), ("B", ""))
            return node

        def load_tex(*candidates):
            for candidate in candidates:
                asset = lib.load_asset(candidate)
                if asset:
                    unreal.log("texture par defaut : " + candidate)
                    return asset
            unreal.log_error("aucune texture par defaut parmi " + ", ".join(candidates))
            return None

        default_color = load_tex(
            "/Game/External/Concrete034_1K_Color",
            "/Engine/EngineResources/WhiteSquareTexture",
        )
        default_normal = load_tex(
            "/Game/External/Concrete034_1K_NormalGL",
            "/Engine/EngineMaterials/DefaultNormal",
            "/Engine/EngineResources/WhiteSquareTexture",
        )
        default_rough = load_tex(
            "/Game/External/Concrete034_1K_Roughness",
            "/Engine/EngineResources/WhiteSquareTexture",
        )

        wp = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -2400, 0)
        tile = scalar("UVScale", 200.0, -2400, 220)
        uv_yz = divide(mask(wp, False, True, True, -2100, -80, "uv YZ"), tile, -1800, -80, "div YZ")
        uv_xz = divide(mask(wp, True, False, True, -2100, 40, "uv XZ"), tile, -1800, 40, "div XZ")
        uv_xy = divide(mask(wp, True, True, False, -2100, 160, "uv XY"), tile, -1800, 160, "div XY")

        normal_ws = mel.create_material_expression(mat, unreal.MaterialExpressionPixelNormalWS, -2400, 420)
        normal_abs = mel.create_material_expression(mat, unreal.MaterialExpressionAbs, -2200, 420)
        connect(normal_ws, normal_abs, "abs normale", ("", "XYZ", "RGB"), ("", "Input"))
        axis_x = mask(normal_abs, True, False, False, -1900, 360, "axe X")
        axis_y = mask(normal_abs, False, True, False, -1900, 460, "axe Y")
        axis_z = mask(normal_abs, False, False, True, -1900, 560, "axe Z")
        weight_sum = add(add(axis_x, axis_y, -1600, 420, "somme XY"), axis_z, -1400, 460, "somme XYZ")
        weight_x = divide(axis_x, weight_sum, -1200, 360, "poids X")
        weight_y = divide(axis_y, weight_sum, -1200, 460, "poids Y")
        weight_z = divide(axis_z, weight_sum, -1200, 560, "poids Z")

        def triplanar(name, y, default_texture, normal=False):
            obj = tex_object(name, -1700, y)
            if default_texture:
                obj.set_editor_property("texture", default_texture)
            blended = None
            for uv, weight, yy, tag in (
                (uv_yz, weight_x, y, "YZ"),
                (uv_xz, weight_y, y + 70, "XZ"),
                (uv_xy, weight_z, y + 140, "XY"),
            ):
                sample = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -700, yy)
                if normal:
                    sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
                if default_texture:
                    sample.set_editor_property("texture", default_texture)
                connect(obj, sample, "%s tex %s" % (name, tag), ("", "RGB", "Output"), ("TextureObject", "Tex", "Texture"))
                connect(uv, sample, "%s uv %s" % (name, tag), ("", "RGB", "Output"), ("Coordinates", "UVs"))
                weighted = mul(sample, "RGB", weight, -350, yy, "%s * %s" % (name, tag))
                blended = weighted if blended is None else add(blended, weighted, -120, yy, "%s +" % name)
            return blended

        base_sample = triplanar("BaseColorTex", -200, default_color)
        tint = vector("BaseColor", unreal.LinearColor(1, 1, 1, 1), -200, 40)
        tinted = mul(base_sample, "", tint, 80, -40, "teinte albedo")
        albedo_ok = mel.connect_material_property(tinted, "", unreal.MaterialProperty.MP_BASE_COLOR)
        unreal.log("connect propriete BaseColor = %s" % albedo_ok)
        if not albedo_ok:
            failed_links.append("MP_BASE_COLOR")

        normal_sample = triplanar("NormalTex", 280, default_normal, True)
        vertex_n = mel.create_material_expression(mat, unreal.MaterialExpressionVertexNormalWS, -200, 520)
        use_normal = scalar("UseNormal", 1.0, -200, 680)
        normal_blend = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 80, 400)
        connect(vertex_n, normal_blend, "lerp normal A", ("", "RGB"), ("A", ""))
        connect(normal_sample, normal_blend, "lerp normal B", ("", "RGB"), ("B", ""))
        connect(use_normal, normal_blend, "lerp normal Alpha", ("",), ("Alpha", ""))
        normal_ok = mel.connect_material_property(normal_blend, "", unreal.MaterialProperty.MP_NORMAL)
        unreal.log("connect propriete Normal = %s" % normal_ok)
        if not normal_ok:
            failed_links.append("MP_NORMAL")

        rough_value = scalar("Roughness", 0.75, -200, 820)
        rough_sample = triplanar("RoughnessTex", 900, default_rough)
        rough_r = mask(rough_sample, True, False, False, 40, 900, "rough R")
        use_rough = scalar("UseRoughTex", 0.0, -200, 1040)
        blend = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 200, 900)
        connect(rough_value, blend, "lerp rough A", ("",), ("A", ""))
        connect(rough_r, blend, "lerp rough B", ("", "R", "RGB"), ("B", ""))
        connect(use_rough, blend, "lerp rough Alpha", ("",), ("Alpha", ""))
        rough_ok = mel.connect_material_property(blend, "", unreal.MaterialProperty.MP_ROUGHNESS)
        unreal.log("connect propriete Roughness = %s" % rough_ok)
        if not rough_ok:
            failed_links.append("MP_ROUGHNESS")

        metal = scalar("Metallic", 0.0, -480, 920)
        mel.connect_material_property(metal, "", unreal.MaterialProperty.MP_METALLIC)
        emissive = vector("Emissive", unreal.LinearColor(0, 0, 0, 1), -480, 1080)
        mel.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

        if failed_links:
            unreal.log_error("M_Surface : %d connexions ont echoue : %s" % (len(failed_links), ", ".join(failed_links)))
        else:
            unreal.log("M_Surface : toutes les connexions ont reussi.")
        mel.recompile_material(mat)
        compile_errors = None
        for method_name in ("get_compile_errors", "get_editor_compile_errors"):
            method = getattr(mat, method_name, None)
            if callable(method):
                compile_errors = list(method())
                break
        if compile_errors is None:
            library_method = getattr(mel, "get_compile_errors", None)
            if callable(library_method):
                compile_errors = list(library_method(mat))
        if compile_errors:
            unreal.log_error("M_Surface compile errors: " + " | ".join(str(item) for item in compile_errors))
        elif failed_links:
            unreal.log_error("M_Surface recompile termine, mais des connexions ont echoue. Le materiau peut retomber sur le damier.")
        else:
            unreal.log("M_Surface recompile_material termine sans erreur exposee par l'API. Cherchez 'Failed to compile' au-dessus : il ne doit pas y en avoir.")
        lib.save_asset(path)
        print("M_Surface triplanaire : UVScale en centimetres, normal et roughness branches. Echecs=%d" % len(failed_links))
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
