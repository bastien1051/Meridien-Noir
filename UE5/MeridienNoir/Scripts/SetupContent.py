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


ANIM_CLIPS = ("Idle", "Walk", "Run", "Crouch_Walk", "Death")
ROLES = ("Hero", "Guard", "Hostage")


def set_prop(obj, names, value, label, quiet=False):
    """UE 5.8 a retire le prefixe b_ de plusieurs proprietes Interchange."""
    for name in names:
        try:
            obj.set_editor_property(name, value)
            if not quiet:
                shout("%s.%s = %s" % (label, name, value))
            return True
        except Exception as exc:
            shout("%s.%s absent (%s)" % (label, name, exc))
    return False


def list_role_assets(dest):
    lib = unreal.EditorAssetLibrary
    if not lib.does_directory_exist(dest):
        return []
    found = []
    for asset_path in lib.list_assets(dest, True, False):
        asset = lib.load_asset(asset_path)
        if asset:
            found.append(asset)
    return found


def is_anim_token(name):
    for token in ANIM_CLIPS:
        if name == token or name.startswith(token + "_") or name.startswith(token):
            return True
    return False


def role_materials(mesh):
    paths = []
    try:
        slots = mesh.get_editor_property("materials")
    except Exception:
        return paths
    for slot in slots:
        mat = None
        try:
            mat = slot.get_editor_property("material_interface")
        except Exception:
            mat = getattr(slot, "material_interface", None)
        if mat:
            paths.append(str(mat.get_path_name()))
    return paths


def texture_used_by(tex_path, material_paths):
    try:
        refs = unreal.EditorAssetLibrary.find_package_referencers_for_asset(tex_path, False)
    except Exception:
        return True
    for ref in refs:
        ref_s = str(ref)
        for mat in material_paths:
            if ref_s and (ref_s in mat or mat.startswith(ref_s)):
                return True
    return False


def delete_asset(asset, reason):
    path = asset.get_path_name()
    ok = unreal.EditorAssetLibrary.delete_asset(path)
    shout("Nettoyage %s : %s (%s)" % (path, "supprime" if ok else "ECHEC", reason))
    return ok


def cleanup_role_junk(role, mesh):
    dest = "/Game/Characters/Custom/" + role
    if not mesh:
        return
    skeleton = mesh.get_editor_property("skeleton")
    physics = None
    try:
        physics = mesh.get_editor_property("physics_asset")
    except Exception:
        physics = None
    keep = {mesh.get_path_name()}
    if skeleton:
        keep.add(skeleton.get_path_name())
    if physics:
        keep.add(physics.get_path_name())
    materials = role_materials(mesh)
    removed = 0
    for asset in list_role_assets(dest):
        path = asset.get_path_name()
        if path in keep:
            continue
        name = asset.get_name()
        if isinstance(asset, unreal.SkeletalMesh):
            if delete_asset(asset, "mesh d'anim " + name):
                removed += 1
            continue
        if isinstance(asset, unreal.Skeleton):
            # Les squelettes orphelins sont retires apres le rebind, pas ici.
            continue
        if asset.get_class().get_name() in ("PhysicsAsset",):
            if is_anim_token(name) and delete_asset(asset, "physique " + name):
                removed += 1
            continue
        if isinstance(asset, unreal.Texture):
            duplicate = is_anim_token(name) or name.endswith(("_1", "_01", "_2", "_02"))
            if duplicate and not texture_used_by(path, materials):
                if delete_asset(asset, "texture doublon " + name):
                    removed += 1
    shout("Nettoyage %s : %d assets d'anim retires" % (role, removed))


def make_interchange_task(filename, destination, destination_name):
    task = unreal.AssetImportTask()
    task.filename = filename
    task.destination_path = destination
    task.destination_name = destination_name
    task.automated = True
    task.save = True
    task.replace_existing = True
    return task


def skeletal_pipeline():
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    mesh_pipe = pipeline.get_editor_property("mesh_pipeline")
    set_prop(mesh_pipe, ("import_skeletal_meshes",), True, "Mesh")
    set_prop(mesh_pipe, ("import_static_meshes",), False, "Mesh")
    try:
        behavior = unreal.InterchangeCombineSkeletalMeshesBehavior.BY_SKELETON
        set_prop(mesh_pipe, ("combine_skeletal_meshes_behavior",), behavior, "Mesh")
    except Exception as exc:
        shout("combine_skeletal_meshes_behavior absent (%s)" % exc)
    material = pipeline.get_editor_property("material_pipeline")
    set_prop(material, ("import_materials", "b_import_materials"), True, "Material")
    return pipeline


