# Chronicles 2DHD — RPG Fantasy Médiévale en HD-2D (Unreal Engine 5.4 / 5.5)

**Chronicles 2DHD** s'ouvre désormais **en un double-clic dans Unreal Engine 5.4 ou 5.5 — sans Visual Studio et sans compilation C++** !

> La version C++ complète (avec le moteur de combat Break & Boost et l'UI Slate) reste disponible à tout moment sur la branche [`cpp-version`](https://github.com/CorentinFriedmann/2DHD/tree/cpp-version).

---

## Démarrage ultra-rapide (1 clic, sans Visual Studio)

1. Récupérez la dernière version :
   ```bash
   git pull
   ```
   *(ou téléchargez le ZIP depuis GitHub : **Code → Download ZIP**).*
2. Double-cliquez directement sur **`Chronicles2DHD.uproject`** *(si vous utilisez UE 5.5, acceptez simplement la conversion / ouverture)*.
3. **Patientez quelques secondes au premier lancement** : `Content/Python/init_unreal.py` exécute automatiquement `Scripts/SetupHD2DProject.py`, qui :
   - importe les **29 sprites pixel-art et Normal Maps PBR** (`TF_NEAREST`, sans mipmaps),
   - crée le shader HD-2D **`M_HD2D_SpriteLit`** (sprites 2D éclairés par Lumen et projetant des ombres),
   - crée les matériaux 3D **`M_HD2D_WorldTile`** (Herbe, Pavés, Ruines, Colombages, Ardoises),
   - génère tous les **Paper2D Flipbooks**, **`BP_HD2DHero`** et **`BP_HD2DGameMode`**,
   - assemble et ouvre automatiquement la carte **`/Game/Maps/L_ValdorVillage`** (*Village de Valdor* → *Forêt d'Émeraude* → *Ruines Solaires* + Boss *Golem Solaire*).
4. Si jamais le script ne s'est pas lancé automatiquement, allez dans **Tools → Execute Python Script...** et sélectionnez **`Scripts/SetupHD2DProject.py`**.
5. Appuyez sur **Play (`Alt + P`)** !

---

## Contenu du projet

- `Chronicles2DHD.uproject` — Projet Unreal Engine 5.4/5.5 pur Blueprint + Paper2D + Python (aucun compilateur requis).
- `Content/Art/` — 29 assets pixel-art (Aelric 4 directions, Lyra, Kael, PNJ, Slimes, Gobelins, Squelettes, Golem Solaire, torches, coffres, arbres, piliers, et 5 textures 3D avec Normal Maps).
- `Content/Python/init_unreal.py` — Lancement automatique de l'assemblage au premier démarrage.
- `Scripts/SetupHD2DProject.py` — Générateur complet de la scène HD-2D, matériaux, Flipbooks et Blueprints.
- `Tools/generate_pixel_assets.py` — Générateur Python des sprites et Normal Maps.
