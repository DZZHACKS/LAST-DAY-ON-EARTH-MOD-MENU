🌐 **Language / Langue / Idioma:**
[English](README.md) | [Portugues (BR)](README_PTBR.md) | [Italiano](README_IT.md) | [Espanol](README_ES.md) | [Russkiy](README_RU.md) | [Indonesia](README_ID.md) | [Francais](README_FR.md)

# Last Day on Earth - Мод Меню (ZukeBR / DMZCore)

Мод меню для Android к игре **Last Day on Earth: Survival**, построенное на [ImGui](https://github.com/ocornut/imgui). Полноценный внутриигровой оверлей с читами, редакторами и инструментами.

## Возможности

- Оверлей на базе ImGui (OpenGL ES 3.0)
- Две нативные библиотеки: `libZukeBr.so` (меню + хуки) и `libDMZCore.so` (ядро)
- Перехват Il2Cpp с поддержкой автообновления
- Патчинг через Dobby + Substrate + KittyMemory
- Шифрование строк через Oxorany
- Иконки питомцев, предметов и встроенные ассеты
- Диагностика сохранений, трассировка загрузки и инструменты резервного копирования

### Список читов

**Игрок**
| Функция | Variable | File |
|---------|----------|------|
| Режим Бога (Бессмертие) | `var.GodMode` | `Variable.h:78` |
| Убийство с одного удара | `var.OneHit` | `Variable.h:64` |
| Бесконечная прочность | `var.DurabilityMax` | `Variable.h:67` |
| Обнаружение врагов издалека | `var.DetectEnemy` | `Variable.h:66` |
| Бесконечное использование предметов | `var.FoodDontLose` | `Variable.h:55` |
| Быстрый сбор ресурсов | `var.FastGather` | `Variable.h:90` |
| Быстрый бег по карте | `var.FastRunMap` | `Variable.h:68` |
| Мгновенное открытие сундуков | `var.FastLoot` | `Variable.h:65` |
| Скорость игрока (ползунок) | `var.Speed` | `Variable.h:109` |

**Игра**
| Функция | Variable | File |
|---------|----------|------|
| Разблокировка скинов игрока | `var.UnlockSkins` | `Variable.h:48` |
| Разблокировка скинов мотоцикла | `var.UnlockBikeSkins` | `Variable.h:49` |
| Разблокировка скинов квадроцикла | `var.UnlockAtvSkins` | `Variable.h:50` |
| Разблокировка Пропуска Выжившего | `var.ThereIsAnyPremium` | `Variable.h:53` |
| Разблокировка Боевого Пропуска | `var.UnlockPremium` | `Variable.h:51` |
| Макс. уровень Боевого Пропуска | `var.IsPremiumLvl` | `Variable.h:52` |
| Без кода бункера | `var.NoBunkerCode` | `Variable.h:88` |

**Строительство и крафт**
| Функция | Variable | File |
|---------|----------|------|
| Бесплатный крафт | `var.NoRequerLVL` | `Variable.h:59` |
| Бесплатное строительство | `var.FreeBuild` | `Variable.h:97` |
| Мгновенное завершение построек | `var.FinalizeBuild` | `Variable.h:70` |
| Без лимита строительства | `var.NoLimitBuild` | `Variable.h:82` |
| Строить везде | `var.BuildEverywhere` | `Variable.h:85` |
| Быстрый верстак | `var.FastWorkBench2` | `Variable.h:57` |
| Удаление построек | `var.RemoveBuild` | `Variable.h:83` |
| Разблокировка чертежей | `var.UnlockBlueprint` | `Variable.h:84` |

**Game Manager** (подстраницы)
- Управление заданиями (выполнение/сброс квестов)
- Редактор входящих (добавление/удаление/изменение предметов, режим x999)
- Управление рюкзаком (редактирование инвентаря)
- Редактор питомцев (навыки собак, вольер, рост)
- Редактор наёмников
- Редактор очков событий
- Диагностика сохранений

## Поддерживаемые языки

Меню поддерживает **7 языков**, переключаемых в игре:

| # | Язык | Код |
|---|------|-----|
| 0 | Portugues (BR) | `LANG_PTBR` |
| 1 | English | `LANG_EN` |
| 2 | Italiano | `LANG_IT` |
| 3 | Espanol | `LANG_ES` |
| 4 | Russkiy | `LANG_RU` |
| 5 | Indonesia | `LANG_ID` |
| 6 | Francais | `LANG_FR` |

---

## Скриншоты

| Приветствие и выбор языка | Настройки |
|:--:|:--:|
| ![Welcome](screenshots/welcome_language.jpg) | ![Settings](screenshots/settings.jpg) |

| Игрок | Камера |
|:--:|:--:|
| ![Player](screenshots/player.jpg) | ![Camera](screenshots/camera.jpg) |

| S+ Функции (Игра и Строительство) | Game Manager — Задания |
|:--:|:--:|
| ![Features](screenshots/features.jpg) | ![Tasks](screenshots/game_manager_tasks.jpg) |

| Game Manager — Питомцы | Авторы |
|:--:|:--:|
| ![Pets](screenshots/game_manager_pets.jpg) | ![Credits](screenshots/credits.jpg) |

---

## Требования

Всё делается на Android, компьютер не нужен.

- **AIDE Pro 2.8.7** — Android IDE для компиляции проекта → включён: [`tools/AIDE_Pro_2.8.7.apk`](tools/AIDE_Pro_2.8.7.apk)
- **NDK arm64 для AIDE** — Необходим для компиляции нативного C++ кода (64-бит) → Ссылка скоро появится (386 МБ, слишком большой для GitHub)
- [MT Manager](https://mt2.cn/) — Файловый менеджер и редактор APK. Используется для редактирования `classes.dex` (инъекция smali), управления исходными файлами, копирования библиотек `.so` в APK и подписания финального APK
- [APKTool M](https://maximoff.su/apktool) — Для декомпиляции, объединения split-APK и перекомпиляции игрового APK
- [Il2CppDumper](https://il2cppdumper.com/) от Perfare — Для дампа метаданных Il2Cpp из игры (`dump.cs`). Предоставляет имена классов, смещения методов и структуру полей, необходимые для написания хуков

> **Примечание:** Ваше устройство должно поддерживать ARM64 (64-бит). Проект собирается только под `arm64-v8a`.
> На YouTube есть множество руководств по настройке AIDE. Вот одно из них: [AIDE CMods tutorial](https://youtu.be/VYvKEFHSgkg)

---

## Структура проекта

```
app/
  src/main/
    java/Dzz/zukebr/cheat/     Java-слой (MainActivity, GLSurfaceView)
    jni/                        Нативные исходники C++
      main.cpp                  Главная точка входа + все хуки
      Android.mk                Скрипт сборки NDK
      Application.mk            Настройки ABI и платформы (только arm64-v8a)
      Variable.h                Все переменные переключателей функций
      Hooks.h                   Хуки игровых функций
      DMZCore.cpp               Библиотека ядра
      ImGui/                    Библиотека ImGui + бэкенды Android/OpenGL
      Brand/                    Брендинг ZukeBR (логотипы, стиль, меню, ассеты)
        ZukeBRStyle.h           Цветовая палитра + скины виджетов
        ZukeBRMenu.h            Компоновка меню, вкладки, переключатели функций
        ZukeBRTextures.h        Загрузка текстур логотипа/фона
        ZukeBRCredits.h         Страница авторов (ссылки, YouTube, соцсети)
        ZukeBRItems.h           Страницы редактора предметов (Входящие, Рюкзак)
        ZukeBRCamera.h          Страница управления камерой
        ZukeBRKeyboard.h        Внутриигровая клавиатура
        ZukeBRAssets.S           Встроенные PNG-ассеты (ассемблер .incbin)
        zuke_br_logo.png        Логотип меню
        zuke_br_menu_bg.png     Фон меню
        dmz_core_logo.png       Логотип DMZCore для страницы авторов
      Languages.h               Мультиязычные строки перевода
      Themes/Theme.h            Цветовая тема ImGui (тёмно-красная)
      Draw/                     ESP и поиск игроков
      KittyMemory/              Патчинг памяти
      Substrate/                Движок перехвата Substrate
      And64InlineHook/          Инлайн-перехват ARM64
      AutoUpdate/               Система автообновления Il2Cpp
      dobby/                    Перехват Dobby (предсобранные статические библиотеки)
      oxorany/                  Шифрование строк
      Font/                     Встроенные шрифты (GoogleSans, Roboto, FontAwesome)
    jniLibs/arm64-v8a/          Предсобранные библиотеки .so (готовы к использованию)
    res/                        Ресурсы Android (иконки, макеты, стили)
    AndroidManifest.xml         Пакет: Dzz.zukebr.cheat
  build.gradle                  Gradle-конфиг уровня приложения
build.gradle                    Корневой Gradle-конфиг
settings.gradle                 Настройки Gradle
```

---

## Сборка в AIDE

### Шаг 1: Установка AIDE + NDK

1. Установите **AIDE Pro** из включённого APK: `tools/AIDE_Pro_2.8.7.apk`.
2. Скачайте **NDK arm64 tar.gz** (ссылка в разделе Требования выше) и импортируйте его в AIDE (Настройки > Сборка и запуск > Путь к NDK).
3. Клонируйте или скачайте этот репозиторий на устройство.

### Шаг 2: Открытие и сборка

1. Откройте AIDE и перейдите в папку проекта.
2. Откройте `build.gradle` для загрузки проекта.
3. Нажмите **Запуск** (кнопка «Play») для сборки.

AIDE скомпилирует нативный код через `ndk-build`, используя `app/src/main/jni/Android.mk`.

> **Оптимизации сборки для AIDE:**
> - `OXORANY_DISABLE_OBFUSCATION` — Убирает тяжёлое ветвление антидекомпиляции (строки остаются зашифрованными, сборка значительно быстрее)
> - `OXORANY_ROUNDS=8` — Уменьшает количество инстанциаций шаблонов (~150 000 меньше)
> - Оптимизация `-O1` — Предотвращает завершение процесса из-за нехватки памяти на устройствах с малым ОЗУ
> - Встроенные данные (шрифты, иконки) компилируются отдельно в `EmbeddedData.cpp`
> - Ассеты бренда встраиваются через `.incbin` (ассемблер) вместо массивов C++ для избежания нехватки памяти

### Шаг 3: Получение скомпилированных библиотек

После успешной сборки файлы `.so` находятся в:
```
app/src/main/jniLibs/arm64-v8a/libZukeBr.so
app/src/main/jniLibs/arm64-v8a/libDMZCore.so
```

### Использование предсобранных библиотек

Если вы не хотите компилировать, предсобранные файлы `.so` уже включены в:
```
app/src/main/jniLibs/arm64-v8a/libZukeBr.so
app/src/main/jniLibs/arm64-v8a/libDMZCore.so
```
Вы можете использовать их напрямую для инъекции.

---

## Как получить дамп Il2Cpp

Мод меню перехватывает игровые функции по их смещениям в памяти. Чтобы найти эти смещения при обновлении игры, необходимо сделать дамп метаданных Il2Cpp.

1. Перейдите на [il2cppdumper.com](https://il2cppdumper.com/) (от Perfare).
2. Загрузите файлы `libil2cpp.so` (из `lib/arm64-v8a/`) и `global-metadata.dat` (из `assets/bin/Data/Managed/`) игры.
3. Скачайте сгенерированный `dump.cs`.
4. Найдите в `dump.cs` нужные имена классов и методов (например, `PlayerStats`, `TakeDamage`, `get_IsAlive`).
5. Используйте смещения из дампа для обновления хуков в `Hooks.h`.

> Проект включает **систему автообновления** (`AutoUpdate/`), которая может определять некоторые смещения во время выполнения, но новые версии игры могут потребовать свежий дамп для поиска изменённых смещений.

---

## Инъекция в игру

Вся инъекция выполняется на Android с помощью **MT Manager** для редактирования APK игры, управления файлами и прямого редактирования `classes.dex`.

### Шаг 1: Подготовка игрового APK

1. Получите APK **Last Day on Earth** с вашего устройства.
2. Если это split-APK (несколько файлов `.apk`), сначала используйте **APKTool M** для **объединения** в один APK.
3. Откройте игровой APK в **MT Manager**.

### Шаг 2: Добавление библиотек

С помощью MT Manager добавьте оба файла `.so` в APK:

```
lib/arm64-v8a/libZukeBr.so
lib/arm64-v8a/libDMZCore.so
```

> **Важно:** Используйте только `arm64-v8a`. Размещение 64-битной библиотеки в папке `armeabi-v7a` приведёт к вылету игры.

### Шаг 3: Добавление smali мод меню

С помощью MT Manager добавьте всю папку `smali/Dzz/` из исходников мод меню в `classes.dex` игры. Это добавляет пакет `Dzz.zukebr.cheat` (MainActivity, FloatingView и т.д.) в игру.

### Шаг 4: Инъекция вызова запуска в UnityPlayerActivity

Это ключевой шаг. Игра использует Unity, поэтому необходимо подключиться к запуску Unity-плеера.

1. В **MT Manager** откройте `classes.dex` игры с помощью **Dex Editor**.
2. Перейдите в: `com/unity3d/player` → найдите **`UnityPlayerActivity`**
3. Откройте `UnityPlayerActivity` и найдите метод **`onCreate`**.
4. **Добавьте эту строку сразу после `.registers`** (в самом начале `onCreate`):
   ```smali
   invoke-static {p0}, LDzz/zukebr/cheat/MainActivity;->Start(Landroid/content/Context;)V
   ```

   `p0` — это экземпляр Activity (Context). Эта строка вызывает метод `Start()` мод меню, который загружает нативные библиотеки и запускает оверлей.

**Пример** — ваш `onCreate` должен выглядеть так после инъекции:
```smali
.method public onCreate(Landroid/os/Bundle;)V
    .registers 4

    invoke-static {p0}, LDzz/zukebr/cheat/MainActivity;->Start(Landroid/content/Context;)V

    # ... остальной оригинальный код onCreate ...
```

| Поиск UnityPlayerActivity | Добавление invoke-static в onCreate |
|:--:|:--:|
| ![Dex Editor](screenshots/dex_editor_classes.jpg) | ![Smali Injection](screenshots/smali_injection.jpg) |

### Шаг 5: Перекомпиляция и установка

1. В MT Manager **сохраните** модифицированный APK.
2. MT Manager автоматически **подпишет** APK.
3. **Установите** на устройство. Удалите оригинальную игру, если подписи не совпадают.
4. Запустите игру. Оверлей мод меню появится на экране.

---

## Руководство по кастомизации

### Изменение логотипа и фоновых изображений

Меню использует 3 PNG-изображения, встроенных в `.so` через ассемблер (`.incbin`):

| Изображение | Файл | Назначение |
|-------------|------|------------|
| Логотип меню | `app/src/main/jni/Brand/zuke_br_logo.png` | Логотип в боковой панели |
| Фон меню | `app/src/main/jni/Brand/zuke_br_menu_bg.png` | Фон за меню |
| Логотип DMZ | `app/src/main/jni/Brand/dmz_core_logo.png` | Баннер на странице авторов |

**Для замены:** Просто замените PNG-файлы своими изображениями (сохраняя те же имена файлов). Изображения встраиваются при сборке через `Brand/ZukeBRAssets.S` с помощью `.incbin`, поэтому достаточно пересобрать проект после замены.

Пути определены в `Android.mk`:
```makefile
LOCAL_CFLAGS += -DZUKE_LOGO_PNG_PATH=\"$(LOCAL_PATH)/Brand/zuke_br_logo.png\"
LOCAL_CFLAGS += -DZUKE_BG_PNG_PATH=\"$(LOCAL_PATH)/Brand/zuke_br_menu_bg.png\"
```

### Изменение названия бренда и текста

Название бренда "ZUKE BR" и связанный текст появляются в нескольких файлах:

| Что | Где |
|-----|-----|
| Водяной знак бренда | `Brand/ZukeBRMenu.h` — ищите `"ZUKE BR  /  RED EDITION"` |
| Автор в авторах | `Brand/ZukeBRCredits.h` — `kCreditsAuthor = "DZZHACKS"` |
| Версия в авторах | `Brand/ZukeBRCredits.h` — `kCreditsVersion = "1.0.0"` |
| Ссылки на соцсети (YouTube, Discord, Telegram, Modsfire) | `Brand/ZukeBRCredits.h` — `kCreditsChannel`, `kCreditsDiscord` и т.д. |
| Ссылка поддержки | `Brand/ZukeBRCredits.h` — `kZukeBRSupport`, `kZukeBRKoFi` |
| Тег бренда в .rodata (виден в hex-редакторах) | `main.cpp` — массив `dmz_brand[]` |
| Имя библиотеки | `Android.mk` — `LOCAL_MODULE := ZukeBr` |
| Java loadLibrary | `MainActivity.java` — `System.loadLibrary("ZukeBr")` |

> **При переименовании библиотеки** (например, `ZukeBr` -> `MyMenu`), обновите `LOCAL_MODULE` в `Android.mk`, вызов `System.loadLibrary()` в `MainActivity.java` **и** строку инъекции в smali.

### Изменение цветовой палитры

Всё меню использует **красно-чёрную** цветовую схему, определённую в `Brand/ZukeBRStyle.h`:

```cpp
// Основные цвета палитры (начало ZukeBRStyle.h)
static constexpr ImU32 kRed       = IM_COL32(244,  34,  43, 255);  // Основной красный
static constexpr ImU32 kRedLight  = IM_COL32(255,  77,  80, 255);  // Красный при наведении/акцент
static constexpr ImU32 kText      = IM_COL32(241, 235, 237, 255);  // Основной цвет текста
static constexpr ImU32 kMuted     = IM_COL32(155, 145, 150, 255);  // Вторичный текст
static constexpr ImU32 kBorder    = IM_COL32(112,  15,  19, 175);  // Цвет границ
static constexpr ImU32 kLineSoft  = IM_COL32(112,  15,  19,  88);  // Линии-разделители
static constexpr ImU32 kTrackOff  = IM_COL32( 45,  35,  39, 245);  // Трек переключателя (выкл.)
static constexpr ImU32 kTrack     = IM_COL32( 47,  30,  34, 255);  // Трек ползунка
```

**Пример — смена на синюю тему:**
```cpp
static constexpr ImU32 kRed       = IM_COL32( 34, 120, 244, 255);  // Основной синий
static constexpr ImU32 kRedLight  = IM_COL32( 77, 150, 255, 255);  // Синий при наведении/акцент
static constexpr ImU32 kBorder    = IM_COL32( 15,  50, 112, 175);  // Граница
static constexpr ImU32 kLineSoft  = IM_COL32( 15,  50, 112,  88);  // Разделители
```

**Функции цветов текста** (тоже в `ZukeBRStyle.h`):
```cpp
inline ImVec4 ColTitle() { return ImVec4(1.00f, 0.30f, 0.31f, 1.0f); }  // Заголовки разделов
inline ImVec4 ColText()  { return ImVec4(0.945f, 0.92f, 0.93f, 1.0f); } // Основной текст
inline ImVec4 ColMuted() { return ImVec4(0.61f, 0.57f, 0.59f, 1.0f); }  // Приглушённый текст
inline ImVec4 ColGood()  { return ImVec4(0.45f, 0.92f, 0.55f, 1.0f); }  // Успех (зелёный)
inline ImVec4 ColWarn()  { return ImVec4(1.00f, 0.72f, 0.30f, 1.0f); }  // Предупреждение (оранжевый)
inline ImVec4 ColBad()   { return ImVec4(1.00f, 0.36f, 0.33f, 1.0f); }  // Ошибка (красный)
```

**Базовая тема ImGui** (фоны окон, всплывающие окна) находится в `Themes/Theme.h` — `SetDarkRedTheme()`.

**Цвета на уровне виджетов** (кнопки, переключатели, ползунки, карточки) находятся в `PushPageStyle()` в `ZukeBRStyle.h` (27 цветов ImGui + 12 стилевых переменных).

### Как добавить новую функцию

1. **Добавьте переменную** в `app/src/main/jni/Variable.h`:
   ```cpp
   struct Variable {
       // ... существующие переменные ...
       bool MyNewFeature = false;
   };
   ```

2. **Добавьте хук** в `app/src/main/jni/Hooks.h` — найдите или создайте перехват функции, которая патчит поведение игры.

3. **Добавьте строку перевода** в `app/src/main/jni/Languages.h`:
   ```cpp
   struct TranslationStrings {
       // ... существующие строки ...
       const char* cb_my_new_feature;
   };
   ```
   Затем добавьте переведённый текст для всех 7 языков в массив `translations[]`.

4. **Добавьте переключатель в интерфейс** в `app/src/main/jni/Brand/ZukeBRMenu.h`:
   ```cpp
   // В DrawPlayer(), DrawSFeatures() или соответствующей функции:
   Feature("##myfeature", TR(cb_my_new_feature), &var.MyNewFeature, true);
   ```

   | Функция отрисовки | Вкладка |
   |-------------------|---------|
   | `DrawPlayer()` | Читы игрока (бессмертие, скорость...) |
   | `DrawSFeatures()` | Читы игры и строительства (скины, крафт...) |
   | `DrawSettings()` | Настройки меню |

5. **Пересоберите** в AIDE.

### Как удалить функцию

1. Удалите (или закомментируйте) строку `Feature("##...", ...)` из `ZukeBRMenu.h`.
2. При необходимости удалите переменную из `Variable.h`, хук из `Hooks.h` и перевод из `Languages.h`.
3. Пересоберите в AIDE.

### Как добавить новый язык

1. Добавьте новую запись в перечисление `Language` в `Languages.h`:
   ```cpp
   enum Language {
       // ...
       LANG_FR,
       LANG_DE,        // <-- новый
       LANG_COUNT
   };
   ```

2. Добавьте название языка в `languageOptions[]`:
   ```cpp
   "  Deutsch"     // <-- новая запись
   ```

3. Добавьте полный блок перевода в массив `translations[]`.

### Как добавить новую вкладку меню

Меню имеет 5 вкладок в `Brand/ZukeBRMenu.h`:

| Вкладка | Enum | Функция отрисовки |
|---------|------|-------------------|
| Player | `TAB_PLAYER` | `DrawPlayer()` |
| Camera | `TAB_CAMERA` | `DrawCamera()` |
| Game Manager | `TAB_GM` | `DrawGameManager()` |
| Special Features | `TAB_SFEAT` | `DrawSFeatures()` |
| Settings | `TAB_SETTINGS` | `DrawSettings()` |

Чтобы добавить новую вкладку:
1. Добавьте новое значение `TAB_` в перечисление.
2. Добавьте его иконку и метку в разделе боковой панели `ZukeBRMenu.h`.
3. Создайте функцию `DrawMyTab()`.
4. Добавьте `case` в главный оператор `switch`.

---

## Конфигурация сборки

| Параметр | Значение |
|----------|----------|
| `compileSdkVersion` | 30 |
| `minSdkVersion` | 19 |
| `targetSdkVersion` | 28 |
| ABI | `arm64-v8a` (только 64-бит) |
| Стандарт C++ | C++17 |
| STL | `c++_static` |
| Перехват | Dobby (статический) + Substrate + And64InlineHook |
| Оптимизация | `-O1` (безопасно для AIDE) |

---

## Авторы

- [ImGui](https://github.com/ocornut/imgui) - GUI немедленного режима
- [Dobby](https://github.com/jmpews/Dobby) - Легковесный фреймворк перехвата
- [KittyMemory](https://github.com/MJx0/KittyMemory) - Патчинг памяти
- [And64InlineHook](https://github.com/AeonLucid/And64InlineHook) - Инлайн-перехват ARM64
- [LGLTeam Mod Menu](https://github.com/LGLTeam/Android-Mod-Menu) - Базовый шаблон
- [Oxorany](https://github.com/llxiaoyuan/oxorany) - Шифрование строк
- [Il2CppDumper](https://github.com/Perfare/Il2CppDumper) от Perfare - Дампер метаданных Il2Cpp
- **D-M-Z.store / DZZHACKS** - Брендинг ZukeBR и интеграция DMZCore

## Лицензия

Этот проект лицензирован под [GNU General Public License v3.0](LICENSE).
