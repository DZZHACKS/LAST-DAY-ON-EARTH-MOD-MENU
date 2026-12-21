🌐 **Language / Langue / Idioma:**
[English](README.md) | [Portugues (BR)](README_PTBR.md) | [Italiano](README_IT.md) | [Espanol](README_ES.md) | [Russkiy](README_RU.md) | [Indonesia](README_ID.md) | [Francais](README_FR.md)

# Last Day on Earth - Mod Menu (ZukeBR / DMZCore)

Mod menu para Android de **Last Day on Earth: Survival** creado con [ImGui](https://github.com/ocornut/imgui). Incluye un overlay completo dentro del juego con trucos, editores y herramientas.

## Funcionalidades

- Overlay basado en ImGui (OpenGL ES 3.0)
- Dos librerías nativas: `libZukeBr.so` (menú + hooks) y `libDMZCore.so` (motor principal)
- Hooking Il2Cpp con soporte de auto-actualización
- Parcheo con Dobby + Substrate + KittyMemory
- Encriptación de strings con Oxorany
- Iconos de mascotas, iconos de objetos y assets embebidos
- Diagnósticos de guardado, rastreo de carga y herramientas de respaldo

### Lista de Trucos

**Jugador**
| Función | Variable | File |
|---------|----------|------|
| Modo Dios (Inmortal) | `var.GodMode` | `Variable.h:78` |
| Matar de un Golpe | `var.OneHit` | `Variable.h:64` |
| Durabilidad Ilimitada | `var.DurabilityMax` | `Variable.h:67` |
| Detectar Enemigos Lejos | `var.DetectEnemy` | `Variable.h:66` |
| Uso Infinito de Objetos | `var.FoodDontLose` | `Variable.h:55` |
| Recolección Rápida | `var.FastGather` | `Variable.h:90` |
| Correr Rápido en el Mapa | `var.FastRunMap` | `Variable.h:68` |
| Abrir Cofres Instantáneo | `var.FastLoot` | `Variable.h:65` |
| Velocidad del Jugador (slider) | `var.Speed` | `Variable.h:109` |

**Juego**
| Función | Variable | File |
|---------|----------|------|
| Desbloquear Skins de Jugador | `var.UnlockSkins` | `Variable.h:48` |
| Desbloquear Skins de Moto | `var.UnlockBikeSkins` | `Variable.h:49` |
| Desbloquear Skins de ATV | `var.UnlockAtvSkins` | `Variable.h:50` |
| Desbloquear Pase de Superviviente | `var.ThereIsAnyPremium` | `Variable.h:53` |
| Desbloquear Pase de Batalla | `var.UnlockPremium` | `Variable.h:51` |
| Nivel Máximo de Pase de Batalla | `var.IsPremiumLvl` | `Variable.h:52` |
| Sin Código de Búnker | `var.NoBunkerCode` | `Variable.h:88` |

**Construcción y Fabricación**
| Función | Variable | File |
|---------|----------|------|
| Fabricación Gratis | `var.NoRequerLVL` | `Variable.h:59` |
| Construcción Gratis | `var.FreeBuild` | `Variable.h:97` |
| Finalizar Edificios | `var.FinalizeBuild` | `Variable.h:70` |
| Sin Límite de Construcción | `var.NoLimitBuild` | `Variable.h:82` |
| Construir en Cualquier Lugar | `var.BuildEverywhere` | `Variable.h:85` |
| Mesa de Trabajo Rápida | `var.FastWorkBench2` | `Variable.h:57` |
| Eliminar Construcción | `var.RemoveBuild` | `Variable.h:83` |
| Desbloquear Planos | `var.UnlockBlueprint` | `Variable.h:84` |

**Game Manager** (sub-páginas)
- Controlador de Tareas (completar/reiniciar misiones)
- Editor de Buzón (agregar/eliminar/modificar objetos, modo x999)
- Administrador de Mochila (edición de inventario)
- Editor de Mascotas (habilidades de perros, perrera, crecimiento)
- Editor de Mercenarios
- Editor de Puntos de Evento
- Diagnósticos de Guardado

## Idiomas Soportados

El menú soporta **7 idiomas**, seleccionables dentro del juego:

| # | Idioma | Código |
|---|--------|--------|
| 0 | Portugues (BR) | `LANG_PTBR` |
| 1 | English | `LANG_EN` |
| 2 | Italiano | `LANG_IT` |
| 3 | Espanol | `LANG_ES` |
| 4 | Russkiy | `LANG_RU` |
| 5 | Indonesia | `LANG_ID` |
| 6 | Francais | `LANG_FR` |

---

## Capturas de Pantalla

| Bienvenida e Idioma | Configuración |
|:--:|:--:|
| ![Welcome](screenshots/welcome_language.jpg) | ![Settings](screenshots/settings.jpg) |

| Jugador | Cámara |
|:--:|:--:|
| ![Player](screenshots/player.jpg) | ![Camera](screenshots/camera.jpg) |

| S+ Features (Juego y Construcción) | Game Manager — Tareas |
|:--:|:--:|
| ![Features](screenshots/features.jpg) | ![Tasks](screenshots/game_manager_tasks.jpg) |

| Game Manager — Mascotas | Créditos |
|:--:|:--:|
| ![Pets](screenshots/game_manager_pets.jpg) | ![Credits](screenshots/credits.jpg) |

---

## Requisitos

Todo se hace en Android, no se necesita PC.

- **AIDE Pro 2.8.7** — IDE para Android para compilar el proyecto → incluido: [`tools/AIDE_Pro_2.8.7.apk`](tools/AIDE_Pro_2.8.7.apk)
- **NDK arm64 para AIDE** — Necesario para compilar código nativo C++ (64-bit) → Enlace de descarga próximamente (386 MB, demasiado grande para GitHub)
- [MT Manager](https://mt2.cn/) — Administrador de archivos y editor de APK. Se usa para editar `classes.dex` (inyección smali), administrar y agregar archivos fuente, copiar librerías `.so` en el APK y firmar el APK final
- [APKTool M](https://maximoff.su/apktool) — Para decompilar, unificar (antisplit) y recompilar el APK del juego
- [Il2CppDumper](https://il2cppdumper.com/) de Perfare — Para extraer los metadatos Il2Cpp del juego (`dump.cs`). Proporciona nombres de clases, offsets de métodos y layouts de campos necesarios para escribir hooks

> **Nota:** Tu dispositivo debe soportar ARM64 (64-bit). El proyecto solo compila para `arm64-v8a`.
> Hay muchos tutoriales de AIDE en YouTube. Aquí hay uno: [AIDE CMods tutorial](https://youtu.be/VYvKEFHSgkg)

---

## Estructura del Proyecto

```
app/
  src/main/
    java/Dzz/zukebr/cheat/     Capa Java (MainActivity, GLSurfaceView)
    jni/                        Código fuente nativo C++
      main.cpp                  Punto de entrada principal + todos los hooks
      Android.mk                Script de compilación NDK
      Application.mk            Configuración de ABI y plataforma (solo arm64-v8a)
      Variable.h                Todas las variables de activación de funciones
      Hooks.h                   Hooks de funciones del juego
      DMZCore.cpp               Librería del motor principal
      ImGui/                    Librería ImGui + backends Android/OpenGL
      Brand/                    Branding ZukeBR (logos, estilo, menú, assets)
        ZukeBRStyle.h           Paleta de colores + skins de widgets
        ZukeBRMenu.h            Layout del menú, pestañas, toggles de funciones
        ZukeBRTextures.h        Carga de texturas de logo/fondo
        ZukeBRCredits.h         Página de créditos (enlaces, YouTube, redes)
        ZukeBRItems.h           Páginas de editor de objetos (Buzón, Mochila)
        ZukeBRCamera.h          Página de controles de cámara
        ZukeBRKeyboard.h        Teclado dentro del juego
        ZukeBRAssets.S           Assets PNG embebidos (assembly .incbin)
        zuke_br_logo.png        Imagen del logo del menú
        zuke_br_menu_bg.png     Imagen de fondo del menú
        dmz_core_logo.png       Logo de créditos DMZCore
      Languages.h               Strings de traducción multi-idioma
      Themes/Theme.h            Tema de colores ImGui (rojo oscuro)
      Draw/                     ESP y búsqueda de jugadores
      KittyMemory/              Parcheo de memoria
      Substrate/                Motor de hooking Substrate
      And64InlineHook/          Hooking inline ARM64
      AutoUpdate/               Sistema de auto-actualización Il2Cpp
      dobby/                    Hooking Dobby (librerías estáticas precompiladas)
      oxorany/                  Encriptación de strings
      Font/                     Fuentes embebidas (GoogleSans, Roboto, FontAwesome)
    jniLibs/arm64-v8a/          Librerías .so precompiladas (listas para usar)
    res/                        Recursos Android (iconos, layouts, estilos)
    AndroidManifest.xml         Package: Dzz.zukebr.cheat
  build.gradle                  Configuración Gradle de la app
build.gradle                    Configuración Gradle raíz
settings.gradle                 Configuración de Gradle
```

---

## Cómo Compilar con AIDE

### Paso 1: Instalar AIDE + NDK

1. Instala **AIDE Pro** desde el APK incluido: `tools/AIDE_Pro_2.8.7.apk`.
2. Descarga el **NDK arm64 tar.gz** (enlace en Requisitos arriba) e impórtalo en AIDE (Configuración > Build & Run > Ruta del NDK).
3. Clona o descarga este repositorio en el almacenamiento de tu dispositivo.

### Paso 2: Abrir y compilar

1. Abre AIDE y navega hasta la carpeta del proyecto.
2. Abre `build.gradle` para cargar el proyecto.
3. Presiona **Run** (botón de play) para compilar.

AIDE compilará el código nativo mediante `ndk-build` usando `app/src/main/jni/Android.mk`.

> **Optimizaciones de compilación para AIDE:**
> - `OXORANY_DISABLE_OBFUSCATION` — Elimina las ramificaciones pesadas anti-decompilación (los strings permanecen encriptados, la compilación es mucho más rápida)
> - `OXORANY_ROUNDS=8` — Reduce las instanciaciones de templates (~150,000 menos)
> - Optimización `-O1` — Previene cierres por OOM en dispositivos con poca RAM
> - Datos embebidos (fuentes, iconos) compilados por separado en `EmbeddedData.cpp`
> - Assets de marca embebidos mediante `.incbin` (assembly) en lugar de arrays C++ para evitar OOM

### Paso 3: Obtener las librerías compiladas

Después de una compilación exitosa, los archivos `.so` estarán en:
```
app/src/main/jniLibs/arm64-v8a/libZukeBr.so
app/src/main/jniLibs/arm64-v8a/libDMZCore.so
```

### Usar Librerías Precompiladas

Si no quieres compilar, los archivos `.so` precompilados ya están incluidos en:
```
app/src/main/jniLibs/arm64-v8a/libZukeBr.so
app/src/main/jniLibs/arm64-v8a/libDMZCore.so
```
Puedes usarlos directamente para la inyección.

---

## Cómo Obtener el Dump Il2Cpp

El mod menu hookea funciones del juego mediante sus offsets de memoria. Para encontrar estos offsets cuando el juego se actualiza, necesitas hacer un dump de los metadatos Il2Cpp.

1. Ve a [il2cppdumper.com](https://il2cppdumper.com/) (de Perfare).
2. Sube el `libil2cpp.so` del juego (desde `lib/arm64-v8a/`) y `global-metadata.dat` (desde `assets/bin/Data/Managed/`).
3. Descarga el `dump.cs` generado.
4. Busca en `dump.cs` los nombres de clases y métodos que necesites (ej. `PlayerStats`, `TakeDamage`, `get_IsAlive`).
5. Usa los offsets del dump para actualizar los hooks en `Hooks.h`.

> El proyecto incluye un **sistema de auto-actualización** (`AutoUpdate/`) que puede resolver algunos offsets en tiempo de ejecución, pero las nuevas versiones del juego pueden requerir un dump fresco para encontrar offsets modificados.

---

## Cómo Inyectar en el Juego

Toda la inyección se hace en Android usando **MT Manager** para editar el APK del juego, administrar archivos y editar `classes.dex` directamente.

### Paso 1: Preparar el APK del juego

1. Obtén el APK de **Last Day on Earth** de tu dispositivo.
2. Si es un APK dividido (múltiples archivos `.apk`), usa **APKTool M** para **unificarlo** (antisplit) en un solo APK primero.
3. Abre el APK del juego en **MT Manager**.

### Paso 2: Agregar las librerías

Usando MT Manager, agrega ambos archivos `.so` en el APK:

```
lib/arm64-v8a/libZukeBr.so
lib/arm64-v8a/libDMZCore.so
```

> **Importante:** Solo usa `arm64-v8a`. Colocar una librería de 64-bit en una carpeta `armeabi-v7a` hará que el juego crashee.

### Paso 3: Agregar el smali del mod menu

Usando MT Manager, agrega toda la carpeta `smali/Dzz/` del código fuente del mod menu en el `classes.dex` del juego. Esto agrega el paquete `Dzz.zukebr.cheat` (MainActivity, FloatingView, etc.) al juego.

### Paso 4: Inyectar la llamada de inicio en UnityPlayerActivity

Este es el paso clave. El juego usa Unity, así que necesitas engancharte al inicio del reproductor Unity.

1. En **MT Manager**, abre el `classes.dex` del juego con el **Dex Editor**.
2. Navega a: `com/unity3d/player` → encuentra **`UnityPlayerActivity`**
3. Abre `UnityPlayerActivity` y encuentra el método **`onCreate`**.
4. **Agrega esta línea justo después de `.registers`** (al inicio de `onCreate`):
   ```smali
   invoke-static {p0}, LDzz/zukebr/cheat/MainActivity;->Start(Landroid/content/Context;)V
   ```

   `p0` es la instancia de Activity (Context). Esto llama al método `Start()` del mod menu que carga las librerías nativas y lanza el overlay.

**Ejemplo** — tu `onCreate` debería verse así después de la inyección:
```smali
.method public onCreate(Landroid/os/Bundle;)V
    .registers 4

    invoke-static {p0}, LDzz/zukebr/cheat/MainActivity;->Start(Landroid/content/Context;)V

    # ... resto del código original de onCreate ...
```

| Encontrar UnityPlayerActivity | Agregar invoke-static en onCreate |
|:--:|:--:|
| ![Dex Editor](screenshots/dex_editor_classes.jpg) | ![Smali Injection](screenshots/smali_injection.jpg) |

### Paso 5: Recompilar e instalar

1. En MT Manager, **guarda** el APK modificado.
2. MT Manager **firmará** el APK automáticamente.
3. **Instala** en tu dispositivo. Desinstala el juego original primero si las firmas no coinciden.
4. Inicia el juego. El overlay del mod menu aparecerá.

---

## Guía de Personalización

### Cambiar el Logo y las Imágenes de Fondo

El menú usa 3 imágenes PNG embebidas en el `.so` mediante assembly (`.incbin`):

| Imagen | Archivo | Uso |
|--------|---------|-----|
| Logo del menú | `app/src/main/jni/Brand/zuke_br_logo.png` | Logo mostrado en la barra lateral |
| Fondo del menú | `app/src/main/jni/Brand/zuke_br_menu_bg.png` | Fondo detrás del menú |
| Logo de créditos DMZ | `app/src/main/jni/Brand/dmz_core_logo.png` | Banner en la página de créditos |

**Para reemplazarlas:** Simplemente cambia los archivos PNG por tus propias imágenes (mantén los mismos nombres de archivo). Las imágenes se embeben en tiempo de compilación por `Brand/ZukeBRAssets.S` usando `.incbin`, así que solo necesitas recompilar después de reemplazarlas.

Las rutas están definidas en `Android.mk`:
```makefile
LOCAL_CFLAGS += -DZUKE_LOGO_PNG_PATH=\"$(LOCAL_PATH)/Brand/zuke_br_logo.png\"
LOCAL_CFLAGS += -DZUKE_BG_PNG_PATH=\"$(LOCAL_PATH)/Brand/zuke_br_menu_bg.png\"
```

### Cambiar el Nombre de Marca y Texto

El nombre de marca "ZUKE BR" y el texto relacionado aparecen en varios archivos:

| Qué | Dónde |
|-----|-------|
| Marca de agua | `Brand/ZukeBRMenu.h` — busca `"ZUKE BR  /  RED EDITION"` |
| Autor en créditos | `Brand/ZukeBRCredits.h` — `kCreditsAuthor = "DZZHACKS"` |
| Versión en créditos | `Brand/ZukeBRCredits.h` — `kCreditsVersion = "1.0.0"` |
| Enlaces sociales (YouTube, Discord, Telegram, Modsfire) | `Brand/ZukeBRCredits.h` — `kCreditsChannel`, `kCreditsDiscord`, etc. |
| Enlace de soporte | `Brand/ZukeBRCredits.h` — `kZukeBRSupport`, `kZukeBRKoFi` |
| Tag de marca en .rodata (visible en editores hex) | `main.cpp` — array `dmz_brand[]` |
| Nombre de librería | `Android.mk` — `LOCAL_MODULE := ZukeBr` |
| Java loadLibrary | `MainActivity.java` — `System.loadLibrary("ZukeBr")` |

> **Si renombras la librería** (ej. `ZukeBr` -> `MyMenu`), actualiza `LOCAL_MODULE` en `Android.mk`, la llamada `System.loadLibrary()` en `MainActivity.java`, **y** la línea de inyección smali.

### Cambiar la Paleta de Colores

Todo el menú usa un esquema de colores **rojo/negro** definido en `Brand/ZukeBRStyle.h`:

```cpp
// Colores principales de la paleta (arriba de ZukeBRStyle.h)
static constexpr ImU32 kRed       = IM_COL32(244,  34,  43, 255);  // Rojo principal
static constexpr ImU32 kRedLight  = IM_COL32(255,  77,  80, 255);  // Rojo hover/acento
static constexpr ImU32 kText      = IM_COL32(241, 235, 237, 255);  // Color de texto principal
static constexpr ImU32 kMuted     = IM_COL32(155, 145, 150, 255);  // Texto secundario
static constexpr ImU32 kBorder    = IM_COL32(112,  15,  19, 175);  // Color de borde
static constexpr ImU32 kLineSoft  = IM_COL32(112,  15,  19,  88);  // Líneas separadoras
static constexpr ImU32 kTrackOff  = IM_COL32( 45,  35,  39, 245);  // Pista de toggle (apagado)
static constexpr ImU32 kTrack     = IM_COL32( 47,  30,  34, 255);  // Pista del slider
```

**Ejemplo — cambiar a tema azul:**
```cpp
static constexpr ImU32 kRed       = IM_COL32( 34, 120, 244, 255);  // Azul principal
static constexpr ImU32 kRedLight  = IM_COL32( 77, 150, 255, 255);  // Azul hover/acento
static constexpr ImU32 kBorder    = IM_COL32( 15,  50, 112, 175);  // Borde
static constexpr ImU32 kLineSoft  = IM_COL32( 15,  50, 112,  88);  // Separadores
```

**Funciones de color de texto** (también en `ZukeBRStyle.h`):
```cpp
inline ImVec4 ColTitle() { return ImVec4(1.00f, 0.30f, 0.31f, 1.0f); }  // Títulos de sección
inline ImVec4 ColText()  { return ImVec4(0.945f, 0.92f, 0.93f, 1.0f); } // Texto del cuerpo
inline ImVec4 ColMuted() { return ImVec4(0.61f, 0.57f, 0.59f, 1.0f); }  // Texto atenuado
inline ImVec4 ColGood()  { return ImVec4(0.45f, 0.92f, 0.55f, 1.0f); }  // Éxito (verde)
inline ImVec4 ColWarn()  { return ImVec4(1.00f, 0.72f, 0.30f, 1.0f); }  // Advertencia (naranja)
inline ImVec4 ColBad()   { return ImVec4(1.00f, 0.36f, 0.33f, 1.0f); }  // Error (rojo)
```

El **tema base de ImGui** (fondos de ventana, popups) está en `Themes/Theme.h` — `SetDarkRedTheme()`.

Los **colores a nivel de widgets** (botones, toggles, sliders, tarjetas) están en `PushPageStyle()` en `ZukeBRStyle.h` (27 colores ImGui + 12 variables de estilo).

### Cómo Agregar una Nueva Función

1. **Agrega la variable** en `app/src/main/jni/Variable.h`:
   ```cpp
   struct Variable {
       // ... variables existentes ...
       bool MyNewFeature = false;
   };
   ```

2. **Agrega el hook** en `app/src/main/jni/Hooks.h` — encuentra o crea el hook de función que parchea el comportamiento del juego.

3. **Agrega el string de traducción** en `app/src/main/jni/Languages.h`:
   ```cpp
   struct TranslationStrings {
       // ... strings existentes ...
       const char* cb_my_new_feature;
   };
   ```
   Luego agrega el texto traducido para los 7 idiomas en el array `translations[]`.

4. **Agrega el toggle en la UI** en `app/src/main/jni/Brand/ZukeBRMenu.h`:
   ```cpp
   // En DrawPlayer(), DrawSFeatures(), o la función apropiada:
   Feature("##myfeature", TR(cb_my_new_feature), &var.MyNewFeature, true);
   ```

   | Función Draw | Pestaña |
   |-------------|---------|
   | `DrawPlayer()` | Trucos de jugador (modo dios, velocidad...) |
   | `DrawSFeatures()` | Trucos de juego y construcción (skins, fabricación...) |
   | `DrawSettings()` | Configuración del menú |

5. **Recompila** en AIDE.

### Cómo Eliminar una Función

1. Elimina (o comenta) la línea `Feature("##...", ...)` de `ZukeBRMenu.h`.
2. Opcionalmente elimina la variable de `Variable.h`, el hook de `Hooks.h`, y la traducción de `Languages.h`.
3. Recompila en AIDE.

### Cómo Agregar un Nuevo Idioma

1. Agrega una nueva entrada al enum `Language` en `Languages.h`:
   ```cpp
   enum Language {
       // ...
       LANG_FR,
       LANG_DE,        // <-- nuevo
       LANG_COUNT
   };
   ```

2. Agrega el nombre del idioma a `languageOptions[]`:
   ```cpp
   "  Deutsch"     // <-- nueva entrada
   ```

3. Agrega un bloque de traducción completo en el array `translations[]`.

### Cómo Agregar una Nueva Pestaña al Menú

El menú tiene 5 pestañas en `Brand/ZukeBRMenu.h`:

| Pestaña | Enum | Función Draw |
|---------|------|-------------|
| Player | `TAB_PLAYER` | `DrawPlayer()` |
| Camera | `TAB_CAMERA` | `DrawCamera()` |
| Game Manager | `TAB_GM` | `DrawGameManager()` |
| Special Features | `TAB_SFEAT` | `DrawSFeatures()` |
| Settings | `TAB_SETTINGS` | `DrawSettings()` |

Para agregar una nueva pestaña:
1. Agrega un nuevo valor enum `TAB_`.
2. Agrega su icono y etiqueta en la sección de la barra lateral de `ZukeBRMenu.h`.
3. Crea una función `DrawMyTab()`.
4. Agrega el `case` en el `switch` principal.

---

## Configuración de Compilación

| Configuración | Valor |
|---------------|-------|
| `compileSdkVersion` | 30 |
| `minSdkVersion` | 19 |
| `targetSdkVersion` | 28 |
| ABI | `arm64-v8a` (solo 64-bit) |
| C++ Standard | C++17 |
| STL | `c++_static` |
| Hooking | Dobby (estático) + Substrate + And64InlineHook |
| Optimización | `-O1` (compatible con AIDE) |

---

## Créditos

- [ImGui](https://github.com/ocornut/imgui) - GUI de modo inmediato
- [Dobby](https://github.com/jmpews/Dobby) - Framework de hooking ligero
- [KittyMemory](https://github.com/MJx0/KittyMemory) - Parcheo de memoria
- [And64InlineHook](https://github.com/AeonLucid/And64InlineHook) - Hook inline ARM64
- [LGLTeam Mod Menu](https://github.com/LGLTeam/Android-Mod-Menu) - Plantilla base
- [Oxorany](https://github.com/llxiaoyuan/oxorany) - Encriptación de strings
- [Il2CppDumper](https://github.com/Perfare/Il2CppDumper) de Perfare - Extractor de metadatos Il2Cpp
- **D-M-Z.store / DZZHACKS** - Branding ZukeBR e integración DMZCore

## Licencia

Este proyecto está licenciado bajo la [GNU General Public License v3.0](LICENSE).
