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


def shout(message):
    unreal.log(message)
    unreal.log_warning(message)


FAB_FOLDERS = (
    "freight_shipping_container_rusted_gltf",
    "chain_link_fence_gltf",
    "dirty_leaking_concrete_wall_gltf",
    "door_pack_free_gltf",
    "entrance_to_abandoned_machine_factory_swiderski_gltf",
    "wall_ceiling_floor_module_laid_out",
)

# Cible en centimetres. Le jeu reapplique le meme facteur depuis les bornes du mesh.
FAB_SCALE = {
    "freight_shipping_container_rusted_gltf": ("longueur", 606.0, False),
    "chain_link_fence_gltf": ("hauteur", 220.0, True),
    "dirty_leaking_concrete_wall_gltf": ("hauteur", 300.0, True),
    "door_pack_free_gltf": ("hauteur", 210.0, True),
    "entrance_to_abandoned_machine_factory_swiderski_gltf": ("largeur", 1000.0, False),
}


def fab_static_meshes(dest):
    lib = unreal.EditorAssetLibrary
    if not lib.does_directory_exist(dest):
        return []
    meshes = []
    for asset_path in lib.list_assets(dest, True, False):
        asset = lib.load_asset(asset_path)
        if isinstance(asset, unreal.StaticMesh):
            meshes.append(asset)
    return meshes


def fab_complex_collision(mesh):
    try:
        body = mesh.get_editor_property("body_setup")
        if body:
            body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            unreal.EditorAssetLibrary.save_loaded_asset(mesh)
    except Exception as exc:
        shout("Fab collision %s : %s" % (mesh.get_name(), exc))


def fab_bounds_cm(meshes):
    lo = [1.0e12, 1.0e12, 1.0e12]
    hi = [-1.0e12, -1.0e12, -1.0e12]
    for mesh in meshes:
        bounds = mesh.get_bounds()
        origin = bounds.origin
        extent = bounds.box_extent
        coords = (origin.x, origin.y, origin.z)
        half = (extent.x, extent.y, extent.z)
        for axis in range(3):
            lo[axis] = min(lo[axis], coords[axis] - half[axis])
            hi[axis] = max(hi[axis], coords[axis] + half[axis])
    return (hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2])


def fab_choose_meshes(meshes):
    """Un pack de variantes (portes cote a cote) ne garde que la plus grande. Une facade en morceaux les garde tous."""
    if len(meshes) < 2:
        return meshes

    def score(mesh):
        extent = mesh.get_bounds().box_extent
        return extent.x * extent.x + extent.y * extent.y + extent.z * extent.z

    ranked = sorted(meshes, key=score, reverse=True)
    if score(ranked[1]) <= score(ranked[0]) * 0.45:
        return meshes
    origin_a = ranked[0].get_bounds().origin
    origin_b = ranked[1].get_bounds().origin
    spread = ((origin_a.x - origin_b.x) ** 2 + (origin_a.y - origin_b.y) ** 2 + (origin_a.z - origin_b.z) ** 2) ** 0.5
    union = fab_bounds_cm(meshes)
    if spread > max(union) * 0.25:
        return [ranked[0]]
    return meshes


def log_fab_scale(name, meshes):
    spec = FAB_SCALE.get(name)
    if not spec or not meshes:
        return
    label, target, by_height = spec
    size = fab_bounds_cm(fab_choose_meshes(meshes))
    axis = size[2] if by_height else max(size[0], size[1])
    if axis <= 0.001:
        shout("Fab scale %s : bornes vides" % name)
        return
    factor = target / axis
    shout(
        "Fab scale %s : bornes %.1f x %.1f x %.1f cm, facteur %.4f vers %.0f cm (%s)."
        % (name, size[0], size[1], size[2], factor, target, label)
    )


def fab_source_files(folder):
    scene = os.path.join(folder, "scene.gltf")
    if os.path.isfile(scene):
        return [scene]
    found = []
    if not os.path.isdir(folder):
        return found
    for name in sorted(os.listdir(folder)):
        if name.lower().endswith((".gltf", ".glb", ".fbx")):
            found.append(os.path.join(folder, name))
    return found


