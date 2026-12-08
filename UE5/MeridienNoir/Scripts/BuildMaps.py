"""Cree une carte vide /Game/Maps/L_Marseille. Le niveau reste construit en C++ au lancement.

UnrealEditor-Cmd.exe MeridienNoir.uproject -ExecutePythonScript=Scripts/BuildMaps.py -unattended -nosplash
"""

import unreal


def main():
    unreal.EditorAssetLibrary.make_directory("/Game/Maps")
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    les.new_level("/Game/Maps/L_Marseille")
    les.save_current_level()
    print("Carte sauvee : /Game/Maps/L_Marseille")
    print("Le GameMode pose quand meme le port au BeginPlay. Cette carte est optionnelle.")


if __name__ == "__main__":
    main()
