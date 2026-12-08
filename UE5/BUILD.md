# Méridien Noir — compiler et lancer sous Unreal Engine 5.8

Projet : `UE5/MeridienNoir/MeridienNoir.uproject`  
Moteur attendu : `C:\Users\basti\Epic Games\UE_5.8`  
`EngineAssociation` est `"5.8"`.  
Le dossier Godot à la racine du dépôt n'est pas modifié. `UE5/.gdignore` empêche Godot d'importer ce dossier (la release Godot reste le zip déjà publié).

Cible : RTX 2050 4 Go, Ryzen 5 7535HS, 16 Go. Le jeu démarre en qualité **Moyenne** : Lumen en ray tracing logiciel (pas de DXR), TSR à 75 %, virtual shadow maps, brouillard volumétrique allégé, pool de textures 1400 Mo. Nanite est activé pour les meshes importés. Pas de DLSS.

## 1. Générer et compiler l'éditeur

PowerShell, depuis n'importe quel dossier. Les chemins avec espaces sont entre guillemets.

```bat
"C:\Users\basti\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" MeridienNoirEditor Win64 Development -Project="C:\chemin\vers\Meridien-Noir\UE5\MeridienNoir\MeridienNoir.uproject" -WaitMutex
```

Remplacez `C:\chemin\vers\Meridien-Noir` par le clone. Exemple si le dépôt est dans `C:\src\Meridien-Noir` :

```bat
"C:\Users\basti\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" MeridienNoirEditor Win64 Development -Project="C:\src\Meridien-Noir\UE5\MeridienNoir\MeridienNoir.uproject" -WaitMutex
```

Cette commande appelle UnrealBuildTool. Les Build Tools VS2022 (MSVC, Windows SDK) suffisent : pas besoin d'ouvrir Visual Studio. La première compilation dure longtemps.

Binaire produit :

`UE5\MeridienNoir\Binaries\Win64\UnrealEditor-MeridienNoir.dll`  
et l'éditeur du moteur charge le module.

## 2. Lancer l'éditeur

```bat
"C:\Users\basti\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" "C:\src\Meridien-Noir\UE5\MeridienNoir\MeridienNoir.uproject"
```

La carte par défaut est `/Engine/Maps/Entry`. Le `MNGameMode` construit le Vieux-Port en C++ dès le lancement (quais, conteneurs, grue, entrepôt, bureau, canot, silhouette de Notre-Dame de la Garde). Aucun `.umap` du projet n'est obligatoire pour jouer.

## 3. Assets (sur ce PC, après la première compile)

Téléchargement CC0, Python 3 du système, **sans** l'éditeur :

```bat
cd /d C:\src\Meridien-Noir\UE5\MeridienNoir
py -3 Scripts\DownloadAssets.py
```

Puis import des textures, des modèles Poly Haven (FBX 1k) et duplication des mannequins. `M_Surface` est reconstruit : relancez ce script même s'il a déjà tourné. L'éditeur, Python du moteur :

```bat
"C:\Users\basti\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "C:\src\Meridien-Noir\UE5\MeridienNoir\MeridienNoir.uproject" -ExecutePythonScript="C:\src\Meridien-Noir\UE5\MeridienNoir\Scripts\SetupContent.py" -stdout -unattended -nosplash
```

Variante commandlet si la première forme est refusée par 5.8 :

```bat
"C:\Users\basti\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "C:\src\Meridien-Noir\UE5\MeridienNoir\MeridienNoir.uproject" -run=PythonScript -Script="C:\src\Meridien-Noir\UE5\MeridienNoir\Scripts\SetupContent.py" -stdout -unattended -nosplash
```

Le script cherche Manny ici, dans l'ordre :

- `C:\Users\basti\Epic Games\UE_5.8\Templates\TP_ThirdPerson\Content\Characters`
- `...\Templates\TP_ThirdPersonBP\Content\Characters`
- `...\Engine\Templates\TP_ThirdPerson\Content\Characters`

Il copie vers `Content\Characters` (chemins `/Game/Characters/Mannequins/...`). Il importe aussi les JPEG/HDR de `Content\External` et tente de créer `/Game/Materials/M_Surface` (couleur + roughness, pour le sol mouillé). Si la création de matériau échoue, le jeu reste jouable avec les formes du moteur.

Carte optionnelle :