# Garde les pipelines et le squelette vivants : Interchange stocke le squelette en pointeur faible.
HELD_OBJECTS = []


def hold(obj):
    if obj:
        HELD_OBJECTS.append(obj)
    return obj


def skel_path(skeleton):
    if not skeleton:
        return ""
    try:
        return skeleton.get_path_name()
    except Exception:
        return ""


def anim_skeleton(anim):
    if not anim:
        return None
    try:
        return anim.get_editor_property("skeleton")
    except Exception:
        return None


def same_skeleton(anim, skeleton):
    return skel_path(anim_skeleton(anim)) != "" and skel_path(anim_skeleton(anim)) == skel_path(skeleton)


def skeletal_settings(pipeline):
    """5.8 expose data sur certaines builds et properties dans l'API. On ecrit les deux."""
    found = []
    for attr in (
        "common_skeletal_meshes_and_animations_data",
        "common_skeletal_meshes_and_animations_properties",
    ):
        try:
            common = pipeline.get_editor_property(attr)
        except Exception as exc:
            shout("Pipeline %s absent (%s)" % (attr, exc))
            continue
        if common:
            shout("Pipeline squelette via %s" % attr)
            found.append(common)
    return found


def bind_role_skeleton(common, skeleton):
    set_prop(common, ("import_only_animations",), True, "Skeletal")
    set_prop(common, ("use_existing_skeleton",), True, "Skeletal")
    set_prop(common, ("try_auto_select_skeleton",), False, "Skeletal")
    set_prop(common, ("skeleton",), skeleton, "Skeletal")
    try:
        got = common.get_editor_property("skeleton")
    except Exception as exc:
        shout("Skeletal.skeleton illisible (%s)" % exc)
        return False
    shout("Skeletal.skeleton relu : %s" % (skel_path(got) or "None"))
    return skel_path(got) == skel_path(skeleton) and skel_path(skeleton) != ""


def configure_anim_pipeline(skeleton, clip):
    pipeline = hold(unreal.InterchangeGenericAssetsPipeline())
    hold(skeleton)
    mesh_pipe = pipeline.get_editor_property("mesh_pipeline")
    set_prop(mesh_pipe, ("import_skeletal_meshes",), False, "Mesh")
    set_prop(mesh_pipe, ("import_static_meshes",), False, "Mesh")
    commons = skeletal_settings(pipeline)
    if not commons or not any(bind_role_skeleton(common, skeleton) for common in commons):
        return None
    anim = pipeline.get_editor_property("animation_pipeline")
    set_prop(anim, ("import_animations",), True, "Anim")
    set_prop(pipeline, ("asset_name",), clip, "Pipeline")
    set_prop(pipeline, ("use_source_name_for_asset",), False, "Pipeline")
    material = pipeline.get_editor_property("material_pipeline")
    set_prop(material, ("import_materials", "b_import_materials"), False, "Material")
    return pipeline


def import_task(task):
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    imported = []
    for path in list(task.imported_object_paths):
        asset = unreal.EditorAssetLibrary.load_asset(str(path))
        if asset:
            imported.append(asset)
    return imported


def find_skeletal_mesh(role):
    dest = "/Game/Characters/Custom/" + role
    exact = unreal.EditorAssetLibrary.load_asset(dest + "/" + role)
    if isinstance(exact, unreal.SkeletalMesh):
        return exact
    best = None
    best_size = -1.0
    for asset in list_role_assets(dest):
        if not isinstance(asset, unreal.SkeletalMesh) or is_anim_token(asset.get_name()):
            continue
        bounds = asset.get_bounds()
        extent = bounds.box_extent
        size = extent.x * extent.x + extent.y * extent.y + extent.z * extent.z
        if size > best_size:
            best = asset
            best_size = size
    if best and best.get_name() != role:
        new_path = dest + "/" + role
        ok = unreal.EditorAssetLibrary.rename_asset(best.get_path_name(), new_path)
        shout("Mesh %s renomme vers %s : %s" % (best.get_name(), role, ok))
        renamed = unreal.EditorAssetLibrary.load_asset(new_path)
        if isinstance(renamed, unreal.SkeletalMesh):
            return renamed
    return best


def find_body_fbx(folder, role):
    exact = os.path.join(folder, role + ".fbx")
    if os.path.isfile(exact):
        return exact
    if not os.path.isdir(folder):
        return None
    for name in sorted(os.listdir(folder)):
        stem = os.path.splitext(name)[0]
        if name.lower().endswith(".fbx") and stem not in ANIM_CLIPS:
            return os.path.join(folder, name)
    return None