def make_fab_task(filename, destination, with_pipeline):
    task = unreal.AssetImportTask()
    task.filename = filename
    task.destination_path = destination
    task.automated = True
    task.save = True
    task.replace_existing = False
    if not with_pipeline:
        return task
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    mesh_pipe = pipeline.get_editor_property("mesh_pipeline")
    mesh_pipe.set_editor_property("b_import_static_meshes", True)
    common = mesh_pipe.get_editor_property("common_meshes_properties")
    common.set_editor_property("force_all_mesh_as_type", unreal.InterchangeForceMeshType.IFMT_STATIC_MESH)
    material = pipeline.get_editor_property("material_pipeline")
    for prop in ("b_import_materials", "import_materials"):
        try:
            material.set_editor_property(prop, True)
        except Exception:
            pass
    task.options = pipeline
    return task


def import_one_fab(name):
    folder = os.path.join(CONTENT, "External", "Fab", name)
    dest = "/Game/Fab/" + name
    existing = fab_static_meshes(dest)
    if existing:
        for mesh in existing:
            fab_complex_collision(mesh)
        shout("Fab import %s : %d meshes" % (name, len(existing)))
        log_fab_scale(name, existing)
        return
    if not os.path.isdir(folder):
        shout("Fab import %s : ECHEC dossier absent" % name)
        return
    sources = fab_source_files(folder)
    if not sources:
        shout("Fab import %s : ignore (pas de gltf ni fbx)" % name)
        return
    meshes = []
    for with_pipeline in (True, False):
        tasks = []
        try:
            tasks = [make_fab_task(path, dest, with_pipeline) for path in sources]
            unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
        except Exception as exc:
            shout("Fab import %s : ECHEC %s" % (name, exc))
            if with_pipeline:
                continue
            return
        meshes = fab_static_meshes(dest)
        if not meshes:
            for task in tasks:
                for imported in list(task.imported_object_paths):
                    asset = unreal.EditorAssetLibrary.load_asset(str(imported))
                    if isinstance(asset, unreal.StaticMesh):
                        meshes.append(asset)
        if meshes or not with_pipeline:
            break
        shout("Fab import %s : pipeline Interchange sans mesh, nouvel essai sans options." % name)
    if not meshes:
        shout("Fab import %s : ECHEC aucun static mesh" % name)
        return
    for mesh in meshes:
        fab_complex_collision(mesh)
    shout("Fab import %s : %d meshes" % (name, len(meshes)))
    log_fab_scale(name, meshes)


