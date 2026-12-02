# Chronicles 2DHD — RPG Fantasy Médiévale en HD-2D (Unreal Engine 5.4 / 5.5)

**Chronicles 2DHD** est un jeu de rôle HD-2D complet développé en **C++ (Paper2D + Slate + Enhanced Input)** pour **Unreal Engine 5.4 / 5.5**, inspiré d'Octopath Traveler. Il combine des **sprites pixel-art 2D ombrés dynamiquement** dans un **diorama 3D éclairé par Lumen**, une **caméra Tilt-Shift (Depth of Field)**, des **torches vacillantes**, des **dialogues de village**, des **coffres**, et un **système de combat au tour par tour Break & Boost**.

---

## Fonctionnalités incluses

### Rendu & Direction Artistique HD-2D
- **Sprites Paper2D éclairés & ombrés (`UHD2DSpriteBillboardComponent`)** : ombres dynamiques double-face (`bCastShadowAsTwoSided`), inclinaison diorama, effet *hit-flash* et rebond d'animation.
- **Caméra Tilt-Shift HD-2D (`UHD2DCameraRigComponent`)** : focale téléobjectif (42°), profondeur de champ faible (DoF verrouillé sur le joueur), bloom doré, vignettage subtil, transition fluide entre Exploration, Dialogue et Combat.
- **Éclairage dynamique Lumen + Torches (`AHD2DTorchActor`)** : torches médiévales vacillantes multi-harmoniques avec ombres dynamiques et soleil doré volumétrique.
- **29 assets pixel-art prêts à importer (`Content/Art/`)** :
  - Spritesheets animés 4 directions pour **Aelric** (Chevalier), compagnons (**Lyra**, **Kael**), PNJ (**Ancien Aldric**, **Forgeron Garrick**, **Sœur Élara**), ennemis (**Slime d'Émeraude**, **Gobelin Sylvestre**, **Chevalier Squelette**, **Golem Solaire Antique**), flammes de torches, coffres, arbres, piliers runiques.
  - Textures PBR 3D pixel-art avec **Normal Maps générées** (Herbe, Pavés médiévaux, Pierres des Ruines, Colombages, Ardoises de toit).

### Gameplay RPG & Combat Tour par Tour (Break & Boost)
- **Exploration 3D** dans 3 zones connectées : *Village de Valdor* (zone sûre), *Forêt d'Émeraude* (rencontres aléatoires), *Ruines Solaires* (donjon + Boss *Golem Solaire Antique*).
- **Système de Faiblesses & Boucliers (`BREAK`)** : toucher une faiblesse d'arme (`Épée`, `Lance`, `Arc`, `Bâton`, `Dague`) ou d'élément (`Feu`, `Glace`, `Lumière`) révèle la faiblesse et réduit le bouclier ennemi. À 0, l'ennemi est **BRISÉ** (étourdi pour le tour + dégâts x2).
- **Système de Boost Points (`BP`)** : +1 BP par tour (jusqu'à 5 BP). Dépensez jusqu'à **3 BP** pour multiplier le nombre de coups d'une attaque de base (jusqu'à x4 pour briser les boucliers rapidement) ou surcharger la puissance des compétences et soins.
- **Interface HUD & Combat 100% C++ Slate (`SHD2DOverlayWidget`)** : fonctionne immédiatement dès le lancement sans configuration Blueprint manuelle.

---

## Démarrage rapide dans Unreal Engine 5.4 / 5.5

### 1. Prérequis
- **Unreal Engine 5.4** ou **5.5**
- Visual Studio 2022 (Windows, avec *Développement de jeux en C++*) ou Rider / Xcode

### 2. Ouvrir et compiler le projet
1. Clonez ce dépôt :
   ```bash
   git clone https://github.com/CorentinFriedmann/2DHD.git
   ```
2. Faites un clic droit sur `Chronicles2DHD.uproject` → **Generate Visual Studio project files** (ou double-cliquez directement sur `Chronicles2DHD.uproject` et acceptez de compiler le module `Chronicles2DHD`).
3. Si vous utilisez **Unreal Engine 5.5**, clic droit sur `Chronicles2DHD.uproject` → **Switch Unreal Engine version → 5.5**.

### 3. Générer automatiquement le niveau, les matériaux HD-2D et les Flipbooks
Une fois le projet ouvert dans l'Éditeur Unreal :
1. Ouvrez le menu **Tools → Execute Python Script...**
2. Sélectionnez `Scripts/SetupHD2DProject.py`.
3. Le script importe automatiquement tous les sprites pixel-art (`TF_NEAREST`, sans mipmaps), crée les matériaux `M_HD2D_SpriteLit` et `M_HD2D_WorldTile`, découpe les Flipbooks Paper2D, configure `BP_HD2DPlayerCharacter` / `BP_HD2DGameMode`, et assemble la carte jouable `/Game/Maps/L_ValdorVillage` !
4. Appuyez sur **Play (`Alt + P`)** pour jouer !

---

## Commandes

| Touche | Action |
| :--- | :--- |
| **Z Q S D** / **W A S D** / **Flèches** | Déplacer Aelric dans le diorama 3D |
| **Shift gauche** | Courir |
| **E** / **Entrée** / **Espace** | Interagir (PNJ, Coffre, Sanctuaire, Boss) / Avancer le dialogue |
| **B** | Lancer un combat de démonstration instantané |
| **R** / **F** (en combat) | Augmenter / diminuer le niveau de **BOOST (+1 à +3 BP)** |
| **Clic souris** (en combat) | Sélectionner la cible ennemie et choisir Attaquer / Compétences / Objets / Défendre / Fuir |

---

## Architecture du code (`Source/Chronicles2DHD/`)

```text
Source/Chronicles2DHD/
├── Core/
│   ├── HD2DTypes.h                 # Enums & structs RPG (armes, éléments, stats, compétences, dialogues)
│   ├── HD2DGameInstance.h/.cpp     # Équipe (Aelric, Lyra, Kael), inventaire, or, templates ennemis
│   ├── HD2DGameMode.h/.cpp         # Transitions Exploration <-> Dialogue <-> Combat
│   └── HD2DPlayerController.h/.cpp # Enhanced Input + fallback clavier AZERTY/QWERTY
├── Camera/
│   └── HD2DCameraRig.h/.cpp        # Caméra Tilt-Shift DoF, bloom doré et zoom dynamique par mode
├── Character/
│   └── HD2DPlayerCharacter.h/.cpp  # Héros Paper2D 4 directions, lanterne, détection d'interactions & rencontres
├── Combat/
│   └── HD2DBattleManager.h/.cpp    # Moteur de combat tour par tour Break & Boost + IA ennemie
├── Visuals/
│   ├── HD2DSpriteBillboardComponent.h/.cpp  # Flipbook 2D ombré, hit-flash et rebond
│   └── HD2DTorchActor.h/.cpp                # Torche médiévale vacillante avec lumière dynamique
├── World/
│   ├── HD2DInteractableInterface.h # Interface d'interaction universelle
│   ├── HD2DNPCActor.h/.cpp         # PNJ dialoguants, soigneurs et déclencheurs de Boss
│   ├── HD2DChestActor.h/.cpp       # Coffres au trésor persistants
│   └── HD2DEncounterZone.h/.cpp    # Zones nommées et tables de rencontres aléatoires
└── UI/
    ├── HD2DHUD.h/.cpp              # Gestion du HUD Slate
    └── SHD2DOverlayWidget.h/.cpp   # Interface complète Exploration, Dialogues & Combat Break/Boost
```

### Régénérer ou personnaliser les sprites pixel-art
Vous pouvez modifier les palettes ou ajouter de nouveaux sprites dans `Tools/generate_pixel_assets.py`, puis exécuter :
```bash
python3 Tools/generate_pixel_assets.py
```
et relancer `Scripts/SetupHD2DProject.py` dans Unreal Editor.