def import_role_mesh(role):
    folder = os.path.join(CONTENT, "External", "Characters", role)
    dest = "/Game/Characters/Custom/" + role
    existing = find_skeletal_mesh(role)
    if isinstance(existing, unreal.SkeletalMesh) and existing.get_name() == role:
        shout("Mesh %s deja present : %s" % (role, existing.get_path_name()))
        return existing
    fbx = find_body_fbx(folder, role)
    if not fbx:
        shout("Mesh %s : ECHEC fbx absent" % role)
        return existing
    task = make_interchange_task(fbx, dest, role)
    try:
        task.options = skeletal_pipeline()
    except Exception as exc:
        shout("Mesh %s : pipeline squelette ECHEC %s" % (role, exc))
    try:
        import_task(task)
    except Exception as exc:
        shout("Mesh %s : ECHEC import %s" % (role, exc))
        return None
    mesh = find_skeletal_mesh(role)
    if mesh:
        shout("Mesh %s : %s" % (role, mesh.get_path_name()))
    else:
        shout("Mesh %s : ECHEC aucun SkeletalMesh" % role)
    return mesh


def is_anim_sequence(asset):
    return asset is not None and asset.get_class().get_name() in ("AnimSequence", "AnimMontage", "AnimComposite")


def clip_names(clip):
    return (clip, clip + "_Anim", clip + "_anim")


def find_clip_anims(role, clip):
    dest = "/Game/Characters/Custom/" + role
    found = []
    seen = set()
    for name in clip_names(clip):
        asset = unreal.EditorAssetLibrary.load_asset(dest + "/" + name)
        if is_anim_sequence(asset) and asset.get_path_name() not in seen:
            found.append(asset)
            seen.add(asset.get_path_name())
    for candidate in list_role_assets(dest):
        if not is_anim_sequence(candidate) or candidate.get_path_name() in seen:
            continue
        name = candidate.get_name()
        if name in clip_names(clip) or name.startswith(clip + "_"):
            found.append(candidate)
            seen.add(candidate.get_path_name())
    return found


def clip_asset(role, clip):
    anims = find_clip_anims(role, clip)
    return anims[0] if anims else None


def purge_bad_clip(role, clip, skeleton):
    for anim in find_clip_anims(role, clip):
        if not same_skeleton(anim, skeleton):
            delete_asset(anim, "sequence sans le squelette %s" % role)


def assign_skeleton(anim, skeleton):
    if same_skeleton(anim, skeleton):
        return True
    try:
        anim.set_editor_property("skeleton", skeleton)
    except Exception as exc:
        shout("Reassign set_editor_property %s ECHEC %s" % (anim.get_name(), exc))
    if same_skeleton(anim, skeleton):
        shout("Clip %s squelette reassigne" % anim.get_name())
        unreal.EditorAssetLibrary.save_loaded_asset(anim)
        return True
    for method_name in ("set_skeleton", "replace_skeleton"):
        method = getattr(anim, method_name, None)
        if not callable(method):
            continue
        try:
            method(skeleton)
        except Exception as exc:
            shout("Reassign %s %s ECHEC %s" % (method_name, anim.get_name(), exc))
            continue
        if same_skeleton(anim, skeleton):
            shout("Clip %s squelette via %s" % (anim.get_name(), method_name))
            unreal.EditorAssetLibrary.save_loaded_asset(anim)
            return True
    return False


def as_asset_list(result):
    assets = []
    if result is None:
        return assets
    if isinstance(result, (list, tuple)):
        for item in result:
            assets.extend(as_asset_list(item))
        return assets
    if hasattr(result, "get_class"):
        assets.append(result)
    return assets


def import_via_interchange(filename, dest, clip, skeleton):
    pipeline = configure_anim_pipeline(skeleton, clip)
    if not pipeline:
        shout("Clip %s : pipeline Interchange sans squelette" % clip)
        return []
    try:
        source = unreal.InterchangeManager.create_source_data(filename)
        params = unreal.ImportAssetParameters()
        params.is_automated = True
        params.replace_existing = True
        try:
            params.set_editor_property("destination_name", clip)
        except Exception as exc:
            shout("destination_name absent (%s)" % exc)
        try:
            params.override_pipelines.append(pipeline)
        except Exception:
            params.override_pipelines.append(unreal.SoftObjectPath(pipeline.get_path_name()))
        hold(params)
        manager = unreal.InterchangeManager.get_interchange_manager_scripted()
        result = manager.import_asset(dest, source, params)
        assets = as_asset_list(result)
        shout("Interchange %s : %d objets" % (clip, len(assets)))
        return assets
    except Exception as exc:
        shout("Interchange %s ECHEC %s" % (clip, exc))
        return []