```bat
"C:\Users\basti\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "C:\src\Meridien-Noir\UE5\MeridienNoir\MeridienNoir.uproject" -ExecutePythonScript="C:\src\Meridien-Noir\UE5\MeridienNoir\Scripts\BuildMaps.py" -stdout -unattended -nosplash
```

## 4. Jouer

Dans l'éditeur : bouton Play. Le menu français s'affiche sur le port (Nouvelle partie, Entraînement, Options, Quitter, Continuer s'il y a un point de contrôle).

Ou sans ouvrir l'UI de l'éditeur :

```bat
"C:\Users\basti\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" "C:\src\Meridien-Noir\UE5\MeridienNoir\MeridienNoir.uproject" -game -windowed -ResX=1600 -ResY=900
```

Qualité, luminosité, difficulté, inversion Y : menu Options. Défaut luminosité 1,15 (biais d'exposition), volontairement lisible. Bandes de gris = mire.

## 5. Captures

Huit PNG dans `UE5\MeridienNoir\Saved\Screenshots` :

```bat
"C:\Users\basti\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" "C:\src\Meridien-Noir\UE5\MeridienNoir\MeridienNoir.uproject" -game -windowed -ResX=1600 -ResY=900 -ExecCmds="MN.TakeShots"
```

La commande console `MN.TakeShots` attend la fin des shaders (au moins 8 s, jusqu'à environ 75 s), puis cadre huit plans sur le port et écrit les PNG dans `Saved/Screenshots`. Laissez la fenêtre ouverte jusqu'au log `Captures terminées`. Dans `Saved/Logs`, la ligne `Build Marseille : meshes N/N` doit montrer autant de meshes valides que d'acteurs, et `Personnage heros/garde/otage` doit citer un chemin `SKM_Manny` et non `ABSENT`.

## 6. Paquet Windows (RunUAT)

Après une compile éditeur réussie :

```bat
"C:\Users\basti\Epic Games\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="C:\src\Meridien-Noir\UE5\MeridienNoir\MeridienNoir.uproject" -noP4 -platform=Win64 -clientconfig=Development -cook -build -stage -pak -archive -archivedirectory="C:\src\Meridien-Noir\UE5\Packaged" -utf8output
```

Le jeu cuit `/Engine/Maps/Entry` (voir `Config/DefaultGame.ini`). Le niveau est engendré en C++ : pas de carte métier à cuire.

## Personnages Mixamo

Dossiers et noms de fichiers exacts, sous `UE5/MeridienNoir/` :

```
Content/External/Characters/Hero/Hero.fbx
Content/External/Characters/Hero/Idle.fbx
Content/External/Characters/Hero/Walk.fbx
Content/External/Characters/Hero/Run.fbx
Content/External/Characters/Hero/Crouch_Walk.fbx
Content/External/Characters/Hero/Death.fbx
```

`Guard/Guard.fbx` et `Hostage/Hostage.fbx` avec les mêmes cinq animations (`Idle`, `Walk`, `Run`, `Crouch_Walk`, `Death`). `SetupContent.py` les importe vers `/Game/Characters/Custom/<Rôle>/<Nom>`. Le C++ les préfère au mannequin Manny. Ces FBX ne sont pas soumis à la limite de 8 Mo des props.

## Personnages et MetaHumans

Sans `SetupContent.py`, le code cherche encore `/MoverTests/Characters/Mannequins` (plugin actif). Après la duplication, les chemins sont :

- mesh : `/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple` puis `SKM_Manny`, sinon les mêmes sous `/MoverTests`
- locomotion : `UMNMannequinAnimInstance` (C++), blendspace `BS_MM_WalkRun`, sinon `MM_Idle` / `MM_Walk_Fwd` / `MM_Run_Fwd`. Pas d'`ABP_Manny` (il dépend de Mover). L'accroupi sans clip dédié raccourcit le mesh.

Les teintes sont des instances dynamiques de `M_Surface` : héros sombre, gardes bleu-gris, contrôleur sombre rouge, docker orange, otage clair. Ce ne sont pas encore des MetaHumans.

Pour remplacer par un MetaHuman plus tard :

1. Créer ou importer le MetaHuman dans ce projet (compte Epic, Quixel Bridge / Fab). Ne pas committer les gros assets si la licence Fab l'interdit.
2. Créer un Blueprint enfant de `MNCharacter` (et un de `MNGuard`, un de `MNHostage`).
3. Assigner le Skeletal Mesh et l'AnimBP du MetaHuman. Les AnimBP Manny ne jouent pas sur un squelette MetaHuman sans retarget.
4. Le chargement est dans `MNMannequin::Dress`, appelé par `AMNCharacter::UpdateCostume`, `AMNGuard::ApplyLook` et `AMNHostage::TryLoadMesh`. Un Blueprint enfant qui remplace le mesh après `BeginPlay` suffit.
5. Megascans / Fab : importer dans `/Game/Megascans`. Le Python peut ensuite les assigner. Le C++ cherche d'abord `/Game/Materials/M_Surface`.

Les gardes utilisent la perception UE (`UAIPerceptionComponent`, vue et ouïe) et une machine à états C++ : calme, méfiant, enquête, alerte, fouille. Pas d'asset Behavior Tree à ouvrir : l'arbre n'est pas requis pour lancer la mission. On pourra remplacer `AMNGuardAIController::RunState` par un StateTree plus tard.

## Contrôles

ZQSD et WASD. Manette : stick gauche, regard stick droit, Rond accroupi, L3 sprint, Espace / Croix escalade, C couverture, E / Carré assommer ou interagir, F / Triangle neutraliser, X / pavé gauche maîtriser, clic droit / L2 viser, clic gauche / R2 tirer, V / R1 frapper, Alt / L1 parade, N / pavé haut vision nocturne, T / pavé bas thermique, G / R3 caillou, Échap / Options pause. Les glyphes du HUD passent en Croix, Rond, Carré, Triangle, L1, R1 dès qu'une manette bouge. Sous Windows la DualSense est souvent vue en XInput : A = Croix, B = Rond, X = Carré, Y = Triangle, LB = L1, RB = R1, LT = L2, RT = R2.

Mission : infiltrer (passer la clôture), photographier le manifeste, tracer MR-14, libérer Morel, interrogatoire du brigadier pour le code 7421, tenue du docker (le contrôleur n'est pas dupe), canot. Classement Fantôme / Panthère / Assaut. Point de contrôle dans le slot `checkpoint`.

## Risques de compilation (5.8)

Le code vise des API stables (Enhanced Input, AIModule, Slate, UHT). Causes les plus probables si ça casse au premier essai :

1. **`SetHapticsByValue`** sur `APlayerController` (`MNCharacter.cpp`, deux appels). Si 5.8 l'a retiré, commentez ces lignes : le jeu tourne sans vibration.
2. **`SetRealTimeCapture` / `RecaptureSky`** sur la sky light (`MNLevelDirector.cpp`). Si le nom a changé, mettez seulement `SetIntensity`.
3. **`SetFogInscatteringColor` / `SetVolumetricFog`**. Si l'un manque, assignez `FogDensity` directement.
4. **`NavAgentProps.bCanCrouch`**. S'il est protégé, retirez la ligne : l'accroupi manquera jusqu'à un setter.
5. **Carte `/Engine/Maps/Entry` absente** dans cette install. Changez `GameDefaultMap` dans `Config/DefaultEngine.ini` pour une carte du template, ou lancez `BuildMaps.py` et pointez `GameDefaultMap=/Game/Maps/L_Marseille`.
6. **Plugin Python**. Le commandlet s'appelle `PythonScript` et le paramètre `-Script=`. `-ExecutePythonScript=` est la forme la plus courante. Les deux sont dans la section 3.
7. **Accents**. UBT passe `/utf-8`. Si des chaînes françaises sont corrompues, les fichiers `.cpp` sont en UTF-8.
8. **Cook IoStore**. `DefaultGame.ini` a `bUseIoStore=True`. Si RunUAT échoue dessus, passez-le à False et relancez la même commande.
9. **Manny introuvable** après Setup : le template 5.8 a peut-être renommé `SKM_Manny_Simple`. Regardez `Content/Characters` et ajustez les trois `LoadObject` / `LoadClass` (character, guard, hostage). Ce n'est pas une erreur de compile, c'est un mesh vide au runtime.
10. **Premier shader Lumen** : le premier Play compile les shaders plusieurs minutes. Normal.

Ne lancez pas le packaging tant que `Build.bat MeridienNoirEditor Win64 Development` n'est pas sorti sans erreur.
