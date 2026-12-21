🌐 **Language / Langue / Idioma:**
[English](README.md) | [Portugues (BR)](README_PTBR.md) | [Italiano](README_IT.md) | [Espanol](README_ES.md) | [Russkiy](README_RU.md) | [Indonesia](README_ID.md) | [Francais](README_FR.md)

# Last Day on Earth - Mod Menu (ZukeBR / DMZCore)

Menu mod Android pour **Last Day on Earth: Survival** construit avec [ImGui](https://github.com/ocornut/imgui). Propose un overlay complet en jeu avec des cheats, des editeurs et des outils.

## Fonctionnalites

- Overlay base sur ImGui (OpenGL ES 3.0)
- Double librairie native : `libZukeBr.so` (menu + hooks) et `libDMZCore.so` (moteur principal)
- Hooking Il2Cpp avec mise a jour automatique
- Patching Dobby + Substrate + KittyMemory
- Chiffrement des chaines via Oxorany
- Icones d'animaux, icones d'objets et ressources embarquees
- Diagnostic de sauvegarde, tracage de chargement et outils de backup

### Liste des fonctionnalites de triche

**Joueur**
| Fonctionnalite | Variable | File |
|----------------|----------|------|
| Mode Dieu (Immortel) | `var.GodMode` | `Variable.h:78` |
| Tuer en un coup | `var.OneHit` | `Variable.h:64` |
| Durabilite illimitee | `var.DurabilityMax` | `Variable.h:67` |
| Detecter les ennemis au loin | `var.DetectEnemy` | `Variable.h:66` |
| Utilisation infinie d'objets | `var.FoodDontLose` | `Variable.h:55` |
| Recolte rapide | `var.FastGather` | `Variable.h:90` |
| Course rapide sur la carte | `var.FastRunMap` | `Variable.h:68` |
| Ouverture instantanee des coffres | `var.FastLoot` | `Variable.h:65` |
| Vitesse du joueur (curseur) | `var.Speed` | `Variable.h:109` |

**Jeu**
| Fonctionnalite | Variable | File |
|----------------|----------|------|
| Debloquer les skins joueur | `var.UnlockSkins` | `Variable.h:48` |
| Debloquer les skins moto | `var.UnlockBikeSkins` | `Variable.h:49` |
| Debloquer les skins ATV | `var.UnlockAtvSkins` | `Variable.h:50` |
| Debloquer le Survivor Pass | `var.ThereIsAnyPremium` | `Variable.h:53` |
| Debloquer le Battlepass | `var.UnlockPremium` | `Variable.h:51` |
| Niveau max Battlepass | `var.IsPremiumLvl` | `Variable.h:52` |
| Pas de code bunker | `var.NoBunkerCode` | `Variable.h:88` |

**Construction et artisanat**
| Fonctionnalite | Variable | File |
|----------------|----------|------|
| Artisanat gratuit | `var.NoRequerLVL` | `Variable.h:59` |
| Construction gratuite | `var.FreeBuild` | `Variable.h:97` |
| Finaliser les batiments | `var.FinalizeBuild` | `Variable.h:70` |
| Construction sans limite | `var.NoLimitBuild` | `Variable.h:82` |
| Construire partout | `var.BuildEverywhere` | `Variable.h:85` |
| Etabli rapide | `var.FastWorkBench2` | `Variable.h:57` |
| Supprimer une construction | `var.RemoveBuild` | `Variable.h:83` |
| Debloquer les plans | `var.UnlockBlueprint` | `Variable.h:84` |

**Game Manager** (sous-pages)
- Controleur de taches (completer/reinitialiser les quetes)
- Editeur de boite de reception (ajouter/supprimer/modifier des objets, mode x999)
- Gestionnaire de sac a dos (edition de l'inventaire)
- Editeur d'animaux (competences de chien, chenil, croissance)
- Editeur de mercenaires
- Editeur de points d'evenement
- Diagnostic de sauvegarde

## Langues supportees

Le menu supporte **7 langues**, selectionnables en jeu :

| # | Langue | Code |
|---|--------|------|
| 0 | Portugues (BR) | `LANG_PTBR` |
| 1 | English | `LANG_EN` |
| 2 | Italiano | `LANG_IT` |
| 3 | Espanol | `LANG_ES` |
| 4 | Russkiy | `LANG_RU` |
| 5 | Indonesia | `LANG_ID` |
| 6 | Francais | `LANG_FR` |

---

## Captures d'ecran

| Accueil et langue | Parametres |
|:--:|:--:|
| ![Accueil](screenshots/welcome_language.jpg) | ![Parametres](screenshots/settings.jpg) |

| Joueur | Camera |
|:--:|:--:|
| ![Joueur](screenshots/player.jpg) | ![Camera](screenshots/camera.jpg) |

| S+ Features (Jeu et construction) | Game Manager — Taches |
|:--:|:--:|
| ![Features](screenshots/features.jpg) | ![Taches](screenshots/game_manager_tasks.jpg) |

| Game Manager — Animaux | Credits |
|:--:|:--:|
| ![Animaux](screenshots/game_manager_pets.jpg) | ![Credits](screenshots/credits.jpg) |

---

## Prerequis

Tout se fait sur Android, pas besoin de PC.

- **AIDE Pro 2.8.7** — IDE Android pour compiler le projet → inclus : [`tools/AIDE_Pro_2.8.7.apk`](tools/AIDE_Pro_2.8.7.apk)
- **NDK arm64 pour AIDE** — Necessaire pour compiler le code natif C++ (64-bit) → Lien de telechargement bientot disponible (386 Mo, trop lourd pour GitHub)
- [MT Manager](https://mt2.cn/) — Gestionnaire de fichiers et editeur d'APK. Utilise pour editer `classes.dex` (injection smali), gerer et ajouter les fichiers sources, copier les librairies `.so` dans l'APK, et signer l'APK final
- [APKTool M](https://maximoff.su/apktool) — Pour decompiler, antisplit et recompiler l'APK du jeu
- [Il2CppDumper](https://il2cppdumper.com/) par Perfare — Pour dumper les metadonnees Il2Cpp du jeu (`dump.cs`). Fournit les noms de classes, les offsets de methodes et la disposition des champs necessaires pour ecrire les hooks

> **Note :** Votre appareil doit supporter ARM64 (64-bit). Le projet compile uniquement en `arm64-v8a`.
> Il existe de nombreux tutoriels de configuration AIDE sur YouTube. En voici un : [Tutoriel AIDE CMods](https://youtu.be/VYvKEFHSgkg)

---

## Structure du projet

```
app/
  src/main/
    java/Dzz/zukebr/cheat/     Couche Java (MainActivity, GLSurfaceView)
    jni/                        Sources C++ natives
      main.cpp                  Point d'entree principal + tous les hooks
      Android.mk                Script de compilation NDK
      Application.mk            Configuration ABI et plateforme (arm64-v8a uniquement)
      Variable.h                Toutes les variables de fonctionnalites
      Hooks.h                   Hooks des fonctions du jeu
      DMZCore.cpp               Librairie du moteur principal
      ImGui/                    Librairie ImGui + backends Android/OpenGL
      Brand/                    Branding ZukeBR (logos, style, menu, ressources)
        ZukeBRStyle.h           Palette de couleurs + habillage des widgets
        ZukeBRMenu.h            Disposition du menu, onglets, toggles de fonctionnalites
        ZukeBRTextures.h        Chargement des textures logo/fond
        ZukeBRCredits.h         Page de credits (liens, YouTube, reseaux sociaux)
        ZukeBRItems.h           Pages d'edition d'objets (Boite de reception, Sac a dos)
        ZukeBRCamera.h          Page de controles de la camera
        ZukeBRKeyboard.h        Clavier en jeu
        ZukeBRAssets.S           Ressources PNG embarquees (assembleur .incbin)
        zuke_br_logo.png        Image du logo du menu
        zuke_br_menu_bg.png     Image de fond du menu
        dmz_core_logo.png       Logo de credits DMZCore
      Languages.h               Chaines de traduction multilingue
      Themes/Theme.h            Theme de couleurs ImGui (rouge sombre)
      Draw/                     ESP et recherche de joueurs
      KittyMemory/              Patching memoire
      Substrate/                Moteur de hooking Substrate
      And64InlineHook/          Hooking inline ARM64
      AutoUpdate/               Systeme de mise a jour automatique Il2Cpp
      dobby/                    Hooking Dobby (librairies statiques preconstruites)
      oxorany/                  Chiffrement de chaines
      Font/                     Polices embarquees (GoogleSans, Roboto, FontAwesome)
    jniLibs/arm64-v8a/          Librairies .so preconstruites (pretes a l'emploi)
    res/                        Ressources Android (icones, layouts, styles)
    AndroidManifest.xml         Package : Dzz.zukebr.cheat
  build.gradle                  Configuration Gradle de l'application
build.gradle                    Configuration Gradle racine
settings.gradle                 Parametres Gradle
```

---

## Comment compiler avec AIDE

### Etape 1 : Installer AIDE + NDK

1. Installez **AIDE Pro** depuis l'APK inclus : `tools/AIDE_Pro_2.8.7.apk`.
2. Telechargez le **NDK arm64 tar.gz** (lien dans les Prerequis ci-dessus) et importez-le dans AIDE (Parametres > Build & Run > Chemin NDK).
3. Clonez ou telechargez ce depot sur le stockage de votre appareil.

### Etape 2 : Ouvrir et compiler

1. Ouvrez AIDE et naviguez vers le dossier du projet.
2. Ouvrez `build.gradle` pour charger le projet.
3. Appuyez sur **Run** (bouton play) pour compiler.

AIDE compilera le code natif via `ndk-build` en utilisant `app/src/main/jni/Android.mk`.

> **Optimisations de compilation pour AIDE :**
> - `OXORANY_DISABLE_OBFUSCATION` — Supprime les branchements lourds d'anti-decompilation (les chaines restent chiffrees, la compilation est bien plus rapide)
> - `OXORANY_ROUNDS=8` — Reduit les instanciations de templates (~150 000 de moins)
> - Optimisation `-O1` — Empeche les kills OOM sur les appareils avec peu de RAM
> - Les donnees embarquees (polices, icones) sont compilees separement dans `EmbeddedData.cpp`
> - Les ressources de la marque sont embarquees via `.incbin` (assembleur) au lieu de tableaux C++ pour eviter les OOM

### Etape 3 : Recuperer les librairies compilees

Apres une compilation reussie, les fichiers `.so` se trouvent dans :
```
app/src/main/jniLibs/arm64-v8a/libZukeBr.so
app/src/main/jniLibs/arm64-v8a/libDMZCore.so
```

### Utiliser les librairies preconstruites

Si vous ne souhaitez pas compiler, les fichiers `.so` preconstruits sont deja inclus dans :
```
app/src/main/jniLibs/arm64-v8a/libZukeBr.so
app/src/main/jniLibs/arm64-v8a/libDMZCore.so
```
Vous pouvez les utiliser directement pour l'injection.

---

## Comment obtenir le dump Il2Cpp

Le mod menu hook les fonctions du jeu via leurs offsets memoire. Pour trouver ces offsets lorsque le jeu se met a jour, vous devez dumper les metadonnees Il2Cpp.

1. Allez sur [il2cppdumper.com](https://il2cppdumper.com/) (par Perfare).
2. Uploadez le `libil2cpp.so` du jeu (depuis `lib/arm64-v8a/`) et `global-metadata.dat` (depuis `assets/bin/Data/Managed/`).
3. Telechargez le `dump.cs` genere.
4. Cherchez dans `dump.cs` les noms de classes et methodes dont vous avez besoin (ex : `PlayerStats`, `TakeDamage`, `get_IsAlive`).
5. Utilisez les offsets du dump pour mettre a jour les hooks dans `Hooks.h`.

> Le projet inclut un **systeme de mise a jour automatique** (`AutoUpdate/`) qui peut resoudre certains offsets a l'execution, mais les nouvelles versions du jeu peuvent necessiter un nouveau dump pour trouver les offsets modifies.

---

## Comment injecter dans le jeu

Toute l'injection se fait sur Android en utilisant **MT Manager** pour editer l'APK du jeu, gerer les fichiers et editer `classes.dex` directement.

### Etape 1 : Preparer l'APK du jeu

1. Recuperez l'APK de **Last Day on Earth** depuis votre appareil.
2. S'il s'agit d'un APK splitte (plusieurs fichiers `.apk`), utilisez **APKTool M** pour l'**antisplit** en un seul APK.
3. Ouvrez l'APK du jeu dans **MT Manager**.

### Etape 2 : Ajouter les librairies

Avec MT Manager, ajoutez les deux fichiers `.so` dans l'APK :

```
lib/arm64-v8a/libZukeBr.so
lib/arm64-v8a/libDMZCore.so
```

> **Important :** Utilisez uniquement `arm64-v8a`. Placer une librairie 64-bit dans un dossier `armeabi-v7a` fera planter le jeu.

### Etape 3 : Ajouter le smali du mod menu

Avec MT Manager, ajoutez l'integralite du dossier `smali/Dzz/` depuis la source du mod menu dans le `classes.dex` du jeu. Cela ajoute le package `Dzz.zukebr.cheat` (MainActivity, FloatingView, etc.) au jeu.

### Etape 4 : Injecter l'appel de demarrage dans UnityPlayerActivity

C'est l'etape cle. Le jeu utilise Unity, vous devez donc hooker le demarrage du player Unity.

1. Dans **MT Manager**, ouvrez le `classes.dex` du jeu avec l'**editeur Dex**.
2. Naviguez vers : `com/unity3d/player` → trouvez **`UnityPlayerActivity`**
3. Ouvrez `UnityPlayerActivity` et trouvez la methode **`onCreate`**.
4. **Ajoutez cette ligne juste apres `.registers`** (tout au debut de `onCreate`) :
   ```smali
   invoke-static {p0}, LDzz/zukebr/cheat/MainActivity;->Start(Landroid/content/Context;)V
   ```

   `p0` est l'instance de l'Activity (Context). Cela appelle la methode `Start()` du mod menu qui charge les librairies natives et lance l'overlay.

**Exemple** — votre `onCreate` devrait ressembler a ceci apres injection :
```smali
.method public onCreate(Landroid/os/Bundle;)V
    .registers 4

    invoke-static {p0}, LDzz/zukebr/cheat/MainActivity;->Start(Landroid/content/Context;)V

    # ... reste du code onCreate original ...
```

| Trouver UnityPlayerActivity | Ajouter invoke-static dans onCreate |
|:--:|:--:|
| ![Editeur Dex](screenshots/dex_editor_classes.jpg) | ![Injection Smali](screenshots/smali_injection.jpg) |

### Etape 5 : Recompiler et installer

1. Dans MT Manager, **sauvegardez** l'APK modifie.
2. MT Manager **signera** l'APK automatiquement.
3. **Installez** sur votre appareil. Desinstallez le jeu original d'abord si les signatures ne correspondent pas.
4. Lancez le jeu. L'overlay du mod menu apparaitra.

---

## Guide de personnalisation

### Changer le logo et les images de fond

Le menu utilise 3 images PNG embarquees dans le `.so` via l'assembleur (`.incbin`) :

| Image | File | Utilisation |
|-------|------|-------------|
| Logo du menu | `app/src/main/jni/Brand/zuke_br_logo.png` | Logo affiche dans la barre laterale |
| Fond du menu | `app/src/main/jni/Brand/zuke_br_menu_bg.png` | Arriere-plan derriere le menu |
| Logo credits DMZ | `app/src/main/jni/Brand/dmz_core_logo.png` | Banniere sur la page Credits |

**Pour les remplacer :** Remplacez simplement les fichiers PNG par vos propres images (gardez les memes noms de fichiers). Les images sont embarquees a la compilation par `Brand/ZukeBRAssets.S` via `.incbin`, vous n'avez donc qu'a recompiler apres le remplacement.

Les chemins sont definis dans `Android.mk` :
```makefile
LOCAL_CFLAGS += -DZUKE_LOGO_PNG_PATH=\"$(LOCAL_PATH)/Brand/zuke_br_logo.png\"
LOCAL_CFLAGS += -DZUKE_BG_PNG_PATH=\"$(LOCAL_PATH)/Brand/zuke_br_menu_bg.png\"
```

### Changer le nom de la marque et le texte

Le nom de marque "ZUKE BR" et le texte associe apparaissent dans plusieurs fichiers :

| Quoi | Ou |
|------|----|
| Filigrane de marque | `Brand/ZukeBRMenu.h` — cherchez `"ZUKE BR  /  RED EDITION"` |
| Auteur des credits | `Brand/ZukeBRCredits.h` — `kCreditsAuthor = "DZZHACKS"` |
| Version des credits | `Brand/ZukeBRCredits.h` — `kCreditsVersion = "1.0.0"` |
| Liens sociaux (YouTube, Discord, Telegram, Modsfire) | `Brand/ZukeBRCredits.h` — `kCreditsChannel`, `kCreditsDiscord`, etc. |
| Lien de support | `Brand/ZukeBRCredits.h` — `kZukeBRSupport`, `kZukeBRKoFi` |
| Tag de marque .rodata (visible dans les editeurs hexa) | `main.cpp` — tableau `dmz_brand[]` |
| Nom de la librairie | `Android.mk` — `LOCAL_MODULE := ZukeBr` |
| Java loadLibrary | `MainActivity.java` — `System.loadLibrary("ZukeBr")` |

> **Si vous renommez la librairie** (ex : `ZukeBr` -> `MonMenu`), mettez a jour `LOCAL_MODULE` dans `Android.mk`, l'appel `System.loadLibrary()` dans `MainActivity.java`, **et** la ligne d'injection smali.

### Changer la palette de couleurs

L'ensemble du menu utilise un schema de couleurs **rouge/noir** defini dans `Brand/ZukeBRStyle.h` :

```cpp
// Couleurs principales de la palette (haut de ZukeBRStyle.h)
static constexpr ImU32 kRed       = IM_COL32(244,  34,  43, 255);  // Rouge principal
static constexpr ImU32 kRedLight  = IM_COL32(255,  77,  80, 255);  // Rouge de survol/accent
static constexpr ImU32 kText      = IM_COL32(241, 235, 237, 255);  // Couleur du texte principal
static constexpr ImU32 kMuted     = IM_COL32(155, 145, 150, 255);  // Texte secondaire
static constexpr ImU32 kBorder    = IM_COL32(112,  15,  19, 175);  // Couleur de bordure
static constexpr ImU32 kLineSoft  = IM_COL32(112,  15,  19,  88);  // Lignes de separation
static constexpr ImU32 kTrackOff  = IM_COL32( 45,  35,  39, 245);  // Piste du toggle (desactive)
static constexpr ImU32 kTrack     = IM_COL32( 47,  30,  34, 255);  // Piste du curseur
```

**Exemple — changer en theme bleu :**
```cpp
static constexpr ImU32 kRed       = IM_COL32( 34, 120, 244, 255);  // Bleu principal
static constexpr ImU32 kRedLight  = IM_COL32( 77, 150, 255, 255);  // Bleu de survol/accent
static constexpr ImU32 kBorder    = IM_COL32( 15,  50, 112, 175);  // Bordure
static constexpr ImU32 kLineSoft  = IM_COL32( 15,  50, 112,  88);  // Separateurs
```

**Fonctions de couleur du texte** (egalement dans `ZukeBRStyle.h`) :
```cpp
inline ImVec4 ColTitle() { return ImVec4(1.00f, 0.30f, 0.31f, 1.0f); }  // Titres de section
inline ImVec4 ColText()  { return ImVec4(0.945f, 0.92f, 0.93f, 1.0f); } // Texte principal
inline ImVec4 ColMuted() { return ImVec4(0.61f, 0.57f, 0.59f, 1.0f); }  // Texte attenue
inline ImVec4 ColGood()  { return ImVec4(0.45f, 0.92f, 0.55f, 1.0f); }  // Succes (vert)
inline ImVec4 ColWarn()  { return ImVec4(1.00f, 0.72f, 0.30f, 1.0f); }  // Avertissement (orange)
inline ImVec4 ColBad()   { return ImVec4(1.00f, 0.36f, 0.33f, 1.0f); }  // Erreur (rouge)
```

Le **theme de base ImGui** (fonds de fenetre, popups) se trouve dans `Themes/Theme.h` — `SetDarkRedTheme()`.

Les **couleurs au niveau des widgets** (boutons, toggles, curseurs, cartes) se trouvent dans `PushPageStyle()` dans `ZukeBRStyle.h` (27 couleurs ImGui + 12 variables de style).

### Comment ajouter une nouvelle fonctionnalite

1. **Ajoutez la variable** dans `app/src/main/jni/Variable.h` :
   ```cpp
   struct Variable {
       // ... variables existantes ...
       bool MyNewFeature = false;
   };
   ```

2. **Ajoutez le hook** dans `app/src/main/jni/Hooks.h` — trouvez ou creez le hook de fonction qui patche le comportement du jeu.

3. **Ajoutez la chaine de traduction** dans `app/src/main/jni/Languages.h` :
   ```cpp
   struct TranslationStrings {
       // ... chaines existantes ...
       const char* cb_my_new_feature;
   };
   ```
   Puis ajoutez le texte traduit pour les 7 langues dans le tableau `translations[]`.

4. **Ajoutez le toggle dans l'interface** dans `app/src/main/jni/Brand/ZukeBRMenu.h` :
   ```cpp
   // Dans DrawPlayer(), DrawSFeatures(), ou la fonction appropriee :
   Feature("##myfeature", TR(cb_my_new_feature), &var.MyNewFeature, true);
   ```

   | Fonction Draw | Onglet |
   |---------------|--------|
   | `DrawPlayer()` | Cheats joueur (mode dieu, vitesse...) |
   | `DrawSFeatures()` | Cheats jeu et construction (skins, artisanat...) |
   | `DrawSettings()` | Parametres du menu |

5. **Recompilez** dans AIDE.

### Comment supprimer une fonctionnalite

1. Supprimez (ou commentez) la ligne `Feature("##...", ...)` dans `ZukeBRMenu.h`.
2. Optionnellement, supprimez la variable de `Variable.h`, le hook de `Hooks.h`, et la traduction de `Languages.h`.
3. Recompilez dans AIDE.

### Comment ajouter une nouvelle langue

1. Ajoutez une nouvelle entree dans l'enum `Language` dans `Languages.h` :
   ```cpp
   enum Language {
       // ...
       LANG_FR,
       LANG_DE,        // <-- nouveau
       LANG_COUNT
   };
   ```

2. Ajoutez le nom de la langue dans `languageOptions[]` :
   ```cpp
   "  Deutsch"     // <-- nouvelle entree
   ```

3. Ajoutez un bloc de traduction complet dans le tableau `translations[]`.

### Comment ajouter un nouvel onglet de menu

Le menu comporte 5 onglets dans `Brand/ZukeBRMenu.h` :

| Onglet | Enum | Fonction Draw |
|--------|------|---------------|
| Player | `TAB_PLAYER` | `DrawPlayer()` |
| Camera | `TAB_CAMERA` | `DrawCamera()` |
| Game Manager | `TAB_GM` | `DrawGameManager()` |
| Special Features | `TAB_SFEAT` | `DrawSFeatures()` |
| Settings | `TAB_SETTINGS` | `DrawSettings()` |

Pour ajouter un nouvel onglet :
1. Ajoutez une nouvelle valeur d'enum `TAB_`.
2. Ajoutez son icone et son label dans la section de la barre laterale de `ZukeBRMenu.h`.
3. Creez une fonction `DrawMyTab()`.
4. Ajoutez le `case` dans le `switch` principal.

---

## Configuration de compilation

| Parametre | Valeur |
|-----------|--------|
| `compileSdkVersion` | 30 |
| `minSdkVersion` | 19 |
| `targetSdkVersion` | 28 |
| ABI | `arm64-v8a` (64-bit uniquement) |
| Standard C++ | C++17 |
| STL | `c++_static` |
| Hooking | Dobby (statique) + Substrate + And64InlineHook |
| Optimisation | `-O1` (compatible AIDE) |

---

## Credits

- [ImGui](https://github.com/ocornut/imgui) - Interface graphique en mode immediat
- [Dobby](https://github.com/jmpews/Dobby) - Framework de hooking leger
- [KittyMemory](https://github.com/MJx0/KittyMemory) - Patching memoire
- [And64InlineHook](https://github.com/AeonLucid/And64InlineHook) - Hook inline ARM64
- [LGLTeam Mod Menu](https://github.com/LGLTeam/Android-Mod-Menu) - Template de base
- [Oxorany](https://github.com/llxiaoyuan/oxorany) - Chiffrement de chaines
- [Il2CppDumper](https://github.com/Perfare/Il2CppDumper) par Perfare - Dumper de metadonnees Il2Cpp
- **D-M-Z.store / DZZHACKS** - Branding ZukeBR et integration DMZCore

## Licence

Ce projet est sous licence [GNU General Public License v3.0](LICENSE).
