# Méridien Noir

Infiltration en vue troisième personne. Mathis Varenne, ancien officier de renseignement, opère pour la Cellule Argus. Cette première tranche jouable se passe de nuit sur le Vieux-Port de Marseille : pluie, projecteurs au sodium, et la silhouette de Notre-Dame de la Garde sur la colline.

Une production **Éditions Bastien**. Moteur Godot 4.7, rendu Forward+.

## Télécharger et jouer (Windows)

1. Téléchargez la dernière archive :  
   [Meridien-Noir-Windows.zip](https://github.com/bastien1051/Meridien-Noir/releases/latest/download/Meridien-Noir-Windows.zip)
2. Décompressez le zip dans un dossier (clic droit, Extraire tout).
3. Lancez `Meridien-Noir.exe`.

L'exécutable embarque les données du jeu : pas d'installation. La première scène compile les shaders, laissez-lui quelques secondes.

Au menu : **Nouvelle partie** (chapitre 1), **Entraînement** (carrière de Saint-Maximin), **Options**, **Crédits**, **Quitter**. S'il existe une sauvegarde, **Continuer** reprend le dernier point de contrôle.

## Configuration minimale

- Windows 10 ou 11, 64 bits
- Processeur 4 cœurs
- 8 Go de mémoire
- Carte graphique compatible Vulkan (GeForce GTX 1050, Radeon RX 560, ou équivalent récent)
- 1 Go d'espace disque
- Clavier et souris. Manette DualSense en option

Dans les options, la qualité **Basse** désactive le brouillard volumétrique et les ombres. **Élevée** est le réglage prévu. **Ultra** ajoute le SDFGI.

## Manette

Les glyphes passent en noms PlayStation dès qu'une manette est utilisée : Croix, Rond, Carré, Triangle, L1, R1, L2, R2, L3, R3. La vibration accompagne les tirs, les contacts et les neutralisations.

Branchez la DualSense avant de lancer le jeu. Sous Windows, si le pilote l'expose comme une manette Xbox, la correspondance physique reste : A = Croix, B = Rond, X = Carré, Y = Triangle, LB = L1, RB = R1, LT = L2, RT = R2. Désactivez Steam Input si les glyphes ne correspondent pas aux boutons.

## Commandes

Le jeu lit les touches physiques : sur un clavier AZERTY, avancer est Z. Les libellés du jeu affichent la touche réellement produite.

| Action | Clavier et souris | Manette |
| --- | --- | --- |
| Se déplacer | Z Q S D (ou W A S D) | Stick gauche |
| Regarder | Souris | Stick droit |
| S'accroupir | Ctrl | Rond |
| Sprinter | Maj (maintenu) | L3 (bascule) |
| Couverture | C | Tape brève sur L1 |
| Parade | Alt (maintenu) | L1 maintenu |
| Escalader | Espace | Croix |
| Interagir / assommer | E | Carré |
| Neutraliser | F | Triangle |
| Maîtriser / tenue | X | Pavé gauche |
| Viser | Clic droit | L2 |
| Tirer | Clic gauche | R2 |
| Recharger | R | Create |
| Frapper | V | R1 |
| Vision nocturne | N | Pavé haut |
| Vision thermique | T | Pavé bas |
| Distraire (caillou) | G | R3 |
| Pause | Échap | Options |
| Plein écran | F11 | — |

Derrière une sentinelle : assommer, neutraliser, ou maîtriser puis interroger. Un corps se porte et se cache dans une benne, un conteneur ouvert, ou une zone d'ombre. Le docker près des caisses a une tenue : elle trompe les rondiers, pas le contrôleur du portail. Courir, viser ou s'accroupir avec la tenue fait monter le soupçon.

## Chapitre 1 — Marseille, Vieux-Port

Ordre libre, sauf l'exfiltration qui ferme la mission :

1. Infiltrer les quais.
2. Photographier le manifeste du Groupe Méridien.
3. Poser un traceur sur le conteneur MR-14.
4. Libérer l'inspecteur Morel (code 7421 après interrogatoire, ou le vantail ouvert côté cour).
5. Rejoindre le canot avec l'inspecteur.

Trois issues : **Fantôme** (aucune détection, aucune neutralisation létale, aucun corps découvert), **Panthère** (non létal, au plus deux détections), **Assaut**.

Difficultés : Recrue, Agent, Vétéran, Fantôme. La recrue voit un indice discret. Les points de contrôle sont automatiques ; la pause permet aussi de sauvegarder et de charger.

## Compiler

Godot 4.7.2, modèles d'export officiels. Le dépôt exporte Windows via GitHub Actions à chaque poussée sur `main`.

```bash
godot --headless --path . --export-release "Windows Desktop" build/Meridien-Noir.exe
```

Les licences des ressources tierces sont dans [CREDITS.md](CREDITS.md).

## Personnages habillés (Unreal, Mixamo)

Le projet Unreal charge ces FBX s'ils sont présents, sinon il garde le mannequin Manny. Déposez-les **avant** `SetupContent.py`. Les noms de fichiers sont exacts :

```
UE5/MeridienNoir/Content/External/Characters/Hero/Hero.fbx
UE5/MeridienNoir/Content/External/Characters/Hero/Idle.fbx
UE5/MeridienNoir/Content/External/Characters/Hero/Walk.fbx
UE5/MeridienNoir/Content/External/Characters/Hero/Run.fbx
UE5/MeridienNoir/Content/External/Characters/Hero/Crouch_Walk.fbx
UE5/MeridienNoir/Content/External/Characters/Hero/Death.fbx
```

Même liste pour `Guard/` (`Guard.fbx`, `Idle.fbx`, `Walk.fbx`, `Run.fbx`, `Crouch_Walk.fbx`, `Death.fbx`) et pour `Hostage/` (`Hostage.fbx` et les cinq animations). Chaque FBX d'animation doit contenir le skin, pour que le squelette corresponde au mesh du même dossier. L'import écrit `/Game/Characters/Custom/Hero/Hero`, `.../Idle`, `.../Walk`, `.../Run`, `.../Crouch_Walk`, `.../Death` (et l'équivalent Guard / Hostage). `MNMannequin::Dress` prend ce mesh ; `UMNMannequinAnimInstance` prend ces clips. Sans fichier, Manny reste en place.