def import_via_fbx_factory(filename, dest, clip, skeleton):
    task = make_interchange_task(filename, dest, clip)
    try:
        options = hold(unreal.FbxImportUI())
        options.set_editor_property("automated_import_should_detect_type", False)
        options.set_editor_property("import_mesh", False)
        options.set_editor_property("import_as_skeletal", True)
        options.set_editor_property("import_animations", True)
        options.set_editor_property("skeleton", skeleton)
        try:
            options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)
        except Exception as exc:
            shout("FBXIT_ANIMATION absent (%s)" % exc)
        task.factory = unreal.FbxFactory()
        task.options = options
        shout("FBX factory %s squelette %s" % (clip, skel_path(skeleton)))
        return import_task(task)
    except Exception as exc:
        shout("FBX factory %s ECHEC %s" % (clip, exc))
        return []


def new_anim_sequences(imported, role, clip, before):
    anims = [asset for asset in imported if is_anim_sequence(asset)]
    if anims:
        return anims
    for asset in list_role_assets("/Game/Characters/Custom/" + role):
        if is_anim_sequence(asset) and asset.get_path_name() not in before and (
            asset.get_name() in clip_names(clip) or asset.get_name().startswith(clip)
        ):
            anims.append(asset)
    return anims


def canonicalize_clip(role, clip, anim):
    dest = "/Game/Characters/Custom/%s/%s" % (role, clip)
    package = anim.get_path_name().split(".")[0]
    if package == dest:
        return anim
    occupying = unreal.EditorAssetLibrary.load_asset(dest)
    if occupying and occupying.get_path_name() != anim.get_path_name():
        delete_asset(occupying, "libere le nom " + clip)
    ok = unreal.EditorAssetLibrary.rename_asset(anim.get_path_name(), dest)
    shout("Clip %s renomme vers %s : %s" % (anim.get_name(), clip, ok))
    renamed = unreal.EditorAssetLibrary.load_asset(dest)
    return renamed if is_anim_sequence(renamed) else anim


def settle_clip(role, clip, skeleton, imported):
    anims = [asset for asset in imported if is_anim_sequence(asset)]
    if not anims:
        anims = find_clip_anims(role, clip)
    for anim in anims:
        if not same_skeleton(anim, skeleton):
            assign_skeleton(anim, skeleton)
        if same_skeleton(anim, skeleton):
            return canonicalize_clip(role, clip, anim)
    return None


def import_role_anim(role, clip, skeleton):
    folder = os.path.join(CONTENT, "External", "Characters", role)
    filename = os.path.join(folder, clip + ".fbx")
    dest = "/Game/Characters/Custom/" + role
    if not os.path.isfile(filename):
        shout("Clip %s/%s : ECHEC fbx absent" % (role, clip))
        return False
    purge_bad_clip(role, clip, skeleton)
    if any(same_skeleton(anim, skeleton) for anim in find_clip_anims(role, clip)):
        anim = settle_clip(role, clip, skeleton, find_clip_anims(role, clip))
        if anim and same_skeleton(anim, skeleton):
            shout("Clip %s/%s deja sur %s" % (role, clip, skel_path(skeleton)))
            return True
    before = {asset.get_path_name() for asset in list_role_assets(dest)}
    imported = import_via_interchange(filename, dest, clip, skeleton)
    anim = settle_clip(role, clip, skeleton, new_anim_sequences(imported, role, clip, before))
    if not anim or not same_skeleton(anim, skeleton):
        shout("Clip %s/%s : Interchange sans le squelette du role, repli FBX" % (role, clip))
        purge_bad_clip(role, clip, skeleton)
        before = {asset.get_path_name() for asset in list_role_assets(dest)}
        imported = import_via_fbx_factory(filename, dest, clip, skeleton)
        anim = settle_clip(role, clip, skeleton, new_anim_sequences(imported, role, clip, before))
    if anim and same_skeleton(anim, skeleton):
        shout("Clip %s/%s squelette ok %s" % (role, clip, skel_path(anim_skeleton(anim))))
        return True
    shout("Clip %s/%s : ECHEC squelette %s" % (role, clip, skel_path(anim_skeleton(anim)) or "aucun"))
    return False


def log_role_clips(role, skeleton):
    states = []
    for clip in ANIM_CLIPS:
        anim = clip_asset(role, clip)
        states.append("ok" if anim and same_skeleton(anim, skeleton) else "absent")
    shout(
        "Clips %s : idle %s, walk %s, run %s, crouch %s, mort %s"
        % (role, states[0], states[1], states[2], states[3], states[4])
    )


