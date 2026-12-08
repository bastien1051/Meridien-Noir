"""Télécharge textures, HDRI et modèles CC0. Python 3 standard, sans l'éditeur.

Usage (depuis UE5/MeridienNoir) :
  py -3 Scripts/DownloadAssets.py
"""

import json
import os
import sys
import urllib.request
import zipfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "Content", "External")
MODELS = os.path.join(OUT, "Models")
UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36"

FILES = {
    "dikhololo_night_1k.hdr": "https://dl.polyhaven.org/file/ph-assets/HDRIs/hdr/1k/dikhololo_night_1k.hdr",
    "concrete_floor_worn_001_diff_1k.jpg": "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/concrete_floor_worn_001/concrete_floor_worn_001_diff_1k.jpg",
    "concrete_floor_worn_001_nor_gl_1k.jpg": "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/concrete_floor_worn_001/concrete_floor_worn_001_nor_gl_1k.jpg",
    "concrete_floor_worn_001_rough_1k.jpg": "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/concrete_floor_worn_001/concrete_floor_worn_001_rough_1k.jpg",
    "rusty_metal_02_diff_1k.jpg": "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/rusty_metal_02/rusty_metal_02_diff_1k.jpg",
    "rusty_metal_02_nor_gl_1k.jpg": "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/rusty_metal_02/rusty_metal_02_nor_gl_1k.jpg",
    "rusty_metal_02_rough_1k.jpg": "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/rusty_metal_02/rusty_metal_02_rough_1k.jpg",
    "asphalt_02_diff_1k.jpg": "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/asphalt_02/asphalt_02_diff_1k.jpg",
    "asphalt_02_nor_gl_1k.jpg": "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/asphalt_02/asphalt_02_nor_gl_1k.jpg",
    "asphalt_02_rough_1k.jpg": "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/asphalt_02/asphalt_02_rough_1k.jpg",
    "Concrete034_1K-JPG.zip": "https://ambientcg.com/get?file=Concrete034_1K-JPG.zip",
}

# Quai : caisses, tonneaux, grillage, lampadaire, canot, gilet, barrière, lampe d'atelier.
MODEL_IDS = [
    "wooden_crate_01",
    "old_military_crate",
    "Barrel_01",
    "modular_chainlink_fence",
    "street_lamp_01",
    "lifebuoy",
    "concrete_road_barrier",
    "hanging_industrial_lamp",
]


def fetch(url):
    request = urllib.request.Request(
        url,
        headers={
            "User-Agent": UA,
            "Accept": "*/*",
            "Referer": "https://polyhaven.com/",
        },
    )
    with urllib.request.urlopen(request, timeout=180) as response:
        return response.read()


def save(url, dest):
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    if os.path.isfile(dest) and os.path.getsize(dest) > 1000:
        print("deja present", os.path.basename(dest))
        return True
    print("telechargement", os.path.basename(dest))
    try:
        data = fetch(url)
        with open(dest, "wb") as handle:
            handle.write(data)
        print("  ", len(data), "octets")
        return True
    except Exception as exc:
        print("  ECHEC", exc)
        return False


def extract_concrete(zip_path):
    if not os.path.isfile(zip_path):
        return
    wanted = []
    try:
        with zipfile.ZipFile(zip_path) as archive:
            for info in archive.infolist():
                base = os.path.basename(info.filename)
                low = base.lower()
                if not low.endswith((".jpg", ".jpeg", ".png")):
                    continue
                if "color" in low or "albedo" in low or "_diff" in low:
                    name = "Concrete034_1K_Color.jpg"
                elif "normal" in low:
                    name = "Concrete034_1K_NormalGL.jpg"
                elif "rough" in low:
                    name = "Concrete034_1K_Roughness.jpg"
                else:
                    continue
                dest = os.path.join(OUT, name)
                with archive.open(info) as src, open(dest, "wb") as dst:
                    dst.write(src.read())
                wanted.append(name)
    except Exception as exc:
        print("  zip Concrete034 illisible", exc)
        return
    print("Concrete034 extrait :", ", ".join(wanted) or "rien")


def walk_urls(node, found):
    if isinstance(node, dict):
        url = node.get("url")
        if isinstance(url, str):
            found.append(url)
        for value in node.values():
            walk_urls(value, found)
    elif isinstance(node, list):
        for value in node:
            walk_urls(value, found)


def download_model(asset_id):
    folder = os.path.join(MODELS, asset_id)
    os.makedirs(folder, exist_ok=True)
    try:
        meta = json.loads(fetch("https://api.polyhaven.com/files/" + asset_id))
    except Exception as exc:
        print("  API", asset_id, exc)
        return False
    urls = []
    walk_urls(meta, urls)
    fbx = None
    fbx_size = 0
    def find_fbx(node):
        nonlocal fbx, fbx_size
        if isinstance(node, dict):
            url = node.get("url")
            if isinstance(url, str) and "/fbx/1k/" in url and url.lower().endswith(".fbx"):
                fbx = url
                fbx_size = int(node.get("size") or 0)
                return
            for value in node.values():
                find_fbx(value)
                if fbx:
                    return
    find_fbx(meta)
    if not fbx:
        print("  pas de FBX 1k pour", asset_id)
        return False
    if fbx_size > 8 * 1024 * 1024:
        print("  ignore", asset_id, "FBX", fbx_size, "octets (> 8 Mo)")
        return False
    fbx_path = os.path.join(folder, asset_id + ".fbx")
    if not save(fbx, fbx_path):
        return False
    if os.path.getsize(fbx_path) > 8 * 1024 * 1024:
        print("  ignore", asset_id, "fichier > 8 Mo")
        os.remove(fbx_path)
        return False
    referenced = set()
    try:
        blob = open(fbx_path, "rb").read().decode("latin1", errors="ignore")
        for token in blob.replace("\\", "/").split("\x00"):
            if "textures/" in token and "." in token:
                referenced.add(os.path.basename(token.split("textures/")[-1].split()[0]))
    except Exception:
        referenced = set()
    tex_dir = os.path.join(folder, "textures")
    got = 0
    for url in urls:
        if "/1k/" not in url:
            continue
        low = url.lower()
        if not (low.endswith(".jpg") or low.endswith(".jpeg") or low.endswith(".exr")):
            continue
        name = os.path.basename(url.split("?")[0])
        if referenced and name not in referenced:
            continue
        if save(url, os.path.join(tex_dir, name)):
            got += 1
    print("  textures", asset_id, got)
    return True


def main():
    os.makedirs(OUT, exist_ok=True)
    ok = 0
    for name, url in FILES.items():
        if save(url, os.path.join(OUT, name)):
            ok += 1
    extract_concrete(os.path.join(OUT, "Concrete034_1K-JPG.zip"))
    models_ok = 0
    for asset_id in MODEL_IDS:
        print("modele", asset_id)
        if download_model(asset_id):
            models_ok += 1
    print("Termine :", ok, "/", len(FILES), "fichiers,", models_ok, "/", len(MODEL_IDS), "modeles")
    print("Licences : Poly Haven et ambientCG sont CC0.")
    print("Ensuite, dans l'editeur : Scripts/SetupContent.py")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
