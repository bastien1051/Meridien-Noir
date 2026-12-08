"""Télécharge des textures et un HDRI CC0. Python 3 standard, sans l'éditeur.

Usage (depuis UE5/MeridienNoir) :
  py -3 Scripts/DownloadAssets.py
"""

import os
import sys
import urllib.request

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "Content", "External")

FILES = {
    "dikhololo_night_1k.hdr": "https://dl.polyhaven.org/file/ph-assets/HDRIs/hdr/1k/dikhololo_night_1k.hdr",
    "concrete_floor_worn_001_diff_1k.jpg": "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/concrete_floor_worn_001/concrete_floor_worn_001_diff_1k.jpg",
    "concrete_floor_worn_001_nor_gl_1k.jpg": "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/concrete_floor_worn_001/concrete_floor_worn_001_nor_gl_1k.jpg",
    "concrete_floor_worn_001_rough_1k.jpg": "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/concrete_floor_worn_001/concrete_floor_worn_001_rough_1k.jpg",
    "rusty_metal_02_diff_1k.jpg": "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/rusty_metal_02/rusty_metal_02_diff_1k.jpg",
    "rusty_metal_02_nor_gl_1k.jpg": "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/rusty_metal_02/rusty_metal_02_nor_gl_1k.jpg",
    "rusty_metal_02_rough_1k.jpg": "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/rusty_metal_02/rusty_metal_02_rough_1k.jpg",
    "Concrete034_1K-JPG.zip": "https://ambientcg.com/get?file=Concrete034_1K-JPG.zip",
}


def main():
    os.makedirs(OUT, exist_ok=True)
    ok = 0
    for name, url in FILES.items():
        dest = os.path.join(OUT, name)
        if os.path.isfile(dest) and os.path.getsize(dest) > 1000:
            print("deja present", name)
            ok += 1
            continue
        print("telechargement", name)
        try:
            request = urllib.request.Request(
                url,
                headers={
                    "User-Agent": "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36",
                    "Accept": "*/*",
                    "Referer": "https://ambientcg.com/",
                },
            )
            with urllib.request.urlopen(request, timeout=120) as response, open(dest, "wb") as handle:
                handle.write(response.read())
            print("  ", os.path.getsize(dest), "octets")
            ok += 1
        except Exception as exc:
            print("  ECHEC", exc)
    print("Termine :", ok, "/", len(FILES))
    print("Licences : Poly Haven et ambientCG sont CC0.")
    print("Ensuite, dans l'editeur : Scripts/SetupContent.py")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