def drop_orphan_skeletons(role, skeleton):
    dest = "/Game/Characters/Custom/" + role
    for asset in list_role_assets(dest):
        if not isinstance(asset, unreal.Skeleton):
            continue
        if skel_path(asset) == skel_path(skeleton):
            continue
        referenced = False
        for other in list_role_assets(dest):
            if is_anim_sequence(other) and skel_path(anim_skeleton(other)) == skel_path(asset):
                referenced = True
                break
        if not referenced:
            delete_asset(asset, "squelette orphelin " + asset.get_name())


def import_characters():
    """Mesh <Role>.fbx, puis les 5 clips sur le squelette de ce mesh. ok exige ce squelette."""
    for role in ROLES:
        folder = os.path.join(CONTENT, "External", "Characters", role)
        if not os.path.isdir(folder):
            shout("Clips %s : ECHEC dossier absent" % role)
            continue
        mesh = import_role_mesh(role)
        if not mesh:
            log_role_clips(role, None)
            continue
        skeleton = mesh.get_editor_property("skeleton")
        hold(skeleton)
        if not skeleton:
            shout("Clips %s : ECHEC squelette absent" % role)
            log_role_clips(role, None)
            continue
        shout("Squelette %s : %s" % (role, skel_path(skeleton)))
        for clip in ANIM_CLIPS:
            import_role_anim(role, clip, skeleton)
        drop_orphan_skeletons(role, skeleton)
        cleanup_role_junk(role, mesh)
        log_role_clips(role, skeleton)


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
    # 5.8 : import_static_meshes. L'ancien nom b_import_static_meshes n'existe plus.
    set_prop(mesh_pipe, ("import_static_meshes",), True, "FabMesh")
    set_prop(mesh_pipe, ("import_skeletal_meshes",), False, "FabMesh")
    common = mesh_pipe.get_editor_property("common_meshes_properties")
    try:
        set_prop(common, ("force_all_mesh_as_type",), unreal.InterchangeForceMeshType.IFMT_STATIC_MESH, "FabMesh")
    except Exception as exc:
        shout("Fab force_all_mesh_as_type absent (%s)" % exc)
    material = pipeline.get_editor_property("material_pipeline")
    set_prop(material, ("import_materials", "b_import_materials"), True, "FabMaterial")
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


def is_normal_map(name):
    low = name.lower()
    return "normal" in low or "_nor" in low or low.endswith("_n")


def clamp_one_texture(asset, max_size, character):
    name = asset.get_name()
    normal = is_normal_map(name)
    if character:
        group = unreal.TextureGroup.TEXTUREGROUP_CHARACTER_NORMAL_MAP if normal else unreal.TextureGroup.TEXTUREGROUP_CHARACTER
    else:
        group = unreal.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP if normal else unreal.TextureGroup.TEXTUREGROUP_WORLD
    set_prop(asset, ("max_texture_size",), int(max_size), name, True)
    set_prop(asset, ("lod_group",), group, name, True)
    set_prop(asset, ("never_stream",), False, name, True)
    try:
        asset.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
    except Exception:
        pass
    unreal.EditorAssetLibrary.save_loaded_asset(asset)


def clamp_textures_in(folder, max_size, character, label):
    lib = unreal.EditorAssetLibrary
    if not lib.does_directory_exist(folder):
        shout("Textures %s : dossier absent" % label)
        return
    count = 0
    for asset_path in lib.list_assets(folder, True, False):
        asset = lib.load_asset(asset_path)
        if not isinstance(asset, unreal.Texture):
            continue
        try:
            clamp_one_texture(asset, max_size, character)
            count += 1
        except Exception as exc:
            shout("Textures %s : ECHEC %s (%s)" % (label, asset_path, exc))
    shout("Textures %s : %d a %d, LOD Character, streaming oui" % (label, count, max_size))


def clamp_imported_textures():
    clamp_textures_in("/Game/Characters/Custom/Hero", 2048, True, "Hero")
    clamp_textures_in("/Game/Characters/Custom/Guard", 1024, True, "Guard")
    clamp_textures_in("/Game/Characters/Custom/Hostage", 1024, True, "Hostage")
    clamp_textures_in("/Game/Fab", 1024, True, "Fab")


def main():
    os.makedirs(CONTENT, exist_ok=True)
    copy_mannequin()
    import_external()
    import_models()
    import_fab()
    import_characters()
    clamp_imported_textures()
    fix_normal_maps()
    try_material()
    unreal.EditorAssetLibrary.save_directory("/Game")
    print("Setup termine. Les MetaHumans se branchent plus tard : voir BUILD.md.")


if __name__ == "__main__":
    main()