def import_fab():
    for name in FAB_FOLDERS:
        try:
            import_one_fab(name)
        except Exception as exc:
            shout("Fab import %s : ECHEC %s" % (name, exc))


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

        def tex(name, texture, x, y, normal=False):
            node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, x, y)
            node.set_editor_property("parameter_name", name)
            if texture:
                node.set_editor_property("texture", texture)
            if normal:
                node.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
            return node

        failed_links = []

        def shout(message):
            # -stdout drops LogPython Display. Warning is what the setup log actually keeps.
            unreal.log(message)
            unreal.log_warning(message)

        try:
            unreal.SystemLibrary.execute_console_command(None, "log LogPython All")
            shout("LogPython verbosity = All")
        except Exception as exc:
            shout("log LogPython All impossible: %s" % exc)

        def connect(src, dst, label, src_pins, dst_pins):
            src_name = src.get_class().get_name() if src else "?"
            dst_name = dst.get_class().get_name() if dst else "?"
            for src_pin in src_pins:
                for dst_pin in dst_pins:
                    ok = mel.connect_material_expressions(src, src_pin, dst, dst_pin)
                    shout("connect %s | %s.'%s' -> %s.'%s' = %s" % (label, src_name, src_pin, dst_name, dst_pin, ok))
                    if ok:
                        return True
            failed_links.append(label)
            shout("ECHEC connexion %s (%s -> %s)" % (label, src_name, dst_name))
            return False

        def wire_property(node, prop, label):
            ok = mel.connect_material_property(node, "", prop)
            shout("connect propriete %s = %s" % (label, ok))
            if not ok:
                failed_links.append(label)
            return ok

        def load_tex(*candidates):
            for candidate in candidates:
                asset = lib.load_asset(candidate)
                if asset:
                    shout("texture par defaut : " + candidate)
                    return asset
            shout("aucune texture par defaut parmi " + ", ".join(candidates))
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

        # Mesh UV * UVScale. No WorldPosition, no PixelNormalWS: those loops fail the Normal compile.
        texcoord = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -900, 0)
        tile = scalar("UVScale", 4.0, -900, 180)
        uv = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -600, 40)
        connect(texcoord, uv, "UV.A", ("", "RGB"), ("A", ""))
        connect(tile, uv, "UV.B", ("",), ("B", ""))

        base_sample = tex("BaseColorTex", default_color, -300, -220)
        connect(uv, base_sample, "albedo UV", ("", "RGB"), ("Coordinates", "UVs"))
        tint = vector("BaseColor", unreal.LinearColor(1, 1, 1, 1), -300, -40)
        tinted = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 40, -120)
        connect(base_sample, tinted, "teinte.A", ("", "RGB"), ("A", ""))
        connect(tint, tinted, "teinte.B", ("", "RGB"), ("B", ""))
        wire_property(tinted, unreal.MaterialProperty.MP_BASE_COLOR, "BaseColor")

        flat_normal = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -300, 220)
        flat_normal.set_editor_property("constant", unreal.LinearColor(0, 0, 1, 1))
        normal_sample = tex("NormalTex", default_normal, -300, 380, True)
        connect(uv, normal_sample, "normal UV", ("", "RGB"), ("Coordinates", "UVs"))
        use_normal = scalar("UseNormal", 0.0, -300, 560)
        normal_blend = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 40, 360)
        connect(flat_normal, normal_blend, "lerp normal A", ("", "RGB"), ("A", ""))
        connect(normal_sample, normal_blend, "lerp normal B", ("", "RGB"), ("B", ""))
        connect(use_normal, normal_blend, "lerp normal Alpha", ("",), ("Alpha", ""))
        wire_property(normal_blend, unreal.MaterialProperty.MP_NORMAL, "Normal")

        rough_value = scalar("Roughness", 0.75, -300, 700)
        rough_sample = tex("RoughnessTex", default_rough, -300, 860)
        connect(uv, rough_sample, "rough UV", ("", "RGB"), ("Coordinates", "UVs"))
        use_rough = scalar("UseRoughTex", 0.0, -300, 1040)
        blend = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 40, 860)
        connect(rough_value, blend, "lerp rough A", ("",), ("A", ""))
        connect(rough_sample, blend, "lerp rough B", ("R", "RGB", ""), ("B", ""))
        connect(use_rough, blend, "lerp rough Alpha", ("",), ("Alpha", ""))
        wire_property(blend, unreal.MaterialProperty.MP_ROUGHNESS, "Roughness")

        metal = scalar("Metallic", 0.0, -300, 1180)
        wire_property(metal, unreal.MaterialProperty.MP_METALLIC, "Metallic")
        emissive = vector("Emissive", unreal.LinearColor(0, 0, 0, 1), -300, 1320)
        wire_property(emissive, unreal.MaterialProperty.MP_EMISSIVE_COLOR, "Emissive")

        if failed_links:
            shout("M_Surface : %d connexions ont echoue : %s" % (len(failed_links), ", ".join(failed_links)))
        else:
            shout("M_Surface : toutes les connexions ont reussi.")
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
            shout("M_Surface compile errors: " + " | ".join(str(item) for item in compile_errors))
        elif failed_links:
            shout("M_Surface recompile termine, mais des connexions ont echoue. Le materiau peut retomber sur le damier.")
        else:
            shout("M_Surface recompile_material termine. Pas de PixelNormalWS. Cherchez 'Failed to compile' au-dessus : il ne doit pas y en avoir.")
        lib.save_asset(path)
        shout("M_Surface UV mesh x UVScale. Echecs=%d" % len(failed_links))
    except Exception as exc:
        print("Materiau non cree (le jeu reste jouable avec les materiaux moteur) :", exc)


def main():
    os.makedirs(CONTENT, exist_ok=True)
    copy_mannequin()
    import_external()
    import_models()
    import_fab()
    import_characters()
    fix_normal_maps()
    try_material()
    unreal.EditorAssetLibrary.save_directory("/Game")
    print("Setup termine. Les MetaHumans se branchent plus tard : voir BUILD.md.")


if __name__ == "__main__":
    main()
