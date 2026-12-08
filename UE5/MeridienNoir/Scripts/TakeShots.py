"""Lance la prise de vues si l'editeur a deja un monde.

En jeu, preferez :
  UnrealEditor.exe MeridienNoir.uproject -game -ExecCmds="MN.TakeShots" -windowed -ResX=1600 -ResY=900
Les PNG arrivent dans Saved/Screenshots.
"""

import unreal

world = unreal.EditorLevelLibrary.get_editor_world()
unreal.SystemLibrary.execute_console_command(world, "MN.TakeShots")
print("Commande MN.TakeShots envoyee.")
