🌐 **Language / Langue / Idioma:**
[English](README.md) | [Portugues (BR)](README_PTBR.md) | [Italiano](README_IT.md) | [Espanol](README_ES.md) | [Russkiy](README_RU.md) | [Indonesia](README_ID.md) | [Francais](README_FR.md)

# Last Day on Earth - Mod Menu (ZukeBR / DMZCore)

Android mod menu for **Last Day on Earth: Survival** built with [ImGui](https://github.com/ocornut/imgui). Features a full in-game overlay with cheats, editors and tools.

## Features

- ImGui-based overlay (OpenGL ES 3.0)
- Dual native libraries: `libZukeBr.so` (menu + hooks) and `libDMZCore.so` (core engine)
- Il2Cpp hooking with auto-update support
- Dobby + Substrate + KittyMemory patching
- String encryption via Oxorany
- Pet icons, item icons and embedded assets
- Save diagnostics, load tracing and backup tools

### Cheat Features List

**Player**
| Feature | Variable | File |
|---------|----------|------|
| God Mode (Immortal) | `var.GodMode` | `Variable.h:78` |
| One Hit Kill | `var.OneHit` | `Variable.h:64` |
| Unlimited Durability | `var.DurabilityMax` | `Variable.h:67` |
| Detect Enemies Far | `var.DetectEnemy` | `Variable.h:66` |
| Infinite Use Item | `var.FoodDontLose` | `Variable.h:55` |
| Fast Gathering | `var.FastGather` | `Variable.h:90` |
| Fast Run on Map | `var.FastRunMap` | `Variable.h:68` |
| Open Chest Instant | `var.FastLoot` | `Variable.h:65` |
| Player Speed (slider) | `var.Speed` | `Variable.h:109` |

**Game**
| Feature | Variable | File |
|---------|----------|------|
| Unlock Player Skins | `var.UnlockSkins` | `Variable.h:48` |
| Unlock Moto Skins | `var.UnlockBikeSkins` | `Variable.h:49` |
| Unlock ATV Skins | `var.UnlockAtvSkins` | `Variable.h:50` |
| Unlock Survivor Pass | `var.ThereIsAnyPremium` | `Variable.h:53` |
| Unlock Battlepass | `var.UnlockPremium` | `Variable.h:51` |
| Max Battlepass Level | `var.IsPremiumLvl` | `Variable.h:52` |
| No Bunker Code | `var.NoBunkerCode` | `Variable.h:88` |

**Build & Craft**
| Feature | Variable | File |
|---------|----------|------|
| Free Crafting | `var.NoRequerLVL` | `Variable.h:59` |
| Free Build | `var.FreeBuild` | `Variable.h:97` |
| Finalize Buildings | `var.FinalizeBuild` | `Variable.h:70` |
| No Limit Building | `var.NoLimitBuild` | `Variable.h:82` |
| Build Everywhere | `var.BuildEverywhere` | `Variable.h:85` |
| Fast Workbench | `var.FastWorkBench2` | `Variable.h:57` |
| Remove Build | `var.RemoveBuild` | `Variable.h:83` |
| Unlock Blueprint | `var.UnlockBlueprint` | `Variable.h:84` |

**Game Manager** (sub-pages)
- Task Controller (complete/reset quests)
- Inbox Editor (add/remove/modify items, x999 mode)
- Backpack Manager (inventory editing)
- Pets Editor (dog perks, kennel, growth)
- Mercenaries Editor
- Event Points Editor
- Save Diagnostics

## Supported Languages

The menu supports **7 languages**, selectable in-game:

| # | Language | Code |
|---|----------|------|
| 0 | Portugues (BR) | `LANG_PTBR` |
| 1 | English | `LANG_EN` |
| 2 | Italiano | `LANG_IT` |
| 3 | Espanol | `LANG_ES` |
| 4 | Russkiy | `LANG_RU` |
| 5 | Indonesia | `LANG_ID` |
| 6 | Francais | `LANG_FR` |

---

## Screenshots

| Welcome & Language | Settings |
|:--:|:--:|
| ![Welcome](screenshots/welcome_language.jpg) | ![Settings](screenshots/settings.jpg) |

| Player | Camera |
|:--:|:--:|
| ![Player](screenshots/player.jpg) | ![Camera](screenshots/camera.jpg) |

| S+ Features (Game & Build) | Game Manager — Tasks |
|:--:|:--:|
| ![Features](screenshots/features.jpg) | ![Tasks](screenshots/game_manager_tasks.jpg) |

| Game Manager — Pets | Credits |
|:--:|:--:|
| ![Pets](screenshots/game_manager_pets.jpg) | ![Credits](screenshots/credits.jpg) |

---

## Requirements

Everything is done on Android, no PC needed.

- **AIDE Pro 2.8.7** — Android IDE to compile the project → included: [`tools/AIDE_Pro_2.8.7.apk`](tools/AIDE_Pro_2.8.7.apk)
- **NDK arm64 for AIDE** — Required to compile native C++ code (64-bit) → Download link coming soon (386 MB, too large for GitHub)
- [MT Manager](https://mt2.cn/) — File manager and APK editor. Used to edit `classes.dex` (smali injection), manage and add source files, copy `.so` libraries into the APK, and sign the final APK
- [APKTool M](https://maximoff.su/apktool) — To decompile, antisplit and recompile the game APK
- [Il2CppDumper](https://il2cppdumper.com/) by Perfare — To dump Il2Cpp metadata from the game (`dump.cs`). Provides class names, method offsets and field layouts needed to write hooks

> **Note:** Your device must support ARM64 (64-bit). The project builds only `arm64-v8a`.
> There are many AIDE setup tutorials on YouTube. Here is one: [AIDE CMods tutorial](https://youtu.be/VYvKEFHSgkg)

---

## Project Structure

```
app/
  src/main/
    java/Dzz/zukebr/cheat/     Java layer (MainActivity, GLSurfaceView)
    jni/                        Native C++ sources
      main.cpp                  Main entry point + all hooks
      Android.mk                NDK build script
      Application.mk            ABI & platform config (arm64-v8a only)
      Variable.h                All feature toggle variables
      Hooks.h                   Game function hooks
      DMZCore.cpp               Core engine library
      ImGui/                    ImGui library + Android/OpenGL backends
      Brand/                    ZukeBR branding (logos, style, menu, assets)
        ZukeBRStyle.h           Color palette + widget skins
        ZukeBRMenu.h            Menu layout, tabs, feature toggles
        ZukeBRTextures.h        Logo/background texture loading
        ZukeBRCredits.h         Credits page (links, YouTube, socials)
        ZukeBRItems.h           Item editor pages (Inbox, Backpack)
        ZukeBRCamera.h          Camera controls page
        ZukeBRKeyboard.h        In-game keyboard
        ZukeBRAssets.S           Embedded PNG assets (assembly .incbin)
        zuke_br_logo.png        Menu logo image
        zuke_br_menu_bg.png     Menu background image
        dmz_core_logo.png       DMZCore credits logo
      Languages.h               Multi-language translation strings
      Themes/Theme.h            ImGui color theme (dark red)
      Draw/                     ESP and player search
      KittyMemory/              Memory patching
      Substrate/                Substrate hooking engine
      And64InlineHook/          ARM64 inline hooking
      AutoUpdate/               Il2Cpp auto-update system
      dobby/                    Dobby hooking (prebuilt static libs)
      oxorany/                  String encryption
      Font/                     Embedded fonts (GoogleSans, Roboto, FontAwesome)
    jniLibs/arm64-v8a/          Prebuilt .so libraries (ready to use)
    res/                        Android resources (icons, layouts, styles)
    AndroidManifest.xml         Package: Dzz.zukebr.cheat
  build.gradle                  App-level Gradle config
build.gradle                    Root Gradle config
settings.gradle                 Gradle settings
```

---

## How to Build with AIDE

### Step 1: Install AIDE + NDK

1. Install **AIDE Pro** from the included APK: `tools/AIDE_Pro_2.8.7.apk`.
2. Download the **NDK arm64 tar.gz** (link in Requirements above) and import it into AIDE (Settings > Build & Run > NDK path).
3. Clone or download this repository to your device storage.

### Step 2: Open and build

1. Open AIDE and navigate to the project folder.
2. Open `build.gradle` to load the project.
3. Press **Run** (play button) to build.

AIDE will compile the native code via `ndk-build` using `app/src/main/jni/Android.mk`.

> **Build optimizations for AIDE:**
> - `OXORANY_DISABLE_OBFUSCATION` — Removes heavy anti-decompilation branching (strings stay encrypted, build is much faster)
> - `OXORANY_ROUNDS=8` — Reduces template instantiations (~150,000 fewer)
> - `-O1` optimization — Prevents OOM kills on low-RAM devices
> - Embedded data (fonts, icons) compiled separately in `EmbeddedData.cpp`
> - Brand assets embedded via `.incbin` (assembly) instead of C++ arrays to avoid OOM

### Step 3: Get the compiled libraries

After a successful build, the `.so` files are in:
```
app/src/main/jniLibs/arm64-v8a/libZukeBr.so
app/src/main/jniLibs/arm64-v8a/libDMZCore.so
```

### Using Prebuilt Libraries

If you don't want to compile, prebuilt `.so` files are already included in:
```
app/src/main/jniLibs/arm64-v8a/libZukeBr.so
app/src/main/jniLibs/arm64-v8a/libDMZCore.so
```
You can use these directly for injection.

---

## How to Get the Il2Cpp Dump

The mod menu hooks game functions by their memory offsets. To find these offsets when the game updates, you need to dump the Il2Cpp metadata.

1. Go to [il2cppdumper.com](https://il2cppdumper.com/) (by Perfare).
2. Upload the game's `libil2cpp.so` (from `lib/arm64-v8a/`) and `global-metadata.dat` (from `assets/bin/Data/Managed/`).
3. Download the generated `dump.cs`.
4. Search `dump.cs` for the class and method names you need (e.g. `PlayerStats`, `TakeDamage`, `get_IsAlive`).
5. Use the offsets from the dump to update the hooks in `Hooks.h`.

> The project includes an **auto-update system** (`AutoUpdate/`) that can resolve some offsets at runtime, but new game versions may require a fresh dump to find changed offsets.

---

## How to Inject into the Game

All injection is done on Android using **MT Manager** to edit the game APK, manage files and edit `classes.dex` directly.

### Step 1: Prepare the game APK

1. Get the **Last Day on Earth** APK from your device.
2. If it's a split APK (multiple `.apk` files), use **APKTool M** to **antisplit** it into a single APK first.
3. Open the game APK in **MT Manager**.

### Step 2: Add the libraries

Using MT Manager, add both `.so` files into the APK:

```
lib/arm64-v8a/libZukeBr.so
lib/arm64-v8a/libDMZCore.so
```

> **Important:** Only use `arm64-v8a`. Placing a 64-bit lib in an `armeabi-v7a` folder will crash the game.

### Step 3: Add the mod menu smali

Using MT Manager, add the entire `smali/Dzz/` folder from the mod menu source into the game's `classes.dex`. This adds the `Dzz.zukebr.cheat` package (MainActivity, FloatingView, etc.) to the game.

### Step 4: Inject the start call in UnityPlayerActivity

This is the key step. The game uses Unity, so you need to hook into the Unity player's startup.

1. In **MT Manager**, open the game's `classes.dex` with the **Dex Editor**.
2. Navigate to: `com/unity3d/player` → find **`UnityPlayerActivity`**
3. Open `UnityPlayerActivity` and find the **`onCreate`** method.
4. **Add this line right after `.registers`** (at the very beginning of `onCreate`):
   ```smali
   invoke-static {p0}, LDzz/zukebr/cheat/MainActivity;->Start(Landroid/content/Context;)V
   ```

   `p0` is the Activity instance (Context). This calls the mod menu's `Start()` method which loads the native libraries and launches the overlay.

**Example** — your `onCreate` should look like this after injection:
```smali
.method public onCreate(Landroid/os/Bundle;)V
    .registers 4

    invoke-static {p0}, LDzz/zukebr/cheat/MainActivity;->Start(Landroid/content/Context;)V

    # ... rest of original onCreate code ...
```

| Find UnityPlayerActivity | Add invoke-static in onCreate |
|:--:|:--:|
| ![Dex Editor](screenshots/dex_editor_classes.jpg) | ![Smali Injection](screenshots/smali_injection.jpg) |

### Step 5: Recompile and install

1. In MT Manager, **save** the modified APK.
2. MT Manager will **sign** the APK automatically.
3. **Install** on your device. Uninstall the original game first if signatures don't match.
4. Launch the game. The mod menu overlay will appear.

---

## Customization Guide

### Changing the Logo and Background Images

The menu uses 3 PNG images embedded in the `.so` via assembly (`.incbin`):

| Image | File | Used for |
|-------|------|----------|
| Menu logo | `app/src/main/jni/Brand/zuke_br_logo.png` | Logo displayed in the sidebar |
| Menu background | `app/src/main/jni/Brand/zuke_br_menu_bg.png` | Background behind the menu |
| DMZ credits logo | `app/src/main/jni/Brand/dmz_core_logo.png` | Banner on the Credits page |

**To replace them:** Simply swap the PNG files with your own images (keep the same filenames). The images are embedded at build time by `Brand/ZukeBRAssets.S` using `.incbin`, so you just need to rebuild after replacing.

The paths are defined in `Android.mk`:
```makefile
LOCAL_CFLAGS += -DZUKE_LOGO_PNG_PATH=\"$(LOCAL_PATH)/Brand/zuke_br_logo.png\"
LOCAL_CFLAGS += -DZUKE_BG_PNG_PATH=\"$(LOCAL_PATH)/Brand/zuke_br_menu_bg.png\"
```

### Changing the Brand Name and Text

The brand name "ZUKE BR" and related text appear in several files:

| What | Where |
|------|-------|
| Brand watermark | `Brand/ZukeBRMenu.h` — search for `"ZUKE BR  /  RED EDITION"` |
| Credits author | `Brand/ZukeBRCredits.h` — `kCreditsAuthor = "DZZHACKS"` |
| Credits version | `Brand/ZukeBRCredits.h` — `kCreditsVersion = "1.0.0"` |
| Social links (YouTube, Discord, Telegram, Modsfire) | `Brand/ZukeBRCredits.h` — `kCreditsChannel`, `kCreditsDiscord`, etc. |
| Support link | `Brand/ZukeBRCredits.h` — `kZukeBRSupport`, `kZukeBRKoFi` |
| .rodata brand tag (visible in hex editors) | `main.cpp` — `dmz_brand[]` array |
| Library name | `Android.mk` — `LOCAL_MODULE := ZukeBr` |
| Java loadLibrary | `MainActivity.java` — `System.loadLibrary("ZukeBr")` |

> **If you rename the library** (e.g. `ZukeBr` -> `MyMenu`), update `LOCAL_MODULE` in `Android.mk`, the `System.loadLibrary()` call in `MainActivity.java`, **and** the smali injection line.

### Changing the Color Palette

The entire menu uses a **red/black** color scheme defined in `Brand/ZukeBRStyle.h`:

```cpp
// Main palette colors (top of ZukeBRStyle.h)
static constexpr ImU32 kRed       = IM_COL32(244,  34,  43, 255);  // Primary red
static constexpr ImU32 kRedLight  = IM_COL32(255,  77,  80, 255);  // Hover/accent red
static constexpr ImU32 kText      = IM_COL32(241, 235, 237, 255);  // Main text color
static constexpr ImU32 kMuted     = IM_COL32(155, 145, 150, 255);  // Secondary text
static constexpr ImU32 kBorder    = IM_COL32(112,  15,  19, 175);  // Border color
static constexpr ImU32 kLineSoft  = IM_COL32(112,  15,  19,  88);  // Separator lines
static constexpr ImU32 kTrackOff  = IM_COL32( 45,  35,  39, 245);  // Toggle track (off)
static constexpr ImU32 kTrack     = IM_COL32( 47,  30,  34, 255);  // Slider track
```

**Example — change to blue theme:**
```cpp
static constexpr ImU32 kRed       = IM_COL32( 34, 120, 244, 255);  // Primary blue
static constexpr ImU32 kRedLight  = IM_COL32( 77, 150, 255, 255);  // Hover/accent blue
static constexpr ImU32 kBorder    = IM_COL32( 15,  50, 112, 175);  // Border
static constexpr ImU32 kLineSoft  = IM_COL32( 15,  50, 112,  88);  // Separators
```

**Text color functions** (also in `ZukeBRStyle.h`):
```cpp
inline ImVec4 ColTitle() { return ImVec4(1.00f, 0.30f, 0.31f, 1.0f); }  // Section titles
inline ImVec4 ColText()  { return ImVec4(0.945f, 0.92f, 0.93f, 1.0f); } // Body text
inline ImVec4 ColMuted() { return ImVec4(0.61f, 0.57f, 0.59f, 1.0f); }  // Dimmed text
inline ImVec4 ColGood()  { return ImVec4(0.45f, 0.92f, 0.55f, 1.0f); }  // Success (green)
inline ImVec4 ColWarn()  { return ImVec4(1.00f, 0.72f, 0.30f, 1.0f); }  // Warning (orange)
inline ImVec4 ColBad()   { return ImVec4(1.00f, 0.36f, 0.33f, 1.0f); }  // Error (red)
```

The **base ImGui theme** (window backgrounds, popups) is in `Themes/Theme.h` — `SetDarkRedTheme()`.

The **widget-level colors** (buttons, toggles, sliders, cards) are in `PushPageStyle()` in `ZukeBRStyle.h` (27 ImGui colors + 12 style variables).

### How to Add a New Feature

1. **Add the variable** in `app/src/main/jni/Variable.h`:
   ```cpp
   struct Variable {
       // ... existing variables ...
       bool MyNewFeature = false;
   };
   ```

2. **Add the hook** in `app/src/main/jni/Hooks.h` — find or create the function hook that patches the game behavior.

3. **Add the translation string** in `app/src/main/jni/Languages.h`:
   ```cpp
   struct TranslationStrings {
       // ... existing strings ...
       const char* cb_my_new_feature;
   };
   ```
   Then add the translated text for all 7 languages in the `translations[]` array.

4. **Add the UI toggle** in `app/src/main/jni/Brand/ZukeBRMenu.h`:
   ```cpp
   // In DrawPlayer(), DrawSFeatures(), or the appropriate function:
   Feature("##myfeature", TR(cb_my_new_feature), &var.MyNewFeature, true);
   ```

   | Draw function | Tab |
   |---------------|-----|
   | `DrawPlayer()` | Player cheats (god mode, speed...) |
   | `DrawSFeatures()` | Game & Build cheats (skins, crafting...) |
   | `DrawSettings()` | Menu settings |

5. **Rebuild** in AIDE.

### How to Remove a Feature

1. Remove (or comment out) the `Feature("##...", ...)` line from `ZukeBRMenu.h`.
2. Optionally remove the variable from `Variable.h`, the hook from `Hooks.h`, and the translation from `Languages.h`.
3. Rebuild in AIDE.

### How to Add a New Language

1. Add a new entry to the `Language` enum in `Languages.h`:
   ```cpp
   enum Language {
       // ...
       LANG_FR,
       LANG_DE,        // <-- new
       LANG_COUNT
   };
   ```

2. Add the language name to `languageOptions[]`:
   ```cpp
   "  Deutsch"     // <-- new entry
   ```

3. Add a full translation block in the `translations[]` array.

### How to Add a New Menu Tab

The menu has 5 tabs in `Brand/ZukeBRMenu.h`:

| Tab | Enum | Draw Function |
|-----|------|---------------|
| Player | `TAB_PLAYER` | `DrawPlayer()` |
| Camera | `TAB_CAMERA` | `DrawCamera()` |
| Game Manager | `TAB_GM` | `DrawGameManager()` |
| Special Features | `TAB_SFEAT` | `DrawSFeatures()` |
| Settings | `TAB_SETTINGS` | `DrawSettings()` |

To add a new tab:
1. Add a new `TAB_` enum value.
2. Add its icon and label in the sidebar section of `ZukeBRMenu.h`.
3. Create a `DrawMyTab()` function.
4. Add the `case` in the main `switch` statement.

---

## Build Configuration

| Setting | Value |
|---------|-------|
| `compileSdkVersion` | 30 |
| `minSdkVersion` | 19 |
| `targetSdkVersion` | 28 |
| ABI | `arm64-v8a` (64-bit only) |
| C++ Standard | C++17 |
| STL | `c++_static` |
| Hooking | Dobby (static) + Substrate + And64InlineHook |
| Optimization | `-O1` (AIDE-safe) |

---

## Credits

- [ImGui](https://github.com/ocornut/imgui) - Immediate mode GUI
- [Dobby](https://github.com/jmpews/Dobby) - Lightweight hooking framework
- [KittyMemory](https://github.com/MJx0/KittyMemory) - Memory patching
- [And64InlineHook](https://github.com/AeonLucid/And64InlineHook) - ARM64 inline hook
- [LGLTeam Mod Menu](https://github.com/LGLTeam/Android-Mod-Menu) - Base template
- [Oxorany](https://github.com/llxiaoyuan/oxorany) - String encryption
- [Il2CppDumper](https://github.com/Perfare/Il2CppDumper) by Perfare - Il2Cpp metadata dumper
- **D-M-Z.store / DZZHACKS** - ZukeBR branding and DMZCore integration

## License

This project is licensed under the [GNU General Public License v3.0](LICENSE).
