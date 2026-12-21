🌐 **Language / Langue / Idioma:**
[English](README.md) | [Portugues (BR)](README_PTBR.md) | [Italiano](README_IT.md) | [Espanol](README_ES.md) | [Russkiy](README_RU.md) | [Indonesia](README_ID.md) | [Francais](README_FR.md)

# Last Day on Earth - Mod Menu (ZukeBR / DMZCore)

Mod menu Android untuk **Last Day on Earth: Survival** dibuat dengan [ImGui](https://github.com/ocornut/imgui). Menampilkan overlay dalam game dengan cheat, editor, dan berbagai alat.

## Fitur

- Overlay berbasis ImGui (OpenGL ES 3.0)
- Dua library native: `libZukeBr.so` (menu + hook) dan `libDMZCore.so` (mesin inti)
- Hooking Il2Cpp dengan dukungan auto-update
- Patching melalui Dobby + Substrate + KittyMemory
- Enkripsi string melalui Oxorany
- Ikon hewan peliharaan, ikon item, dan aset tertanam
- Diagnostik save, pelacakan load, dan alat backup

### Daftar Fitur Cheat

**Pemain**
| Fitur | Variable | File |
|-------|----------|------|
| Mode Dewa (Abadi) | `var.GodMode` | `Variable.h:78` |
| Bunuh Satu Pukulan | `var.OneHit` | `Variable.h:64` |
| Durabilitas Tak Terbatas | `var.DurabilityMax` | `Variable.h:67` |
| Deteksi Musuh Jauh | `var.DetectEnemy` | `Variable.h:66` |
| Penggunaan Item Tak Terbatas | `var.FoodDontLose` | `Variable.h:55` |
| Pengumpulan Cepat | `var.FastGather` | `Variable.h:90` |
| Lari Cepat di Peta | `var.FastRunMap` | `Variable.h:68` |
| Buka Peti Instan | `var.FastLoot` | `Variable.h:65` |
| Kecepatan Pemain (slider) | `var.Speed` | `Variable.h:109` |

**Game**
| Fitur | Variable | File |
|-------|----------|------|
| Buka Skin Pemain | `var.UnlockSkins` | `Variable.h:48` |
| Buka Skin Motor | `var.UnlockBikeSkins` | `Variable.h:49` |
| Buka Skin ATV | `var.UnlockAtvSkins` | `Variable.h:50` |
| Buka Survivor Pass | `var.ThereIsAnyPremium` | `Variable.h:53` |
| Buka Battlepass | `var.UnlockPremium` | `Variable.h:51` |
| Level Battlepass Maks | `var.IsPremiumLvl` | `Variable.h:52` |
| Tanpa Kode Bunker | `var.NoBunkerCode` | `Variable.h:88` |

**Bangun & Kerajinan**
| Fitur | Variable | File |
|-------|----------|------|
| Kerajinan Gratis | `var.NoRequerLVL` | `Variable.h:59` |
| Bangun Gratis | `var.FreeBuild` | `Variable.h:97` |
| Selesaikan Bangunan | `var.FinalizeBuild` | `Variable.h:70` |
| Tanpa Batas Bangunan | `var.NoLimitBuild` | `Variable.h:82` |
| Bangun di Mana Saja | `var.BuildEverywhere` | `Variable.h:85` |
| Meja Kerja Cepat | `var.FastWorkBench2` | `Variable.h:57` |
| Hapus Bangunan | `var.RemoveBuild` | `Variable.h:83` |
| Buka Blueprint | `var.UnlockBlueprint` | `Variable.h:84` |

**Game Manager** (sub-halaman)
- Pengontrol Tugas (selesaikan/reset quest)
- Editor Kotak Masuk (tambah/hapus/ubah item, mode x999)
- Manajer Ransel (edit inventaris)
- Editor Hewan Peliharaan (perk anjing, kandang, pertumbuhan)
- Editor Tentara Bayaran
- Editor Poin Event
- Diagnostik Save

## Bahasa yang Didukung

Menu mendukung **7 bahasa**, dapat dipilih dalam game:

| # | Bahasa | Kode |
|---|--------|------|
| 0 | Portugues (BR) | `LANG_PTBR` |
| 1 | English | `LANG_EN` |
| 2 | Italiano | `LANG_IT` |
| 3 | Espanol | `LANG_ES` |
| 4 | Russkiy | `LANG_RU` |
| 5 | Indonesia | `LANG_ID` |
| 6 | Francais | `LANG_FR` |

---

## Tangkapan Layar

| Selamat Datang & Bahasa | Pengaturan |
|:--:|:--:|
| ![Welcome](screenshots/welcome_language.jpg) | ![Settings](screenshots/settings.jpg) |

| Pemain | Kamera |
|:--:|:--:|
| ![Player](screenshots/player.jpg) | ![Camera](screenshots/camera.jpg) |

| S+ Fitur (Game & Bangun) | Game Manager — Tugas |
|:--:|:--:|
| ![Features](screenshots/features.jpg) | ![Tasks](screenshots/game_manager_tasks.jpg) |

| Game Manager — Hewan Peliharaan | Kredit |
|:--:|:--:|
| ![Pets](screenshots/game_manager_pets.jpg) | ![Credits](screenshots/credits.jpg) |

---

## Persyaratan

Semua dilakukan di Android, tanpa PC.

- **AIDE Pro 2.8.7** — IDE Android untuk mengompilasi proyek → sudah termasuk: [`tools/AIDE_Pro_2.8.7.apk`](tools/AIDE_Pro_2.8.7.apk)
- **NDK arm64 untuk AIDE** — Diperlukan untuk mengompilasi kode native C++ (64-bit) → Link unduhan segera hadir (386 MB, terlalu besar untuk GitHub)
- [MT Manager](https://mt2.cn/) — Manajer file dan editor APK. Digunakan untuk mengedit `classes.dex` (injeksi smali), mengelola dan menambahkan file sumber, menyalin library `.so` ke dalam APK, dan menandatangani APK final
- [APKTool M](https://maximoff.su/apktool) — Untuk mendekompilasi, antisplit, dan mengompilasi ulang APK game
- [Il2CppDumper](https://il2cppdumper.com/) oleh Perfare — Untuk mendump metadata Il2Cpp dari game (`dump.cs`). Menyediakan nama kelas, offset method, dan layout field yang diperlukan untuk menulis hook

> **Catatan:** Perangkat Anda harus mendukung ARM64 (64-bit). Proyek ini hanya di-build untuk `arm64-v8a`.
> Ada banyak tutorial setup AIDE di YouTube. Ini salah satunya: [AIDE CMods tutorial](https://youtu.be/VYvKEFHSgkg)

---

## Struktur Proyek

```
app/
  src/main/
    java/Dzz/zukebr/cheat/     Layer Java (MainActivity, GLSurfaceView)
    jni/                        Sumber kode native C++
      main.cpp                  Titik masuk utama + semua hook
      Android.mk                Skrip build NDK
      Application.mk            Konfigurasi ABI & platform (hanya arm64-v8a)
      Variable.h                Semua variabel toggle fitur
      Hooks.h                   Hook fungsi game
      DMZCore.cpp               Library mesin inti
      ImGui/                    Library ImGui + backend Android/OpenGL
      Brand/                    Branding ZukeBR (logo, gaya, menu, aset)
        ZukeBRStyle.h           Palet warna + skin widget
        ZukeBRMenu.h            Layout menu, tab, toggle fitur
        ZukeBRTextures.h        Pemuatan tekstur logo/latar belakang
        ZukeBRCredits.h         Halaman kredit (link, YouTube, sosial media)
        ZukeBRItems.h           Halaman editor item (Kotak Masuk, Ransel)
        ZukeBRCamera.h          Halaman kontrol kamera
        ZukeBRKeyboard.h        Keyboard dalam game
        ZukeBRAssets.S           Aset PNG tertanam (assembly .incbin)
        zuke_br_logo.png        Gambar logo menu
        zuke_br_menu_bg.png     Gambar latar belakang menu
        dmz_core_logo.png       Logo DMZCore untuk halaman kredit
      Languages.h               String terjemahan multi-bahasa
      Themes/Theme.h            Tema warna ImGui (merah gelap)
      Draw/                     ESP dan pencarian pemain
      KittyMemory/              Patching memori
      Substrate/                Mesin hooking Substrate
      And64InlineHook/          Inline hooking ARM64
      AutoUpdate/               Sistem auto-update Il2Cpp
      dobby/                    Hooking Dobby (library statis prebuilt)
      oxorany/                  Enkripsi string
      Font/                     Font tertanam (GoogleSans, Roboto, FontAwesome)
    jniLibs/arm64-v8a/          Library .so prebuilt (siap pakai)
    res/                        Resource Android (ikon, layout, style)
    AndroidManifest.xml         Package: Dzz.zukebr.cheat
  build.gradle                  Konfigurasi Gradle level aplikasi
build.gradle                    Konfigurasi Gradle root
settings.gradle                 Pengaturan Gradle
```

---

## Cara Build dengan AIDE

### Langkah 1: Instal AIDE + NDK

1. Instal **AIDE Pro** dari APK yang sudah disertakan: `tools/AIDE_Pro_2.8.7.apk`.
2. Unduh **NDK arm64 tar.gz** (link di bagian Persyaratan di atas) dan impor ke AIDE (Pengaturan > Build & Run > Path NDK).
3. Clone atau unduh repositori ini ke penyimpanan perangkat Anda.

### Langkah 2: Buka dan build

1. Buka AIDE dan navigasi ke folder proyek.
2. Buka `build.gradle` untuk memuat proyek.
3. Tekan **Run** (tombol play) untuk build.

AIDE akan mengompilasi kode native melalui `ndk-build` menggunakan `app/src/main/jni/Android.mk`.

> **Optimasi build untuk AIDE:**
> - `OXORANY_DISABLE_OBFUSCATION` — Menghapus branching anti-dekompilasi yang berat (string tetap terenkripsi, build jauh lebih cepat)
> - `OXORANY_ROUNDS=8` — Mengurangi instantiasi template (~150.000 lebih sedikit)
> - Optimasi `-O1` — Mencegah OOM kill pada perangkat dengan RAM rendah
> - Data tertanam (font, ikon) dikompilasi terpisah di `EmbeddedData.cpp`
> - Aset brand ditanam melalui `.incbin` (assembly) alih-alih array C++ untuk menghindari OOM

### Langkah 3: Dapatkan library yang sudah dikompilasi

Setelah build berhasil, file `.so` berada di:
```
app/src/main/jniLibs/arm64-v8a/libZukeBr.so
app/src/main/jniLibs/arm64-v8a/libDMZCore.so
```

### Menggunakan Library Prebuilt

Jika Anda tidak ingin mengompilasi, file `.so` prebuilt sudah disertakan di:
```
app/src/main/jniLibs/arm64-v8a/libZukeBr.so
app/src/main/jniLibs/arm64-v8a/libDMZCore.so
```
Anda dapat menggunakannya langsung untuk injeksi.

---

## Cara Mendapatkan Dump Il2Cpp

Mod menu meng-hook fungsi game berdasarkan offset memori. Untuk menemukan offset ini saat game diperbarui, Anda perlu mendump metadata Il2Cpp.

1. Kunjungi [il2cppdumper.com](https://il2cppdumper.com/) (oleh Perfare).
2. Unggah file `libil2cpp.so` (dari `lib/arm64-v8a/`) dan `global-metadata.dat` (dari `assets/bin/Data/Managed/`) game.
3. Unduh file `dump.cs` yang dihasilkan.
4. Cari di `dump.cs` nama kelas dan method yang Anda butuhkan (misalnya `PlayerStats`, `TakeDamage`, `get_IsAlive`).
5. Gunakan offset dari dump untuk memperbarui hook di `Hooks.h`.

> Proyek ini menyertakan **sistem auto-update** (`AutoUpdate/`) yang dapat menentukan beberapa offset saat runtime, tetapi versi game baru mungkin memerlukan dump baru untuk menemukan offset yang berubah.

---

## Cara Menginjeksi ke Game

Semua injeksi dilakukan di Android menggunakan **MT Manager** untuk mengedit APK game, mengelola file, dan mengedit `classes.dex` secara langsung.

### Langkah 1: Siapkan APK game

1. Dapatkan APK **Last Day on Earth** dari perangkat Anda.
2. Jika berupa split APK (beberapa file `.apk`), gunakan **APKTool M** untuk **antisplit** menjadi satu APK terlebih dahulu.
3. Buka APK game di **MT Manager**.

### Langkah 2: Tambahkan library

Menggunakan MT Manager, tambahkan kedua file `.so` ke dalam APK:

```
lib/arm64-v8a/libZukeBr.so
lib/arm64-v8a/libDMZCore.so
```

> **Penting:** Hanya gunakan `arm64-v8a`. Menempatkan library 64-bit di folder `armeabi-v7a` akan menyebabkan game crash.

### Langkah 3: Tambahkan smali mod menu

Menggunakan MT Manager, tambahkan seluruh folder `smali/Dzz/` dari sumber mod menu ke dalam `classes.dex` game. Ini menambahkan package `Dzz.zukebr.cheat` (MainActivity, FloatingView, dll.) ke game.

### Langkah 4: Injeksi panggilan start di UnityPlayerActivity

Ini adalah langkah kunci. Game menggunakan Unity, jadi Anda perlu meng-hook ke startup Unity player.

1. Di **MT Manager**, buka `classes.dex` game dengan **Dex Editor**.
2. Navigasi ke: `com/unity3d/player` → cari **`UnityPlayerActivity`**
3. Buka `UnityPlayerActivity` dan cari method **`onCreate`**.
4. **Tambahkan baris ini tepat setelah `.registers`** (di awal `onCreate`):
   ```smali
   invoke-static {p0}, LDzz/zukebr/cheat/MainActivity;->Start(Landroid/content/Context;)V
   ```

   `p0` adalah instance Activity (Context). Ini memanggil method `Start()` mod menu yang memuat library native dan meluncurkan overlay.

**Contoh** — `onCreate` Anda harus terlihat seperti ini setelah injeksi:
```smali
.method public onCreate(Landroid/os/Bundle;)V
    .registers 4

    invoke-static {p0}, LDzz/zukebr/cheat/MainActivity;->Start(Landroid/content/Context;)V

    # ... sisa kode onCreate asli ...
```

| Cari UnityPlayerActivity | Tambahkan invoke-static di onCreate |
|:--:|:--:|
| ![Dex Editor](screenshots/dex_editor_classes.jpg) | ![Smali Injection](screenshots/smali_injection.jpg) |

### Langkah 5: Kompilasi ulang dan instal

1. Di MT Manager, **simpan** APK yang sudah dimodifikasi.
2. MT Manager akan **menandatangani** APK secara otomatis.
3. **Instal** di perangkat Anda. Hapus instalan game asli terlebih dahulu jika tanda tangan tidak cocok.
4. Jalankan game. Overlay mod menu akan muncul.

---

## Panduan Kustomisasi

### Mengubah Logo dan Gambar Latar Belakang

Menu menggunakan 3 gambar PNG yang ditanam di `.so` melalui assembly (`.incbin`):

| Gambar | File | Kegunaan |
|--------|------|----------|
| Logo menu | `app/src/main/jni/Brand/zuke_br_logo.png` | Logo di sidebar |
| Latar belakang menu | `app/src/main/jni/Brand/zuke_br_menu_bg.png` | Latar belakang di balik menu |
| Logo DMZ kredit | `app/src/main/jni/Brand/dmz_core_logo.png` | Banner di halaman kredit |

**Untuk mengganti:** Cukup ganti file PNG dengan gambar Anda sendiri (pertahankan nama file yang sama). Gambar ditanam saat build oleh `Brand/ZukeBRAssets.S` menggunakan `.incbin`, jadi Anda hanya perlu build ulang setelah mengganti.

Path didefinisikan di `Android.mk`:
```makefile
LOCAL_CFLAGS += -DZUKE_LOGO_PNG_PATH=\"$(LOCAL_PATH)/Brand/zuke_br_logo.png\"
LOCAL_CFLAGS += -DZUKE_BG_PNG_PATH=\"$(LOCAL_PATH)/Brand/zuke_br_menu_bg.png\"
```

### Mengubah Nama Brand dan Teks

Nama brand "ZUKE BR" dan teks terkait muncul di beberapa file:

| Apa | Di mana |
|-----|---------|
| Watermark brand | `Brand/ZukeBRMenu.h` — cari `"ZUKE BR  /  RED EDITION"` |
| Penulis di kredit | `Brand/ZukeBRCredits.h` — `kCreditsAuthor = "DZZHACKS"` |
| Versi di kredit | `Brand/ZukeBRCredits.h` — `kCreditsVersion = "1.0.0"` |
| Link sosial media (YouTube, Discord, Telegram, Modsfire) | `Brand/ZukeBRCredits.h` — `kCreditsChannel`, `kCreditsDiscord`, dll. |
| Link dukungan | `Brand/ZukeBRCredits.h` — `kZukeBRSupport`, `kZukeBRKoFi` |
| Tag brand .rodata (terlihat di hex editor) | `main.cpp` — array `dmz_brand[]` |
| Nama library | `Android.mk` — `LOCAL_MODULE := ZukeBr` |
| Java loadLibrary | `MainActivity.java` — `System.loadLibrary("ZukeBr")` |

> **Jika Anda mengganti nama library** (misalnya `ZukeBr` -> `MyMenu`), perbarui `LOCAL_MODULE` di `Android.mk`, panggilan `System.loadLibrary()` di `MainActivity.java`, **dan** baris injeksi smali.

### Mengubah Palet Warna

Seluruh menu menggunakan skema warna **merah/hitam** yang didefinisikan di `Brand/ZukeBRStyle.h`:

```cpp
// Warna palet utama (bagian atas ZukeBRStyle.h)
static constexpr ImU32 kRed       = IM_COL32(244,  34,  43, 255);  // Merah utama
static constexpr ImU32 kRedLight  = IM_COL32(255,  77,  80, 255);  // Merah hover/aksen
static constexpr ImU32 kText      = IM_COL32(241, 235, 237, 255);  // Warna teks utama
static constexpr ImU32 kMuted     = IM_COL32(155, 145, 150, 255);  // Teks sekunder
static constexpr ImU32 kBorder    = IM_COL32(112,  15,  19, 175);  // Warna border
static constexpr ImU32 kLineSoft  = IM_COL32(112,  15,  19,  88);  // Garis pemisah
static constexpr ImU32 kTrackOff  = IM_COL32( 45,  35,  39, 245);  // Track toggle (mati)
static constexpr ImU32 kTrack     = IM_COL32( 47,  30,  34, 255);  // Track slider
```

**Contoh — ubah ke tema biru:**
```cpp
static constexpr ImU32 kRed       = IM_COL32( 34, 120, 244, 255);  // Biru utama
static constexpr ImU32 kRedLight  = IM_COL32( 77, 150, 255, 255);  // Biru hover/aksen
static constexpr ImU32 kBorder    = IM_COL32( 15,  50, 112, 175);  // Border
static constexpr ImU32 kLineSoft  = IM_COL32( 15,  50, 112,  88);  // Pemisah
```

**Fungsi warna teks** (juga di `ZukeBRStyle.h`):
```cpp
inline ImVec4 ColTitle() { return ImVec4(1.00f, 0.30f, 0.31f, 1.0f); }  // Judul bagian
inline ImVec4 ColText()  { return ImVec4(0.945f, 0.92f, 0.93f, 1.0f); } // Teks isi
inline ImVec4 ColMuted() { return ImVec4(0.61f, 0.57f, 0.59f, 1.0f); }  // Teks redup
inline ImVec4 ColGood()  { return ImVec4(0.45f, 0.92f, 0.55f, 1.0f); }  // Sukses (hijau)
inline ImVec4 ColWarn()  { return ImVec4(1.00f, 0.72f, 0.30f, 1.0f); }  // Peringatan (oranye)
inline ImVec4 ColBad()   { return ImVec4(1.00f, 0.36f, 0.33f, 1.0f); }  // Error (merah)
```

**Tema dasar ImGui** (latar belakang jendela, popup) ada di `Themes/Theme.h` — `SetDarkRedTheme()`.

**Warna level widget** (tombol, toggle, slider, kartu) ada di `PushPageStyle()` di `ZukeBRStyle.h` (27 warna ImGui + 12 variabel style).

### Cara Menambahkan Fitur Baru

1. **Tambahkan variabel** di `app/src/main/jni/Variable.h`:
   ```cpp
   struct Variable {
       // ... variabel yang ada ...
       bool MyNewFeature = false;
   };
   ```

2. **Tambahkan hook** di `app/src/main/jni/Hooks.h` — cari atau buat hook fungsi yang mem-patch perilaku game.

3. **Tambahkan string terjemahan** di `app/src/main/jni/Languages.h`:
   ```cpp
   struct TranslationStrings {
       // ... string yang ada ...
       const char* cb_my_new_feature;
   };
   ```
   Lalu tambahkan teks terjemahan untuk semua 7 bahasa di array `translations[]`.

4. **Tambahkan toggle UI** di `app/src/main/jni/Brand/ZukeBRMenu.h`:
   ```cpp
   // Di DrawPlayer(), DrawSFeatures(), atau fungsi yang sesuai:
   Feature("##myfeature", TR(cb_my_new_feature), &var.MyNewFeature, true);
   ```

   | Fungsi Draw | Tab |
   |-------------|-----|
   | `DrawPlayer()` | Cheat pemain (mode dewa, kecepatan...) |
   | `DrawSFeatures()` | Cheat game & bangunan (skin, kerajinan...) |
   | `DrawSettings()` | Pengaturan menu |

5. **Build ulang** di AIDE.

### Cara Menghapus Fitur

1. Hapus (atau komentari) baris `Feature("##...", ...)` dari `ZukeBRMenu.h`.
2. Opsional: hapus variabel dari `Variable.h`, hook dari `Hooks.h`, dan terjemahan dari `Languages.h`.
3. Build ulang di AIDE.

### Cara Menambahkan Bahasa Baru

1. Tambahkan entri baru ke enum `Language` di `Languages.h`:
   ```cpp
   enum Language {
       // ...
       LANG_FR,
       LANG_DE,        // <-- baru
       LANG_COUNT
   };
   ```

2. Tambahkan nama bahasa ke `languageOptions[]`:
   ```cpp
   "  Deutsch"     // <-- entri baru
   ```

3. Tambahkan blok terjemahan lengkap di array `translations[]`.

### Cara Menambahkan Tab Menu Baru

Menu memiliki 5 tab di `Brand/ZukeBRMenu.h`:

| Tab | Enum | Fungsi Draw |
|-----|------|-------------|
| Player | `TAB_PLAYER` | `DrawPlayer()` |
| Camera | `TAB_CAMERA` | `DrawCamera()` |
| Game Manager | `TAB_GM` | `DrawGameManager()` |
| Special Features | `TAB_SFEAT` | `DrawSFeatures()` |
| Settings | `TAB_SETTINGS` | `DrawSettings()` |

Untuk menambahkan tab baru:
1. Tambahkan nilai enum `TAB_` baru.
2. Tambahkan ikon dan labelnya di bagian sidebar `ZukeBRMenu.h`.
3. Buat fungsi `DrawMyTab()`.
4. Tambahkan `case` di pernyataan `switch` utama.

---

## Konfigurasi Build

| Pengaturan | Nilai |
|------------|-------|
| `compileSdkVersion` | 30 |
| `minSdkVersion` | 19 |
| `targetSdkVersion` | 28 |
| ABI | `arm64-v8a` (hanya 64-bit) |
| Standar C++ | C++17 |
| STL | `c++_static` |
| Hooking | Dobby (statis) + Substrate + And64InlineHook |
| Optimasi | `-O1` (aman untuk AIDE) |

---

## Kredit

- [ImGui](https://github.com/ocornut/imgui) - GUI mode langsung
- [Dobby](https://github.com/jmpews/Dobby) - Framework hooking ringan
- [KittyMemory](https://github.com/MJx0/KittyMemory) - Patching memori
- [And64InlineHook](https://github.com/AeonLucid/And64InlineHook) - Inline hook ARM64
- [LGLTeam Mod Menu](https://github.com/LGLTeam/Android-Mod-Menu) - Template dasar
- [Oxorany](https://github.com/llxiaoyuan/oxorany) - Enkripsi string
- [Il2CppDumper](https://github.com/Perfare/Il2CppDumper) oleh Perfare - Dumper metadata Il2Cpp
- **D-M-Z.store / DZZHACKS** - Branding ZukeBR dan integrasi DMZCore

## Lisensi

Proyek ini dilisensikan di bawah [GNU General Public License v3.0](LICENSE).
