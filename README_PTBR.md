🌐 **Language / Langue / Idioma:**
[English](README.md) | [Portugues (BR)](README_PTBR.md) | [Italiano](README_IT.md) | [Espanol](README_ES.md) | [Russkiy](README_RU.md) | [Indonesia](README_ID.md) | [Francais](README_FR.md)

# Last Day on Earth - Mod Menu (ZukeBR / DMZCore)

Menu mod Android para **Last Day on Earth: Survival** construido com [ImGui](https://github.com/ocornut/imgui). Possui um overlay completo no jogo com cheats, editores e ferramentas.

## Funcionalidades

- Overlay baseado em ImGui (OpenGL ES 3.0)
- Duas bibliotecas nativas: `libZukeBr.so` (menu + hooks) e `libDMZCore.so` (motor principal)
- Hooking Il2Cpp com suporte a atualizacao automatica
- Patching Dobby + Substrate + KittyMemory
- Criptografia de strings via Oxorany
- Icones de pets, icones de itens e recursos embutidos
- Diagnostico de save, rastreamento de carregamento e ferramentas de backup

### Lista de funcionalidades de cheat

**Jogador**
| Funcionalidade | Variable | File |
|----------------|----------|------|
| Modo Deus (Imortal) | `var.GodMode` | `Variable.h:78` |
| Matar com um golpe | `var.OneHit` | `Variable.h:64` |
| Durabilidade ilimitada | `var.DurabilityMax` | `Variable.h:67` |
| Detectar inimigos ao longe | `var.DetectEnemy` | `Variable.h:66` |
| Uso infinito de itens | `var.FoodDontLose` | `Variable.h:55` |
| Coleta rapida | `var.FastGather` | `Variable.h:90` |
| Corrida rapida no mapa | `var.FastRunMap` | `Variable.h:68` |
| Abrir bau instantaneamente | `var.FastLoot` | `Variable.h:65` |
| Velocidade do jogador (slider) | `var.Speed` | `Variable.h:109` |

**Jogo**
| Funcionalidade | Variable | File |
|----------------|----------|------|
| Desbloquear skins de jogador | `var.UnlockSkins` | `Variable.h:48` |
| Desbloquear skins de moto | `var.UnlockBikeSkins` | `Variable.h:49` |
| Desbloquear skins de ATV | `var.UnlockAtvSkins` | `Variable.h:50` |
| Desbloquear Survivor Pass | `var.ThereIsAnyPremium` | `Variable.h:53` |
| Desbloquear Battlepass | `var.UnlockPremium` | `Variable.h:51` |
| Nivel maximo Battlepass | `var.IsPremiumLvl` | `Variable.h:52` |
| Sem codigo de bunker | `var.NoBunkerCode` | `Variable.h:88` |

**Construcao e artesanato**
| Funcionalidade | Variable | File |
|----------------|----------|------|
| Artesanato gratis | `var.NoRequerLVL` | `Variable.h:59` |
| Construcao gratis | `var.FreeBuild` | `Variable.h:97` |
| Finalizar construcoes | `var.FinalizeBuild` | `Variable.h:70` |
| Construcao sem limite | `var.NoLimitBuild` | `Variable.h:82` |
| Construir em qualquer lugar | `var.BuildEverywhere` | `Variable.h:85` |
| Bancada rapida | `var.FastWorkBench2` | `Variable.h:57` |
| Remover construcao | `var.RemoveBuild` | `Variable.h:83` |
| Desbloquear plantas | `var.UnlockBlueprint` | `Variable.h:84` |

**Game Manager** (sub-paginas)
- Controlador de tarefas (completar/resetar missoes)
- Editor de caixa de entrada (adicionar/remover/modificar itens, modo x999)
- Gerenciador de mochila (edicao de inventario)
- Editor de pets (habilidades de cachorro, canil, crescimento)
- Editor de mercenarios
- Editor de pontos de evento
- Diagnostico de save

## Idiomas suportados

O menu suporta **7 idiomas**, selecionaveis no jogo:

| # | Idioma | Code |
|---|--------|------|
| 0 | Portugues (BR) | `LANG_PTBR` |
| 1 | English | `LANG_EN` |
| 2 | Italiano | `LANG_IT` |
| 3 | Espanol | `LANG_ES` |
| 4 | Russkiy | `LANG_RU` |
| 5 | Indonesia | `LANG_ID` |
| 6 | Francais | `LANG_FR` |

---

## Capturas de tela

| Boas-vindas e idioma | Configuracoes |
|:--:|:--:|
| ![Boas-vindas](screenshots/welcome_language.jpg) | ![Configuracoes](screenshots/settings.jpg) |

| Jogador | Camera |
|:--:|:--:|
| ![Jogador](screenshots/player.jpg) | ![Camera](screenshots/camera.jpg) |

| S+ Features (Jogo e construcao) | Game Manager — Tarefas |
|:--:|:--:|
| ![Features](screenshots/features.jpg) | ![Tarefas](screenshots/game_manager_tasks.jpg) |

| Game Manager — Pets | Creditos |
|:--:|:--:|
| ![Pets](screenshots/game_manager_pets.jpg) | ![Creditos](screenshots/credits.jpg) |

---

## Requisitos

Tudo e feito no Android, sem necessidade de PC.

- **AIDE Pro 2.8.7** — IDE Android para compilar o projeto → incluso: [`tools/AIDE_Pro_2.8.7.apk`](tools/AIDE_Pro_2.8.7.apk)
- **NDK arm64 para AIDE** — Necessario para compilar codigo nativo C++ (64-bit) → Link de download em breve (386 MB, muito grande para o GitHub)
- [MT Manager](https://mt2.cn/) — Gerenciador de arquivos e editor de APK. Usado para editar `classes.dex` (injecao smali), gerenciar e adicionar arquivos fonte, copiar bibliotecas `.so` para o APK e assinar o APK final
- [APKTool M](https://maximoff.su/apktool) — Para decompilar, antisplit e recompilar o APK do jogo
- [Il2CppDumper](https://il2cppdumper.com/) por Perfare — Para fazer dump dos metadados Il2Cpp do jogo (`dump.cs`). Fornece nomes de classes, offsets de metodos e layouts de campos necessarios para escrever os hooks

> **Nota:** Seu dispositivo deve suportar ARM64 (64-bit). O projeto compila apenas em `arm64-v8a`.
> Existem muitos tutoriais de configuracao do AIDE no YouTube. Aqui esta um: [Tutorial AIDE CMods](https://youtu.be/VYvKEFHSgkg)

---

## Estrutura do projeto

```
app/
  src/main/
    java/Dzz/zukebr/cheat/     Camada Java (MainActivity, GLSurfaceView)
    jni/                        Fontes C++ nativas
      main.cpp                  Ponto de entrada principal + todos os hooks
      Android.mk                Script de compilacao NDK
      Application.mk            Configuracao de ABI e plataforma (apenas arm64-v8a)
      Variable.h                Todas as variaveis de funcionalidades
      Hooks.h                   Hooks de funcoes do jogo
      DMZCore.cpp               Biblioteca do motor principal
      ImGui/                    Biblioteca ImGui + backends Android/OpenGL
      Brand/                    Branding ZukeBR (logos, estilo, menu, recursos)
        ZukeBRStyle.h           Paleta de cores + skins de widgets
        ZukeBRMenu.h            Layout do menu, abas, toggles de funcionalidades
        ZukeBRTextures.h        Carregamento de texturas logo/fundo
        ZukeBRCredits.h         Pagina de creditos (links, YouTube, redes sociais)
        ZukeBRItems.h           Paginas de edicao de itens (Caixa de entrada, Mochila)
        ZukeBRCamera.h          Pagina de controles de camera
        ZukeBRKeyboard.h        Teclado no jogo
        ZukeBRAssets.S           Recursos PNG embutidos (assembly .incbin)
        zuke_br_logo.png        Imagem do logo do menu
        zuke_br_menu_bg.png     Imagem de fundo do menu
        dmz_core_logo.png       Logo de creditos DMZCore
      Languages.h               Strings de traducao multilinguagem
      Themes/Theme.h            Tema de cores ImGui (vermelho escuro)
      Draw/                     ESP e busca de jogadores
      KittyMemory/              Patching de memoria
      Substrate/                Motor de hooking Substrate
      And64InlineHook/          Hooking inline ARM64
      AutoUpdate/               Sistema de atualizacao automatica Il2Cpp
      dobby/                    Hooking Dobby (bibliotecas estaticas pre-compiladas)
      oxorany/                  Criptografia de strings
      Font/                     Fontes embutidas (GoogleSans, Roboto, FontAwesome)
    jniLibs/arm64-v8a/          Bibliotecas .so pre-compiladas (prontas para uso)
    res/                        Recursos Android (icones, layouts, estilos)
    AndroidManifest.xml         Package: Dzz.zukebr.cheat
  build.gradle                  Configuracao Gradle do aplicativo
build.gradle                    Configuracao Gradle raiz
settings.gradle                 Configuracoes Gradle
```

---

## Como compilar com AIDE

### Passo 1: Instalar AIDE + NDK

1. Instale o **AIDE Pro** a partir do APK incluso: `tools/AIDE_Pro_2.8.7.apk`.
2. Baixe o **NDK arm64 tar.gz** (link nos Requisitos acima) e importe-o no AIDE (Configuracoes > Build & Run > Caminho do NDK).
3. Clone ou baixe este repositorio para o armazenamento do seu dispositivo.

### Passo 2: Abrir e compilar

1. Abra o AIDE e navegue ate a pasta do projeto.
2. Abra `build.gradle` para carregar o projeto.
3. Pressione **Run** (botao play) para compilar.

O AIDE compilara o codigo nativo via `ndk-build` usando `app/src/main/jni/Android.mk`.

> **Otimizacoes de compilacao para AIDE:**
> - `OXORANY_DISABLE_OBFUSCATION` — Remove os branchings pesados de anti-decompilacao (as strings continuam criptografadas, a compilacao fica muito mais rapida)
> - `OXORANY_ROUNDS=8` — Reduz instanciacoes de templates (~150.000 a menos)
> - Otimizacao `-O1` — Previne kills por OOM em dispositivos com pouca RAM
> - Dados embutidos (fontes, icones) compilados separadamente em `EmbeddedData.cpp`
> - Recursos de marca embutidos via `.incbin` (assembly) em vez de arrays C++ para evitar OOM

### Passo 3: Obter as bibliotecas compiladas

Apos uma compilacao bem-sucedida, os arquivos `.so` estao em:
```
app/src/main/jniLibs/arm64-v8a/libZukeBr.so
app/src/main/jniLibs/arm64-v8a/libDMZCore.so
```

### Usando bibliotecas pre-compiladas

Se voce nao quiser compilar, os arquivos `.so` pre-compilados ja estao inclusos em:
```
app/src/main/jniLibs/arm64-v8a/libZukeBr.so
app/src/main/jniLibs/arm64-v8a/libDMZCore.so
```
Voce pode usa-los diretamente para injecao.

---

## Como obter o dump Il2Cpp

O mod menu faz hook nas funcoes do jogo pelos seus offsets de memoria. Para encontrar esses offsets quando o jogo atualiza, voce precisa fazer o dump dos metadados Il2Cpp.

1. Acesse [il2cppdumper.com](https://il2cppdumper.com/) (por Perfare).
2. Faca upload do `libil2cpp.so` do jogo (de `lib/arm64-v8a/`) e `global-metadata.dat` (de `assets/bin/Data/Managed/`).
3. Baixe o `dump.cs` gerado.
4. Procure no `dump.cs` os nomes de classes e metodos que voce precisa (ex: `PlayerStats`, `TakeDamage`, `get_IsAlive`).
5. Use os offsets do dump para atualizar os hooks em `Hooks.h`.

> O projeto inclui um **sistema de atualizacao automatica** (`AutoUpdate/`) que pode resolver alguns offsets em tempo de execucao, mas novas versoes do jogo podem exigir um novo dump para encontrar offsets alterados.

---

## Como injetar no jogo

Toda a injecao e feita no Android usando o **MT Manager** para editar o APK do jogo, gerenciar arquivos e editar `classes.dex` diretamente.

### Passo 1: Preparar o APK do jogo

1. Obtenha o APK do **Last Day on Earth** do seu dispositivo.
2. Se for um APK dividido (varios arquivos `.apk`), use o **APKTool M** para fazer o **antisplit** em um unico APK primeiro.
3. Abra o APK do jogo no **MT Manager**.

### Passo 2: Adicionar as bibliotecas

Usando o MT Manager, adicione os dois arquivos `.so` ao APK:

```
lib/arm64-v8a/libZukeBr.so
lib/arm64-v8a/libDMZCore.so
```

> **Importante:** Use apenas `arm64-v8a`. Colocar uma biblioteca 64-bit em uma pasta `armeabi-v7a` vai crashar o jogo.

### Passo 3: Adicionar o smali do mod menu

Usando o MT Manager, adicione a pasta inteira `smali/Dzz/` da fonte do mod menu ao `classes.dex` do jogo. Isso adiciona o pacote `Dzz.zukebr.cheat` (MainActivity, FloatingView, etc.) ao jogo.

### Passo 4: Injetar a chamada de inicio no UnityPlayerActivity

Este e o passo chave. O jogo usa Unity, entao voce precisa fazer hook na inicializacao do player Unity.

1. No **MT Manager**, abra o `classes.dex` do jogo com o **Editor Dex**.
2. Navegue ate: `com/unity3d/player` → encontre **`UnityPlayerActivity`**
3. Abra `UnityPlayerActivity` e encontre o metodo **`onCreate`**.
4. **Adicione esta linha logo apos `.registers`** (bem no inicio do `onCreate`):
   ```smali
   invoke-static {p0}, LDzz/zukebr/cheat/MainActivity;->Start(Landroid/content/Context;)V
   ```

   `p0` e a instancia da Activity (Context). Isso chama o metodo `Start()` do mod menu que carrega as bibliotecas nativas e lanca o overlay.

**Exemplo** — seu `onCreate` deve ficar assim apos a injecao:
```smali
.method public onCreate(Landroid/os/Bundle;)V
    .registers 4

    invoke-static {p0}, LDzz/zukebr/cheat/MainActivity;->Start(Landroid/content/Context;)V

    # ... resto do codigo onCreate original ...
```

| Encontrar UnityPlayerActivity | Adicionar invoke-static no onCreate |
|:--:|:--:|
| ![Editor Dex](screenshots/dex_editor_classes.jpg) | ![Injecao Smali](screenshots/smali_injection.jpg) |

### Passo 5: Recompilar e instalar

1. No MT Manager, **salve** o APK modificado.
2. O MT Manager **assinara** o APK automaticamente.
3. **Instale** no seu dispositivo. Desinstale o jogo original primeiro se as assinaturas nao corresponderem.
4. Inicie o jogo. O overlay do mod menu aparecera.

---

## Guia de personalizacao

### Alterar o logo e as imagens de fundo

O menu usa 3 imagens PNG embutidas no `.so` via assembly (`.incbin`):

| Imagem | File | Uso |
|--------|------|-----|
| Logo do menu | `app/src/main/jni/Brand/zuke_br_logo.png` | Logo exibido na barra lateral |
| Fundo do menu | `app/src/main/jni/Brand/zuke_br_menu_bg.png` | Fundo atras do menu |
| Logo creditos DMZ | `app/src/main/jni/Brand/dmz_core_logo.png` | Banner na pagina de Creditos |

**Para substitui-los:** Simplesmente troque os arquivos PNG pelas suas proprias imagens (mantenha os mesmos nomes de arquivo). As imagens sao embutidas na compilacao por `Brand/ZukeBRAssets.S` via `.incbin`, entao voce so precisa recompilar apos a troca.

Os caminhos sao definidos em `Android.mk`:
```makefile
LOCAL_CFLAGS += -DZUKE_LOGO_PNG_PATH=\"$(LOCAL_PATH)/Brand/zuke_br_logo.png\"
LOCAL_CFLAGS += -DZUKE_BG_PNG_PATH=\"$(LOCAL_PATH)/Brand/zuke_br_menu_bg.png\"
```

### Alterar o nome da marca e o texto

O nome da marca "ZUKE BR" e o texto relacionado aparecem em varios arquivos:

| O que | Onde |
|-------|------|
| Marca d'agua | `Brand/ZukeBRMenu.h` — procure por `"ZUKE BR  /  RED EDITION"` |
| Autor dos creditos | `Brand/ZukeBRCredits.h` — `kCreditsAuthor = "DZZHACKS"` |
| Versao dos creditos | `Brand/ZukeBRCredits.h` — `kCreditsVersion = "1.0.0"` |
| Links sociais (YouTube, Discord, Telegram, Modsfire) | `Brand/ZukeBRCredits.h` — `kCreditsChannel`, `kCreditsDiscord`, etc. |
| Link de suporte | `Brand/ZukeBRCredits.h` — `kZukeBRSupport`, `kZukeBRKoFi` |
| Tag de marca .rodata (visivel em editores hex) | `main.cpp` — array `dmz_brand[]` |
| Nome da biblioteca | `Android.mk` — `LOCAL_MODULE := ZukeBr` |
| Java loadLibrary | `MainActivity.java` — `System.loadLibrary("ZukeBr")` |

> **Se voce renomear a biblioteca** (ex: `ZukeBr` -> `MeuMenu`), atualize `LOCAL_MODULE` em `Android.mk`, a chamada `System.loadLibrary()` em `MainActivity.java`, **e** a linha de injecao smali.

### Alterar a paleta de cores

Todo o menu usa um esquema de cores **vermelho/preto** definido em `Brand/ZukeBRStyle.h`:

```cpp
// Cores principais da paleta (topo de ZukeBRStyle.h)
static constexpr ImU32 kRed       = IM_COL32(244,  34,  43, 255);  // Vermelho principal
static constexpr ImU32 kRedLight  = IM_COL32(255,  77,  80, 255);  // Vermelho de hover/destaque
static constexpr ImU32 kText      = IM_COL32(241, 235, 237, 255);  // Cor do texto principal
static constexpr ImU32 kMuted     = IM_COL32(155, 145, 150, 255);  // Texto secundario
static constexpr ImU32 kBorder    = IM_COL32(112,  15,  19, 175);  // Cor da borda
static constexpr ImU32 kLineSoft  = IM_COL32(112,  15,  19,  88);  // Linhas separadoras
static constexpr ImU32 kTrackOff  = IM_COL32( 45,  35,  39, 245);  // Trilha do toggle (desativado)
static constexpr ImU32 kTrack     = IM_COL32( 47,  30,  34, 255);  // Trilha do slider
```

**Exemplo — mudar para tema azul:**
```cpp
static constexpr ImU32 kRed       = IM_COL32( 34, 120, 244, 255);  // Azul principal
static constexpr ImU32 kRedLight  = IM_COL32( 77, 150, 255, 255);  // Azul de hover/destaque
static constexpr ImU32 kBorder    = IM_COL32( 15,  50, 112, 175);  // Borda
static constexpr ImU32 kLineSoft  = IM_COL32( 15,  50, 112,  88);  // Separadores
```

**Funcoes de cor do texto** (tambem em `ZukeBRStyle.h`):
```cpp
inline ImVec4 ColTitle() { return ImVec4(1.00f, 0.30f, 0.31f, 1.0f); }  // Titulos de secao
inline ImVec4 ColText()  { return ImVec4(0.945f, 0.92f, 0.93f, 1.0f); } // Texto principal
inline ImVec4 ColMuted() { return ImVec4(0.61f, 0.57f, 0.59f, 1.0f); }  // Texto esmaecido
inline ImVec4 ColGood()  { return ImVec4(0.45f, 0.92f, 0.55f, 1.0f); }  // Sucesso (verde)
inline ImVec4 ColWarn()  { return ImVec4(1.00f, 0.72f, 0.30f, 1.0f); }  // Aviso (laranja)
inline ImVec4 ColBad()   { return ImVec4(1.00f, 0.36f, 0.33f, 1.0f); }  // Erro (vermelho)
```

O **tema base ImGui** (fundos de janela, popups) esta em `Themes/Theme.h` — `SetDarkRedTheme()`.

As **cores a nivel de widgets** (botoes, toggles, sliders, cards) estao em `PushPageStyle()` em `ZukeBRStyle.h` (27 cores ImGui + 12 variaveis de estilo).

### Como adicionar uma nova funcionalidade

1. **Adicione a variavel** em `app/src/main/jni/Variable.h`:
   ```cpp
   struct Variable {
       // ... variaveis existentes ...
       bool MyNewFeature = false;
   };
   ```

2. **Adicione o hook** em `app/src/main/jni/Hooks.h` — encontre ou crie o hook de funcao que modifica o comportamento do jogo.

3. **Adicione a string de traducao** em `app/src/main/jni/Languages.h`:
   ```cpp
   struct TranslationStrings {
       // ... strings existentes ...
       const char* cb_my_new_feature;
   };
   ```
   Em seguida, adicione o texto traduzido para os 7 idiomas no array `translations[]`.

4. **Adicione o toggle na interface** em `app/src/main/jni/Brand/ZukeBRMenu.h`:
   ```cpp
   // Em DrawPlayer(), DrawSFeatures(), ou na funcao apropriada:
   Feature("##myfeature", TR(cb_my_new_feature), &var.MyNewFeature, true);
   ```

   | Funcao Draw | Aba |
   |-------------|-----|
   | `DrawPlayer()` | Cheats de jogador (modo deus, velocidade...) |
   | `DrawSFeatures()` | Cheats de jogo e construcao (skins, artesanato...) |
   | `DrawSettings()` | Configuracoes do menu |

5. **Recompile** no AIDE.

### Como remover uma funcionalidade

1. Remova (ou comente) a linha `Feature("##...", ...)` em `ZukeBRMenu.h`.
2. Opcionalmente, remova a variavel de `Variable.h`, o hook de `Hooks.h` e a traducao de `Languages.h`.
3. Recompile no AIDE.

### Como adicionar um novo idioma

1. Adicione uma nova entrada no enum `Language` em `Languages.h`:
   ```cpp
   enum Language {
       // ...
       LANG_FR,
       LANG_DE,        // <-- novo
       LANG_COUNT
   };
   ```

2. Adicione o nome do idioma em `languageOptions[]`:
   ```cpp
   "  Deutsch"     // <-- nova entrada
   ```

3. Adicione um bloco completo de traducao no array `translations[]`.

### Como adicionar uma nova aba no menu

O menu tem 5 abas em `Brand/ZukeBRMenu.h`:

| Aba | Enum | Funcao Draw |
|-----|------|-------------|
| Player | `TAB_PLAYER` | `DrawPlayer()` |
| Camera | `TAB_CAMERA` | `DrawCamera()` |
| Game Manager | `TAB_GM` | `DrawGameManager()` |
| Special Features | `TAB_SFEAT` | `DrawSFeatures()` |
| Settings | `TAB_SETTINGS` | `DrawSettings()` |

Para adicionar uma nova aba:
1. Adicione um novo valor de enum `TAB_`.
2. Adicione seu icone e label na secao da barra lateral em `ZukeBRMenu.h`.
3. Crie uma funcao `DrawMyTab()`.
4. Adicione o `case` no `switch` principal.

---

## Configuracao de compilacao

| Configuracao | Valor |
|--------------|-------|
| `compileSdkVersion` | 30 |
| `minSdkVersion` | 19 |
| `targetSdkVersion` | 28 |
| ABI | `arm64-v8a` (apenas 64-bit) |
| Padrao C++ | C++17 |
| STL | `c++_static` |
| Hooking | Dobby (estatico) + Substrate + And64InlineHook |
| Otimizacao | `-O1` (compativel com AIDE) |

---

## Creditos

- [ImGui](https://github.com/ocornut/imgui) - Interface grafica em modo imediato
- [Dobby](https://github.com/jmpews/Dobby) - Framework de hooking leve
- [KittyMemory](https://github.com/MJx0/KittyMemory) - Patching de memoria
- [And64InlineHook](https://github.com/AeonLucid/And64InlineHook) - Hook inline ARM64
- [LGLTeam Mod Menu](https://github.com/LGLTeam/Android-Mod-Menu) - Template base
- [Oxorany](https://github.com/llxiaoyuan/oxorany) - Criptografia de strings
- [Il2CppDumper](https://github.com/Perfare/Il2CppDumper) por Perfare - Dumper de metadados Il2Cpp
- **D-M-Z.store / DZZHACKS** - Branding ZukeBR e integracao DMZCore

## Licenca

Este projeto esta licenciado sob a [GNU General Public License v3.0](LICENSE).
