🌐 **Language / Langue / Idioma:**
[English](README.md) | [Portugues (BR)](README_PTBR.md) | [Italiano](README_IT.md) | [Espanol](README_ES.md) | [Russkiy](README_RU.md) | [Indonesia](README_ID.md) | [Francais](README_FR.md)

# Last Day on Earth - Mod Menu (ZukeBR / DMZCore)

Mod menu per Android di **Last Day on Earth: Survival** realizzato con [ImGui](https://github.com/ocornut/imgui). Include un overlay completo nel gioco con trucchi, editor e strumenti.

## Funzionalità

- Overlay basato su ImGui (OpenGL ES 3.0)
- Due librerie native: `libZukeBr.so` (menu + hook) e `libDMZCore.so` (motore principale)
- Hooking Il2Cpp con supporto auto-aggiornamento
- Patching con Dobby + Substrate + KittyMemory
- Crittografia delle stringhe tramite Oxorany
- Icone animali, icone oggetti e asset incorporati
- Diagnostica salvataggi, tracciamento caricamento e strumenti di backup

### Lista dei Trucchi

**Giocatore**
| Funzione | Variable | File |
|----------|----------|------|
| Modalità Dio (Immortale) | `var.GodMode` | `Variable.h:78` |
| Uccisione in un Colpo | `var.OneHit` | `Variable.h:64` |
| Durabilità Illimitata | `var.DurabilityMax` | `Variable.h:67` |
| Rileva Nemici Lontani | `var.DetectEnemy` | `Variable.h:66` |
| Uso Infinito Oggetti | `var.FoodDontLose` | `Variable.h:55` |
| Raccolta Rapida | `var.FastGather` | `Variable.h:90` |
| Corsa Rapida sulla Mappa | `var.FastRunMap` | `Variable.h:68` |
| Apertura Casse Istantanea | `var.FastLoot` | `Variable.h:65` |
| Velocità Giocatore (slider) | `var.Speed` | `Variable.h:109` |

**Gioco**
| Funzione | Variable | File |
|----------|----------|------|
| Sblocca Skin Giocatore | `var.UnlockSkins` | `Variable.h:48` |
| Sblocca Skin Moto | `var.UnlockBikeSkins` | `Variable.h:49` |
| Sblocca Skin ATV | `var.UnlockAtvSkins` | `Variable.h:50` |
| Sblocca Pass Sopravvivenza | `var.ThereIsAnyPremium` | `Variable.h:53` |
| Sblocca Pass Battaglia | `var.UnlockPremium` | `Variable.h:51` |
| Livello Max Pass Battaglia | `var.IsPremiumLvl` | `Variable.h:52` |
| Nessun Codice Bunker | `var.NoBunkerCode` | `Variable.h:88` |

**Costruzione e Fabbricazione**
| Funzione | Variable | File |
|----------|----------|------|
| Fabbricazione Gratuita | `var.NoRequerLVL` | `Variable.h:59` |
| Costruzione Gratuita | `var.FreeBuild` | `Variable.h:97` |
| Finalizza Edifici | `var.FinalizeBuild` | `Variable.h:70` |
| Nessun Limite Costruzione | `var.NoLimitBuild` | `Variable.h:82` |
| Costruisci Ovunque | `var.BuildEverywhere` | `Variable.h:85` |
| Banco di Lavoro Rapido | `var.FastWorkBench2` | `Variable.h:57` |
| Rimuovi Costruzione | `var.RemoveBuild` | `Variable.h:83` |
| Sblocca Progetti | `var.UnlockBlueprint` | `Variable.h:84` |

**Game Manager** (sotto-pagine)
- Controllore Missioni (completa/resetta missioni)
- Editor Posta (aggiungi/rimuovi/modifica oggetti, modalità x999)
- Gestore Zaino (modifica inventario)
- Editor Animali (abilità cani, canile, crescita)
- Editor Mercenari
- Editor Punti Evento
- Diagnostica Salvataggi

## Lingue Supportate

Il menu supporta **7 lingue**, selezionabili nel gioco:

| # | Lingua | Codice |
|---|--------|--------|
| 0 | Portugues (BR) | `LANG_PTBR` |
| 1 | English | `LANG_EN` |
| 2 | Italiano | `LANG_IT` |
| 3 | Espanol | `LANG_ES` |
| 4 | Russkiy | `LANG_RU` |
| 5 | Indonesia | `LANG_ID` |
| 6 | Francais | `LANG_FR` |

---

## Screenshot

| Benvenuto e Lingua | Impostazioni |
|:--:|:--:|
| ![Welcome](screenshots/welcome_language.jpg) | ![Settings](screenshots/settings.jpg) |

| Giocatore | Telecamera |
|:--:|:--:|
| ![Player](screenshots/player.jpg) | ![Camera](screenshots/camera.jpg) |

| S+ Features (Gioco e Costruzione) | Game Manager — Missioni |
|:--:|:--:|
| ![Features](screenshots/features.jpg) | ![Tasks](screenshots/game_manager_tasks.jpg) |

| Game Manager — Animali | Crediti |
|:--:|:--:|
| ![Pets](screenshots/game_manager_pets.jpg) | ![Credits](screenshots/credits.jpg) |

---

## Requisiti

Tutto si fa su Android, non serve un PC.

- **AIDE Pro 2.8.7** — IDE per Android per compilare il progetto → incluso: [`tools/AIDE_Pro_2.8.7.apk`](tools/AIDE_Pro_2.8.7.apk)
- **NDK arm64 per AIDE** — Necessario per compilare codice nativo C++ (64-bit) → Link di download in arrivo (386 MB, troppo grande per GitHub)
- [MT Manager](https://mt2.cn/) — Gestore file e editor APK. Usato per modificare `classes.dex` (iniezione smali), gestire e aggiungere file sorgente, copiare le librerie `.so` nell'APK e firmare l'APK finale
- [APKTool M](https://maximoff.su/apktool) — Per decompilare, unificare (antisplit) e ricompilare l'APK del gioco
- [Il2CppDumper](https://il2cppdumper.com/) di Perfare — Per estrarre i metadati Il2Cpp dal gioco (`dump.cs`). Fornisce nomi delle classi, offset dei metodi e layout dei campi necessari per scrivere gli hook

> **Nota:** Il tuo dispositivo deve supportare ARM64 (64-bit). Il progetto compila solo per `arm64-v8a`.
> Ci sono molti tutorial su AIDE su YouTube. Eccone uno: [AIDE CMods tutorial](https://youtu.be/VYvKEFHSgkg)

---

## Struttura del Progetto

```
app/
  src/main/
    java/Dzz/zukebr/cheat/     Livello Java (MainActivity, GLSurfaceView)
    jni/                        Codice sorgente nativo C++
      main.cpp                  Punto di ingresso principale + tutti gli hook
      Android.mk                Script di compilazione NDK
      Application.mk            Configurazione ABI e piattaforma (solo arm64-v8a)
      Variable.h                Tutte le variabili di attivazione funzioni
      Hooks.h                   Hook delle funzioni del gioco
      DMZCore.cpp               Libreria del motore principale
      ImGui/                    Libreria ImGui + backend Android/OpenGL
      Brand/                    Branding ZukeBR (loghi, stile, menu, asset)
        ZukeBRStyle.h           Tavolozza colori + skin dei widget
        ZukeBRMenu.h            Layout del menu, schede, toggle delle funzioni
        ZukeBRTextures.h        Caricamento texture logo/sfondo
        ZukeBRCredits.h         Pagina crediti (link, YouTube, social)
        ZukeBRItems.h           Pagine editor oggetti (Posta, Zaino)
        ZukeBRCamera.h          Pagina controlli telecamera
        ZukeBRKeyboard.h        Tastiera nel gioco
        ZukeBRAssets.S           Asset PNG incorporati (assembly .incbin)
        zuke_br_logo.png        Immagine logo del menu
        zuke_br_menu_bg.png     Immagine sfondo del menu
        dmz_core_logo.png       Logo crediti DMZCore
      Languages.h               Stringhe di traduzione multilingua
      Themes/Theme.h            Tema colori ImGui (rosso scuro)
      Draw/                     ESP e ricerca giocatori
      KittyMemory/              Patching memoria
      Substrate/                Motore di hooking Substrate
      And64InlineHook/          Hooking inline ARM64
      AutoUpdate/               Sistema auto-aggiornamento Il2Cpp
      dobby/                    Hooking Dobby (librerie statiche precompilate)
      oxorany/                  Crittografia stringhe
      Font/                     Font incorporati (GoogleSans, Roboto, FontAwesome)
    jniLibs/arm64-v8a/          Librerie .so precompilate (pronte all'uso)
    res/                        Risorse Android (icone, layout, stili)
    AndroidManifest.xml         Package: Dzz.zukebr.cheat
  build.gradle                  Configurazione Gradle dell'app
build.gradle                    Configurazione Gradle root
settings.gradle                 Impostazioni Gradle
```

---

## Come Compilare con AIDE

### Passo 1: Installare AIDE + NDK

1. Installa **AIDE Pro** dall'APK incluso: `tools/AIDE_Pro_2.8.7.apk`.
2. Scarica il **NDK arm64 tar.gz** (link nei Requisiti sopra) e importalo in AIDE (Impostazioni > Build & Run > Percorso NDK).
3. Clona o scarica questo repository nella memoria del tuo dispositivo.

### Passo 2: Aprire e compilare

1. Apri AIDE e naviga fino alla cartella del progetto.
2. Apri `build.gradle` per caricare il progetto.
3. Premi **Run** (pulsante play) per compilare.

AIDE compilerà il codice nativo tramite `ndk-build` usando `app/src/main/jni/Android.mk`.

> **Ottimizzazioni di compilazione per AIDE:**
> - `OXORANY_DISABLE_OBFUSCATION` — Rimuove le ramificazioni pesanti anti-decompilazione (le stringhe restano crittografate, la compilazione è molto più veloce)
> - `OXORANY_ROUNDS=8` — Riduce le istanziazioni di template (~150.000 in meno)
> - Ottimizzazione `-O1` — Previene i crash OOM su dispositivi con poca RAM
> - Dati incorporati (font, icone) compilati separatamente in `EmbeddedData.cpp`
> - Asset di marca incorporati tramite `.incbin` (assembly) invece di array C++ per evitare OOM

### Passo 3: Ottenere le librerie compilate

Dopo una compilazione riuscita, i file `.so` si trovano in:
```
app/src/main/jniLibs/arm64-v8a/libZukeBr.so
app/src/main/jniLibs/arm64-v8a/libDMZCore.so
```

### Usare le Librerie Precompilate

Se non vuoi compilare, i file `.so` precompilati sono già inclusi in:
```
app/src/main/jniLibs/arm64-v8a/libZukeBr.so
app/src/main/jniLibs/arm64-v8a/libDMZCore.so
```
Puoi usarli direttamente per l'iniezione.

---

## Come Ottenere il Dump Il2Cpp

Il mod menu aggancia le funzioni del gioco tramite i loro offset di memoria. Per trovare questi offset quando il gioco si aggiorna, devi fare il dump dei metadati Il2Cpp.

1. Vai su [il2cppdumper.com](https://il2cppdumper.com/) (di Perfare).
2. Carica il `libil2cpp.so` del gioco (da `lib/arm64-v8a/`) e `global-metadata.dat` (da `assets/bin/Data/Managed/`).
3. Scarica il `dump.cs` generato.
4. Cerca in `dump.cs` i nomi delle classi e dei metodi che ti servono (es. `PlayerStats`, `TakeDamage`, `get_IsAlive`).
5. Usa gli offset dal dump per aggiornare gli hook in `Hooks.h`.

> Il progetto include un **sistema di auto-aggiornamento** (`AutoUpdate/`) che può risolvere alcuni offset a runtime, ma le nuove versioni del gioco potrebbero richiedere un dump fresco per trovare offset modificati.

---

## Come Iniettare nel Gioco

Tutta l'iniezione si fa su Android usando **MT Manager** per modificare l'APK del gioco, gestire i file e modificare `classes.dex` direttamente.

### Passo 1: Preparare l'APK del gioco

1. Ottieni l'APK di **Last Day on Earth** dal tuo dispositivo.
2. Se è un APK diviso (file `.apk` multipli), usa **APKTool M** per **unificarlo** (antisplit) in un unico APK.
3. Apri l'APK del gioco in **MT Manager**.

### Passo 2: Aggiungere le librerie

Usando MT Manager, aggiungi entrambi i file `.so` nell'APK:

```
lib/arm64-v8a/libZukeBr.so
lib/arm64-v8a/libDMZCore.so
```

> **Importante:** Usa solo `arm64-v8a`. Mettere una libreria 64-bit in una cartella `armeabi-v7a` farà crashare il gioco.

### Passo 3: Aggiungere lo smali del mod menu

Usando MT Manager, aggiungi l'intera cartella `smali/Dzz/` dal codice sorgente del mod menu nel `classes.dex` del gioco. Questo aggiunge il package `Dzz.zukebr.cheat` (MainActivity, FloatingView, ecc.) al gioco.

### Passo 4: Iniettare la chiamata di avvio in UnityPlayerActivity

Questo è il passo chiave. Il gioco usa Unity, quindi devi agganciarti all'avvio del player Unity.

1. In **MT Manager**, apri il `classes.dex` del gioco con il **Dex Editor**.
2. Naviga a: `com/unity3d/player` → trova **`UnityPlayerActivity`**
3. Apri `UnityPlayerActivity` e trova il metodo **`onCreate`**.
4. **Aggiungi questa riga subito dopo `.registers`** (all'inizio di `onCreate`):
   ```smali
   invoke-static {p0}, LDzz/zukebr/cheat/MainActivity;->Start(Landroid/content/Context;)V
   ```

   `p0` è l'istanza dell'Activity (Context). Questo chiama il metodo `Start()` del mod menu che carica le librerie native e lancia l'overlay.

**Esempio** — il tuo `onCreate` dovrebbe apparire così dopo l'iniezione:
```smali
.method public onCreate(Landroid/os/Bundle;)V
    .registers 4

    invoke-static {p0}, LDzz/zukebr/cheat/MainActivity;->Start(Landroid/content/Context;)V

    # ... resto del codice originale di onCreate ...
```

| Trova UnityPlayerActivity | Aggiungi invoke-static in onCreate |
|:--:|:--:|
| ![Dex Editor](screenshots/dex_editor_classes.jpg) | ![Smali Injection](screenshots/smali_injection.jpg) |

### Passo 5: Ricompilare e installare

1. In MT Manager, **salva** l'APK modificato.
2. MT Manager **firmerà** l'APK automaticamente.
3. **Installa** sul tuo dispositivo. Disinstalla il gioco originale prima se le firme non corrispondono.
4. Avvia il gioco. L'overlay del mod menu apparirà.

---

## Guida alla Personalizzazione

### Cambiare il Logo e le Immagini di Sfondo

Il menu usa 3 immagini PNG incorporate nel `.so` tramite assembly (`.incbin`):

| Immagine | File | Utilizzo |
|----------|------|----------|
| Logo del menu | `app/src/main/jni/Brand/zuke_br_logo.png` | Logo mostrato nella barra laterale |
| Sfondo del menu | `app/src/main/jni/Brand/zuke_br_menu_bg.png` | Sfondo dietro il menu |
| Logo crediti DMZ | `app/src/main/jni/Brand/dmz_core_logo.png` | Banner nella pagina crediti |

**Per sostituirle:** Sostituisci semplicemente i file PNG con le tue immagini (mantieni gli stessi nomi file). Le immagini vengono incorporate in fase di compilazione da `Brand/ZukeBRAssets.S` usando `.incbin`, quindi basta ricompilare dopo la sostituzione.

I percorsi sono definiti in `Android.mk`:
```makefile
LOCAL_CFLAGS += -DZUKE_LOGO_PNG_PATH=\"$(LOCAL_PATH)/Brand/zuke_br_logo.png\"
LOCAL_CFLAGS += -DZUKE_BG_PNG_PATH=\"$(LOCAL_PATH)/Brand/zuke_br_menu_bg.png\"
```

### Cambiare il Nome del Brand e il Testo

Il nome del brand "ZUKE BR" e il testo correlato appaiono in diversi file:

| Cosa | Dove |
|------|------|
| Filigrana del brand | `Brand/ZukeBRMenu.h` — cerca `"ZUKE BR  /  RED EDITION"` |
| Autore nei crediti | `Brand/ZukeBRCredits.h` — `kCreditsAuthor = "DZZHACKS"` |
| Versione nei crediti | `Brand/ZukeBRCredits.h` — `kCreditsVersion = "1.0.0"` |
| Link social (YouTube, Discord, Telegram, Modsfire) | `Brand/ZukeBRCredits.h` — `kCreditsChannel`, `kCreditsDiscord`, ecc. |
| Link supporto | `Brand/ZukeBRCredits.h` — `kZukeBRSupport`, `kZukeBRKoFi` |
| Tag brand in .rodata (visibile negli editor hex) | `main.cpp` — array `dmz_brand[]` |
| Nome libreria | `Android.mk` — `LOCAL_MODULE := ZukeBr` |
| Java loadLibrary | `MainActivity.java` — `System.loadLibrary("ZukeBr")` |

> **Se rinomini la libreria** (es. `ZukeBr` -> `MyMenu`), aggiorna `LOCAL_MODULE` in `Android.mk`, la chiamata `System.loadLibrary()` in `MainActivity.java`, **e** la riga di iniezione smali.

### Cambiare la Tavolozza dei Colori

L'intero menu usa uno schema di colori **rosso/nero** definito in `Brand/ZukeBRStyle.h`:

```cpp
// Colori principali della tavolozza (in cima a ZukeBRStyle.h)
static constexpr ImU32 kRed       = IM_COL32(244,  34,  43, 255);  // Rosso principale
static constexpr ImU32 kRedLight  = IM_COL32(255,  77,  80, 255);  // Rosso hover/accento
static constexpr ImU32 kText      = IM_COL32(241, 235, 237, 255);  // Colore testo principale
static constexpr ImU32 kMuted     = IM_COL32(155, 145, 150, 255);  // Testo secondario
static constexpr ImU32 kBorder    = IM_COL32(112,  15,  19, 175);  // Colore bordo
static constexpr ImU32 kLineSoft  = IM_COL32(112,  15,  19,  88);  // Linee separatrici
static constexpr ImU32 kTrackOff  = IM_COL32( 45,  35,  39, 245);  // Traccia toggle (spento)
static constexpr ImU32 kTrack     = IM_COL32( 47,  30,  34, 255);  // Traccia slider
```

**Esempio — cambiare a tema blu:**
```cpp
static constexpr ImU32 kRed       = IM_COL32( 34, 120, 244, 255);  // Blu principale
static constexpr ImU32 kRedLight  = IM_COL32( 77, 150, 255, 255);  // Blu hover/accento
static constexpr ImU32 kBorder    = IM_COL32( 15,  50, 112, 175);  // Bordo
static constexpr ImU32 kLineSoft  = IM_COL32( 15,  50, 112,  88);  // Separatori
```

**Funzioni colore testo** (anche in `ZukeBRStyle.h`):
```cpp
inline ImVec4 ColTitle() { return ImVec4(1.00f, 0.30f, 0.31f, 1.0f); }  // Titoli di sezione
inline ImVec4 ColText()  { return ImVec4(0.945f, 0.92f, 0.93f, 1.0f); } // Testo del corpo
inline ImVec4 ColMuted() { return ImVec4(0.61f, 0.57f, 0.59f, 1.0f); }  // Testo attenuato
inline ImVec4 ColGood()  { return ImVec4(0.45f, 0.92f, 0.55f, 1.0f); }  // Successo (verde)
inline ImVec4 ColWarn()  { return ImVec4(1.00f, 0.72f, 0.30f, 1.0f); }  // Avviso (arancione)
inline ImVec4 ColBad()   { return ImVec4(1.00f, 0.36f, 0.33f, 1.0f); }  // Errore (rosso)
```

Il **tema base ImGui** (sfondi finestre, popup) è in `Themes/Theme.h` — `SetDarkRedTheme()`.

I **colori a livello widget** (pulsanti, toggle, slider, schede) sono in `PushPageStyle()` in `ZukeBRStyle.h` (27 colori ImGui + 12 variabili di stile).

### Come Aggiungere una Nuova Funzione

1. **Aggiungi la variabile** in `app/src/main/jni/Variable.h`:
   ```cpp
   struct Variable {
       // ... variabili esistenti ...
       bool MyNewFeature = false;
   };
   ```

2. **Aggiungi l'hook** in `app/src/main/jni/Hooks.h` — trova o crea l'hook della funzione che modifica il comportamento del gioco.

3. **Aggiungi la stringa di traduzione** in `app/src/main/jni/Languages.h`:
   ```cpp
   struct TranslationStrings {
       // ... stringhe esistenti ...
       const char* cb_my_new_feature;
   };
   ```
   Poi aggiungi il testo tradotto per tutte e 7 le lingue nell'array `translations[]`.

4. **Aggiungi il toggle nell'UI** in `app/src/main/jni/Brand/ZukeBRMenu.h`:
   ```cpp
   // In DrawPlayer(), DrawSFeatures(), o la funzione appropriata:
   Feature("##myfeature", TR(cb_my_new_feature), &var.MyNewFeature, true);
   ```

   | Funzione Draw | Scheda |
   |--------------|--------|
   | `DrawPlayer()` | Trucchi giocatore (modalità dio, velocità...) |
   | `DrawSFeatures()` | Trucchi gioco e costruzione (skin, fabbricazione...) |
   | `DrawSettings()` | Impostazioni del menu |

5. **Ricompila** in AIDE.

### Come Rimuovere una Funzione

1. Rimuovi (o commenta) la riga `Feature("##...", ...)` da `ZukeBRMenu.h`.
2. Facoltativamente rimuovi la variabile da `Variable.h`, l'hook da `Hooks.h` e la traduzione da `Languages.h`.
3. Ricompila in AIDE.

### Come Aggiungere una Nuova Lingua

1. Aggiungi una nuova voce all'enum `Language` in `Languages.h`:
   ```cpp
   enum Language {
       // ...
       LANG_FR,
       LANG_DE,        // <-- nuova
       LANG_COUNT
   };
   ```

2. Aggiungi il nome della lingua a `languageOptions[]`:
   ```cpp
   "  Deutsch"     // <-- nuova voce
   ```

3. Aggiungi un blocco di traduzione completo nell'array `translations[]`.

### Come Aggiungere una Nuova Scheda al Menu

Il menu ha 5 schede in `Brand/ZukeBRMenu.h`:

| Scheda | Enum | Funzione Draw |
|--------|------|---------------|
| Player | `TAB_PLAYER` | `DrawPlayer()` |
| Camera | `TAB_CAMERA` | `DrawCamera()` |
| Game Manager | `TAB_GM` | `DrawGameManager()` |
| Special Features | `TAB_SFEAT` | `DrawSFeatures()` |
| Settings | `TAB_SETTINGS` | `DrawSettings()` |

Per aggiungere una nuova scheda:
1. Aggiungi un nuovo valore enum `TAB_`.
2. Aggiungi la sua icona e etichetta nella sezione della barra laterale di `ZukeBRMenu.h`.
3. Crea una funzione `DrawMyTab()`.
4. Aggiungi il `case` nello `switch` principale.

---

## Configurazione di Compilazione

| Impostazione | Valore |
|-------------|--------|
| `compileSdkVersion` | 30 |
| `minSdkVersion` | 19 |
| `targetSdkVersion` | 28 |
| ABI | `arm64-v8a` (solo 64-bit) |
| C++ Standard | C++17 |
| STL | `c++_static` |
| Hooking | Dobby (statico) + Substrate + And64InlineHook |
| Ottimizzazione | `-O1` (compatibile con AIDE) |

---

## Crediti

- [ImGui](https://github.com/ocornut/imgui) - GUI a modalità immediata
- [Dobby](https://github.com/jmpews/Dobby) - Framework di hooking leggero
- [KittyMemory](https://github.com/MJx0/KittyMemory) - Patching memoria
- [And64InlineHook](https://github.com/AeonLucid/And64InlineHook) - Hook inline ARM64
- [LGLTeam Mod Menu](https://github.com/LGLTeam/Android-Mod-Menu) - Template base
- [Oxorany](https://github.com/llxiaoyuan/oxorany) - Crittografia stringhe
- [Il2CppDumper](https://github.com/Perfare/Il2CppDumper) di Perfare - Estrattore metadati Il2Cpp
- **D-M-Z.store / DZZHACKS** - Branding ZukeBR e integrazione DMZCore

## Licenza

Questo progetto è rilasciato sotto la [GNU General Public License v3.0](LICENSE).
