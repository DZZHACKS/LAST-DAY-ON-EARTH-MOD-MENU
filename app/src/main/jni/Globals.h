

#include <cmath>
#include <cfloat>
#include <cerrno>
#include <atomic>

float (*Screen_get_dpi)();
extern bool g_ShowMenu;
bool g_ShowMenu;

static int selected_controller = 0;

// =============================================================

// LOGO ICON

struct TextureInfo { ImTextureID textureId; int x; int y; int w; int h; };
static TextureInfo textureInfo;
TextureInfo createTexture(char *ImagePath) {
    int w, h, n;
    stbi_uc *data = stbi_load(ImagePath, &w, &h, &n, 0);
    GLuint texture;
    glGenTextures(1, &texture);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    if (n == 3) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    } else {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    }stbi_image_free(data);
    textureInfo.textureId = reinterpret_cast<ImTextureID>((GLuint *) texture);
    textureInfo.w = w;
    textureInfo.h = h;
    return textureInfo;
}TextureInfo CreateTexture(const unsigned char* buf, int len) {
    TextureInfo image;
    unsigned char* image_data = stbi_load_from_memory(buf, len, &image.w, &image.h, NULL, 0);
    if (image_data == NULL) perror("文件不存在"); GLuint image_texture;
    glGenTextures(1, &image_texture);
    glBindTexture(GL_TEXTURE_2D, image_texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); //对于非二次方纹理，这在 WebGL 上是必需的
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); //相同的
#if defined(GL_UNPACK_ROW_LENGTH) && !defined(__EMSCRIPTEN__)
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
#endif
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image.w, image.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, image_data);
    stbi_image_free(image_data);
    image.textureId = (ImTextureID)image_texture;
    return image;
}

//LOGO : PNG ZUKE BR embarque (Brand/ZukeBRAssets.S + ZukeBRTextures.h). Les anciens
//  LogoPIC / LOGOGAME (≈800 Ko de tableaux C++ dans le TU) ne sont plus compiles.
//  Pre-charge ici (thread GL, appele par GLES3JNIView.init) ; recree si le contexte est perdu.
void InitTexture() {
    (void)ZukeBR::LogoTexture();
}


// =============================================================



float g_MenuAlpha = 1.0f;
extern bool g_ShowMenu;
float g_MenuScale = 1.0f;
float g_IconScale = 1.0f;
float g_IconAlpha = 0.8f;
float g_ScrollbarWidth = 16.0f; // unites de design, appliquees par ZukeBR::Render()
bool  g_userScaled = false;   // true = taille du menu choisie a la main (Setting > Bolha) -> le DPI ne l'ecrase plus
bool  g_KeyboardMovable = false; // clavier du menu deplacable par glissement
bool  g_MenuFullscreen = true;  // mode recommande (desactivable dans Settings)
float g_ToastAnchor = 0.0f;     // 0 Auto, 1 haut droite, 2 haut gauche, 3 bas droite, 4 bas gauche, 5 bas centre
float g_ToastMargin = 18.0f;    // marge minimale aux bords, unites de design
bool  g_FirstSetupNeeded = false; // vrai si aucune config ou apres reset
bool  g_FirstSetupComplete = false; // marqueur de configuration v16
bool  g_OpaqueBg   = false;   // Setting : "Remover fundo transparente" (fond + cartes opaques)

// (chemin de la config : ConfigPath(), plus bas — trouve au runtime, plus de chemin en dur)

// ── ApplyPresets : SOURCE UNIQUE de l'etat memoire des patchs ─────────────
//  Appele quand un toggle change (UI), apres LoadConfig, et une fois quand
//  hack_thread a fini de creer les patchs (g_PatchesReady). Un MemoryPatch non
//  cree (methode introuvable) est invalide : Modify/Restore ne font alors rien.
//  Avant : chaque toggle re-ecrivait sa memoire A CHAQUE FRAME (mprotect+memcpy
//  x60 par frame) ; desormais uniquement sur changement.
static inline void SetPatch(MemoryPatch& p, bool on) { if (on) p.Modify(); else p.Restore(); }

// Features retirees du menu (liste "Mod Menu Features") : forcees a OFF, quelle que
// soit la source (ancienne config, page cachee). Rien d'invisible ne reste actif.
static void HiddenFeaturesOff() {
    var.HasCritical = false;  var.NeverMisss = false;   var.WallShot = false;
    var.FreezeEnemy = false;  var.FreezeAnimal = false; var.NpcPacify = false;
    var.CheckUsePerk = false; var.SkillRequer = false;  var.WeaponMod = false;
    var.FreeTravel = false;   var.CheckSplit = false;   var.SplitItems = false;
    var.UnlockStations = false; var.FreeAdSkip = false; var.NoLosePack = false;
    var.FreeSkipCraft = false;  var.NoDroneRequired = false;
    var.HaveDrone = false;    var.FakeNoDrone = false;  var.BrokenWall = false;
    var.ClearInbox = false;   var.FastWorkBench = false;
}

void ApplyPresets() {
    HiddenFeaturesOff();
    // ── Joueur / combat ──
    SetPatch(hexPatches.HasCritical, var.HasCritical);
    SetPatch(hexPatches.NeverMisss,  var.NeverMisss);
    SetPatch(hexPatches.WallShot,    var.WallShot);
    // Freeze zombies et Pacify NPC visent la MEME methode (HaveTarget...Check -> false) :
    // un seul patch pilote par les deux toggles, sinon le Restore de l'un annule l'autre.
    SetPatch(hexPatches.FreezeEnemy, var.FreezeEnemy || var.NpcPacify);
    SetPatch(hexPatches.FreezeAnimal, var.FreezeAnimal);
    SetPatch(hexPatches.RunEnergy,    var.FastRunMap);
    SetPatch(hexPatches.CheckUsePerk, var.CheckUsePerk);
    SetPatch(hexPatches.SkillRequer,  var.SkillRequer);

    // ── Jeu / deblocages ──
    SetPatch(hexPatches.BikeSkinTaken, var.UnlockBikeSkins);   // skins de moto (BikeSkins)
    SetPatch(hexPatches.PaintIsLocked, var.UnlockAtvSkins);    // peintures vehicule (ATV ; chopper partage le systeme)
    SetPatch(hexPatches.IsLocked,      var.UnlockAtvSkins);
    SetPatch(hexPatches.ThereIsAnyPremium, var.ThereIsAnyPremium);
    SetPatch(hexPatches.UnlockPremium, var.UnlockPremium);
    SetPatch(hexPatches.IsPremiumLvl,  var.IsPremiumLvl);
    SetPatch(hexPatches.NoBunkerCode,  var.NoBunkerCode);
    SetPatch(hexPatches.CheckGrown,    var.CheckGrown);
    SetPatch(hexPatches.WeaponMod,     var.WeaponMod);
    SetPatch(hexPatches.DurabilityMax,  var.DurabilityMax);
    SetPatch(hexPatches.DurabilityTime, var.DurabilityMax);

    // ── Build / craft / inventaire ──
    SetPatch(hexPatches.CheckSplit, var.CheckSplit);
    SetPatch(hexPatches.SplitItems, var.SplitItems);
    SetPatch(hexPatches.NoRequerLVL,    var.NoRequerLVL);
    SetPatch(hexPatches.GetStackAmount, var.NoRequerLVL);
    SetPatch(hexPatches.NoLimitBuild,        var.NoLimitBuild);
    SetPatch(hexPatches.CheckBuildFurniture, var.NoLimitBuild);
    SetPatch(hexPatches.RemFurniture,  var.RemoveBuild);
    SetPatch(hexPatches.RemWall,       var.RemoveBuild);
    SetPatch(hexPatches.RemFoundation, var.RemoveBuild);
    SetPatch(hexPatches.RemWallDecor,  var.RemoveBuild);
    SetPatch(hexPatches.DraftedBuilding, var.UnlockBlueprint);
    {
        const bool on = var.BuildEverywhere;
        SetPatch(hexPatches.CanBuildLoc, on); SetPatch(hexPatches.CellFound, on);
        SetPatch(hexPatches.CellFurn, on);    SetPatch(hexPatches.CellWall, on);
        SetPatch(hexPatches.CellDecor, on);
        SetPatch(hexPatches.CanBuildSync, on); SetPatch(hexPatches.CanBuildBattle, on);
        SetPatch(hexPatches.CanBuildBunker, on);
        SetPatch(hexPatches.AvailFound, on); SetPatch(hexPatches.AvailFurn, on);
        SetPatch(hexPatches.AvailWall, on);  SetPatch(hexPatches.AvailDecor, on);
        SetPatch(hexPatches.BuildBtnEnable, on);
        SetPatch(hexPatches.BuildAvailPre, on); SetPatch(hexPatches.BuildAvailProc, on);
        SetPatch(hexPatches.BuildAvailVal, on);
    }
    SetPatch(hexPatches.PricePay,   var.FreeBuild);
    SetPatch(hexPatches.PriceCheck, var.FreeBuild);
    {
        const bool on = var.UnlockStations;
        SetPatch(hexPatches.LockSimple, on); SetPatch(hexPatches.LockGather, on);
        SetPatch(hexPatches.LockUnlock, on); SetPatch(hexPatches.LockSpec, on);
        SetPatch(hexPatches.LockMinGrade, on); SetPatch(hexPatches.LockRoomSpec, on);
        SetPatch(hexPatches.LockInsideRoom, on);
    }
    SetPatch(hexPatches.AdSkip,         var.FreeAdSkip);
    SetPatch(hexPatches.FastWorkBench2, var.FastWorkBench2);
    SetPatch(hexPatches.NoLosePack,     var.NoLosePack);
    SetPatch(hexPatches.FoodDontLose,   var.FoodDontLose);

    // ── Voyage : n'importe quel vehicule, sans carburant ni panne ──
    {
        const bool on = var.FreeTravel;
        SetPatch(hexPatches.TravelDrive, on);   SetPatch(hexPatches.TravelCurrent, on);
        SetPatch(hexPatches.TravelPlayer, on);  SetPatch(hexPatches.TravelLoc, on);
        SetPatch(hexPatches.TravelChar, on);    SetPatch(hexPatches.TravelArgs, on);
        SetPatch(hexPatches.TravelFuel, on);    SetPatch(hexPatches.TravelNotBroken, on);
        SetPatch(hexPatches.TravelConsumeFuel, on); SetPatch(hexPatches.TravelUseFuel, on);
    }

    // ── Pages Manager (Workbench / Drone) ──
    {
        const bool on = var.FreeSkipCraft;
        SetPatch(hexPatches.FreeSkipAvail, on); SetPatch(hexPatches.FreeSkipCount, on);
        SetPatch(hexPatches.AvailFreeSkip, on); SetPatch(hexPatches.CanFinishSkip, on);
        SetPatch(hexPatches.SkipCountMax, on);  SetPatch(hexPatches.SkipAvail, on);
    }
    {
        const bool on = var.NoDroneRequired;
        SetPatch(hexPatches.DroneReq, on);     SetPatch(hexPatches.DroneModReq, on);
        SetPatch(hexPatches.DroneModInst, on); SetPatch(hexPatches.DroneSyncExist, on);
    }
}

// ── CONFIG : sauvegarde / chargement de TOUTES les features du menu ──────────
//  Avant : chemin code en dur (/data/data/zombie.survival.craft.z/...) qui
//  echouait EN SILENCE ailleurs (jeu clone, 2e profil Android), liste de cles
//  incomplete (heure du jour...), et rien n'etait recharge au demarrage : les
//  features ne "restaient" jamais.
//  Maintenant :
//   - fichier dans le dossier PRIVE du jeu, trouve au runtime (paquet lu dans
//     /proc/self/cmdline + profil Android via getuid) ;
//   - UNE table cle -> variable sert a l'ecriture ET a la lecture (ajouter une
//     feature = une ligne ici) ;
//   - chargement auto a la 1re ouverture du menu (DrawMenu), sauvegarde auto a
//     chaque toggle et a la fermeture du menu ; boutons Salvar / Carregar.
//  FastWorkBench2 volontairement NON sauvegarde : CalculatePeriods force a 1
//  pendant le calcul de progression hors-ligne = boucle infinie au chargement.
// Mode opt-in : priorite de la sauvegarde locale a la prochaine selection
// de PlayerLoader.SelectNewestSave. PAS un mode hors ligne ; aucun upload
// ni authentification n'est modifie.
static bool g_LocalSavePriority = false;
static std::atomic<bool> g_LocalSavePriorityLive{false}; // copie thread-safe pour hooks
struct CfgBool  { const char* key; bool*  v; };
struct CfgFloat { const char* key; float* v; float lo, hi; };

static const CfgBool* CfgBools(int* n) {
    static const CfgBool t[] = {
        // Joueur
        { "GodMode", &var.GodMode },           { "OneHit", &var.OneHit },
        { "DurabilityMax", &var.DurabilityMax }, { "DetectEnemy", &var.DetectEnemy },
        { "FoodDontLose", &var.FoodDontLose },   { "FastGather", &var.FastGather },
        { "FastRunMap", &var.FastRunMap },       { "FastLoot", &var.FastLoot },
        { "NoDefecate", &var.NoDefecate },
        // Camera (CameraController.h) / heure du jour
        { "ChangeTime", &var.ChangeTime },
        { "CamCustom", &g_cam.custom },          { "CamTouch", &g_cam.touchCam },
        { "CamFreeCam", &g_cam.freeCam },        { "CamHideFog", &g_cam.hideFog },
        { "CamAutoReset", &g_cam.autoReset },    { "CamDpadFix", &g_cam.dpadFix },
        { "CamNoShake", &g_cam.noShake },
        // S+ Features : jeu
        { "UnlockSkins", &var.UnlockSkins },     { "UnlockBikeSkins", &var.UnlockBikeSkins },
        { "UnlockAtvSkins", &var.UnlockAtvSkins }, { "ThereIsAnyPremium", &var.ThereIsAnyPremium },
        { "UnlockPremium", &var.UnlockPremium }, { "IsPremiumLvl", &var.IsPremiumLvl },
        { "NoBunkerCode", &var.NoBunkerCode },
        // S+ Features : construction
        { "NoRequerLVL", &var.NoRequerLVL },     { "FreeBuild", &var.FreeBuild },
        { "FinalizeBuild", &var.FinalizeBuild }, { "NoLimitBuild", &var.NoLimitBuild },
        { "BuildEverywhere", &var.BuildEverywhere }, { "RemoveBuild", &var.RemoveBuild },
        { "UnlockBlueprint", &var.UnlockBlueprint },
        // Game Manager
        { "InBox999", &var.InBox999 },           { "CheckGrown", &var.CheckGrown },
        // Settings
        { "UserScaled", &g_userScaled },         { "OpaqueBg", &g_OpaqueBg },
        { "MenuFullscreen", &g_MenuFullscreen },
        { "KeyboardMovable", &g_KeyboardMovable },
        { "NativeKeyboard", &g_UseNativeKeyboard },
        { "LocalSavePriority", &g_LocalSavePriority },
    };
    *n = (int)(sizeof(t) / sizeof(t[0]));
    return t;
}
static const CfgFloat* CfgFloats(int* n) {
    static const CfgFloat t[] = {
        { "Speed", &var.Speed, 0.0f, 20.0f },
        { "TimeChanger", &var.TimeChanger, 0.0f, 24.0f },
        // Camera : anciennes cles Camera/CameraX/CameraY ignorees (autre echelle)
        { "CamPreset", &g_cam.preset, -1.0f, (float)(CAMP_COUNT - 1) },
        { "CamDist", &g_cam.dist, 0.05f, 80.0f },      { "CamHeight", &g_cam.height, -2.0f, 12.0f },
        { "CamPitch", &g_cam.pitch, -60.0f, 89.0f },   { "CamYaw", &g_cam.yaw, -180.0f, 180.0f },
        { "CamFov", &g_cam.fov, 20.0f, 120.0f },       { "CamSmooth", &g_cam.smooth, 0.0f, 0.95f },
        { "CamRotSpeed", &g_cam.rotSpeed, 0.1f, 3.0f },
        { "CamUserSaved", &g_camUser.saved, 0.0f, 1.0f }, { "CamUserDist", &g_camUser.dist, 0.05f, 80.0f },
        { "CamUserHeight", &g_camUser.height, -2.0f, 12.0f }, { "CamUserPitch", &g_camUser.pitch, -60.0f, 89.0f },
        { "CamUserYaw", &g_camUser.yaw, -180.0f, 180.0f }, { "CamUserFov", &g_camUser.fov, 20.0f, 120.0f },
        { "MenuScale", &g_MenuScale, 0.6f, 2.5f }, { "MenuAlpha", &g_MenuAlpha, 0.1f, 1.0f },
        { "IconScale", &g_IconScale, 0.4f, 2.0f }, { "IconAlpha", &g_IconAlpha, 0.2f, 1.0f },
        { "ScrollbarWidth", &g_ScrollbarWidth, 8.0f, 48.0f },
        { "ToastAnchor", &g_ToastAnchor, 0.0f, 5.0f },
        { "ToastMargin", &g_ToastMargin, 8.0f, 56.0f },
    };
    *n = (int)(sizeof(t) / sizeof(t[0]));
    return t;
}

// Les valeurs par defaut sont capturees AVANT LoadConfig et conservees pour le reset.
// Ainsi le reset restaure aussi les features avec leurs valeurs initiales,
// sans remettre a zero le jeu ou modifier une sauvegarde du joueur.
static std::vector<unsigned char> g_cfgDefaultBools;
static std::vector<float> g_cfgDefaultFloats;
static bool g_cfgDefaultsCaptured = false;
static int g_cfgDefaultLanguage = LANG_EN;
static void CaptureDefaultConfig() {
    if (g_cfgDefaultsCaptured) return;
    int n = 0;
    const CfgBool* b = CfgBools(&n);
    for (int i = 0; i < n; ++i) g_cfgDefaultBools.push_back(*b[i].v ? 1 : 0);
    const CfgFloat* f = CfgFloats(&n);
    for (int i = 0; i < n; ++i) g_cfgDefaultFloats.push_back(*f[i].v);
    g_cfgDefaultLanguage = selectedLanguage;
    g_cfgDefaultsCaptured = true;
}
static void ResetMenuConfigDefaults() {
    CaptureDefaultConfig();
    int n = 0;
    const CfgBool* b = CfgBools(&n);
    for (int i = 0; i < n && i < (int)g_cfgDefaultBools.size(); ++i) *b[i].v = g_cfgDefaultBools[i] != 0;
    const CfgFloat* f = CfgFloats(&n);
    for (int i = 0; i < n && i < (int)g_cfgDefaultFloats.size(); ++i) *f[i].v = g_cfgDefaultFloats[i];
    selectedLanguage = g_cfgDefaultLanguage;
    g_MenuFullscreen = true; // configuration initiale recommandee
    g_KeyboardMovable = false;
    g_ToastAnchor = 0.0f;
    g_ToastMargin = 18.0f;
    g_userScaled = false;
    g_LocalSavePriorityLive.store(false);
    g_FirstSetupNeeded = true;
    g_FirstSetupComplete = false;
    ApplyPresets();
}

// Dossier "files" du jeu (le seul ou il a le droit d'ecrire) + nom du fichier.
static std::string g_cfgDir;
static const std::string& ConfigPath() {
    static std::string path;
    if (!path.empty()) return path;
    char pkg[256] = { 0 };
    if (FILE* f = fopen("/proc/self/cmdline", "rb")) {
        const size_t n = fread(pkg, 1, sizeof(pkg) - 1, f);
        fclose(f);
        pkg[n] = 0;
    }
    std::string p = pkg;                                   // 1er argument = nom du process = paquet
    const size_t c = p.find(':');
    if (c != std::string::npos) p.resize(c);               // "paquet:service"
    if (p.empty() || p.find('/') != std::string::npos) p = "zombie.survival.craft.z";
    const int user = (int)(getuid() / 100000);             // profil Android (0 = principal)
    g_cfgDir = "/data/user/" + std::to_string(user) + "/" + p + "/files";
    if (access(g_cfgDir.c_str(), W_OK) != 0) g_cfgDir = "/data/data/" + p + "/files";
    mkdir(g_cfgDir.c_str(), 0700);                         // existe en general : sans effet
    path = g_cfgDir + "/zukebr_config.ini";
    return path;
}

// Ecrit la config. Retourne false si le fichier n'a pas pu etre ecrit.
bool SaveConfig() {
    std::ofstream file(ConfigPath(), std::ios::out | std::ios::trunc);
    if (!file.is_open()) return false;
    file << "Version=3\n";
    file << "SetupComplete=1\n";
    file << "Language=" << selectedLanguage << "\n";
    int n = 0;
    const CfgBool* b = CfgBools(&n);
    for (int i = 0; i < n; i++) file << b[i].key << "=" << (*b[i].v ? 1 : 0) << "\n";
    const CfgFloat* f = CfgFloats(&n);
    for (int i = 0; i < n; i++) file << f[i].key << "=" << *f[i].v << "\n";
    file.flush();
    const bool ok = file.good();
    file.close();
    return ok;
}

// Lit la config (repli : ancien fichier menu_config.ini) puis applique les
// patchs. Retourne false si aucun fichier n'existe encore.
bool LoadConfig() {
    g_FirstSetupComplete = false;
    std::ifstream file(ConfigPath());
    if (!file.is_open()) {
        ConfigPath();
        file.open(g_cfgDir + "/menu_config.ini");          // ancienne version du menu
        if (!file.is_open()) return false;
    }
    int nb = 0, nf = 0;
    const CfgBool* b = CfgBools(&nb);
    const CfgFloat* fl = CfgFloats(&nf);
    std::string line;
    while (std::getline(file, line)) {
        // Ligne vide / corrompue : std::stof leverait une exception -> ligne ignoree.
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const size_t eq = line.find('=');
        if (eq == std::string::npos || eq == 0) continue;
        const std::string key = line.substr(0, eq);
        float value = 0.0f;
        try { value = std::stof(line.substr(eq + 1)); } catch (...) { continue; }
        if (key == "SetupComplete") {
            g_FirstSetupComplete = (value != 0.0f);
            continue;
        }
        if (key == "Language") {
            selectedLanguage = (int)value;
            if (selectedLanguage < 0 || selectedLanguage >= LANG_COUNT) selectedLanguage = LANG_EN;
            continue;
        }
        if (key == "NeverMiss" || key == "HasCritical") continue;   // features retirees (cf. HiddenFeaturesOff)
        bool done = false;
        for (int i = 0; i < nb && !done; i++) if (key == b[i].key) { *b[i].v = (value != 0.0f); done = true; }
        for (int i = 0; i < nf && !done; i++) if (key == fl[i].key) { *fl[i].v = ImClamp(value, fl[i].lo, fl[i].hi); done = true; }
    }
    file.close();
    // Conserver le menu manipulable apres chargement d'une ancienne config.
    g_MenuScale = ImClamp(g_MenuScale, 0.65f, 1.35f);
    g_LocalSavePriorityLive.store(g_LocalSavePriority);
    ApplyPresets();          // patchs pas encore crees : sans effet, DrawMenu reapplique quand ils le sont
    return true;
}


// Supprime les deux emplacements de config (actuel + ancien fallback).
// Aucune sauvegarde automatique n'est faite tant que l'assistant initial
// n'a pas ete valide a nouveau.
static bool DeleteAndResetMenuConfig() {
    const std::string path = ConfigPath();
    bool ok = (unlink(path.c_str()) == 0 || errno == ENOENT);
    const std::string legacy = g_cfgDir + "/menu_config.ini";
    if (unlink(legacy.c_str()) != 0 && errno != ENOENT) ok = false;
    ResetMenuConfigDefaults();
    return ok;
}

// =====================[MENU RADIAL (appui long)]===================== //
//  Appui LONG sur la bulle (~350 ms sans bouger) -> roue radiale : un segment
//  par page Manager. On glisse le doigt vers un segment (surligne en blanc),
//  on relache dessus -> on ouvre directement cette page. On DISTINGUE :
//    - TAP court            -> ouvre/ferme le menu (comportement existant)
//    - DRAG (bouge vite)    -> deplace la bulle (comportement existant)
//    - APPUI LONG immobile  -> ouvre la roue radiale (nouveau)
//  Le centre (zone morte) = annuler. La nav se fait via g_radialGoto, lu par
//  DrawMenu (bascule sur l'onglet Manager + selectionne le controller).

int g_radialGoto = -1;                 // page Manager demandee (-1 = rien) ; consomme par DrawMenu
static int    g_iconGesture  = 0;      // 0=idle, 1=indecis, 2=drag, 3=radial
static double g_iconPressT   = 0.0;
static ImVec2 g_iconPressPos(0, 0);
static ImVec2 g_radialCenter(0, 0);
static int    g_radialSel    = -1;

// Un segment par page du Game Manager (meme ordre que les pastilles du menu).
// RADIAL_CTRLS donne la page (enum CTRL_*) ; les noms passent par TR() (RadialName).
static const int RADIAL_CTRLS[] = { CTRL_TASK, CTRL_INBOX, CTRL_BACKPACK, CTRL_PETS, CTRL_MERCS, CTRL_EVENTS };
static const char* const RADIAL_ICONS[] = {
    ICON_FA_CLIPBOARD_LIST, ICON_FA_INBOX, ICON_FA_SUITCASE, ICON_FA_PAW, ICON_FA_PERSON_RIFLE, ICON_FA_TROPHY,
};
static const int RADIAL_N = (int)(sizeof(RADIAL_CTRLS) / sizeof(RADIAL_CTRLS[0]));

static const char* RadialName(int i) {
    if (i < 0 || i >= RADIAL_N) return nullptr;
    switch (RADIAL_CTRLS[i]) {
        case CTRL_TASK:      return TR(ctl_task);
        case CTRL_INBOX:     return TR(ctl_inbox);
        case CTRL_BACKPACK:  return TR(ctl_backpack);
        case CTRL_PETS:      return TR(ctl_pets);
        case CTRL_MERCS:     return TR(ctl_mercs);
        case CTRL_EVENTS:    return TR(ctl_events);
        default:             return nullptr;
    }
}
static const float RAD_TAU = 6.2831853f;

// Segment vise par le doigt (-1 si dans la zone morte centrale = annuler).
static int RadialPick(ImVec2 c, ImVec2 f, int n, float innerR) {
    float dx = f.x - c.x, dy = f.y - c.y;
    if (sqrtf(dx*dx + dy*dy) < innerR) return -1;
    float sliceAng = RAD_TAU / (float)n;
    float ang = atan2f(dy, dx) + RAD_TAU * 0.25f;    // haut (top) = 0
    while (ang < 0.0f)       ang += RAD_TAU;
    while (ang >= RAD_TAU)   ang -= RAD_TAU;
    return ((int)floorf(ang / sliceAng + 0.5f)) % n;
}

// Interpolation lineaire de 2 couleurs ImU32 (canal par canal).
static ImU32 RadLerpCol(ImU32 a, ImU32 b, float t) {
    if (t < 0.0f) t = 0.0f; if (t > 1.0f) t = 1.0f;
    int ar = (a >> IM_COL32_R_SHIFT) & 0xFF, ag = (a >> IM_COL32_G_SHIFT) & 0xFF,
        ab = (a >> IM_COL32_B_SHIFT) & 0xFF, aa = (a >> IM_COL32_A_SHIFT) & 0xFF;
    int br = (b >> IM_COL32_R_SHIFT) & 0xFF, bg = (b >> IM_COL32_G_SHIFT) & 0xFF,
        bb = (b >> IM_COL32_B_SHIFT) & 0xFF, ba = (b >> IM_COL32_A_SHIFT) & 0xFF;
    return IM_COL32((int)(ar + (br - ar) * t), (int)(ag + (bg - ag) * t),
                    (int)(ab + (bb - ab) * t), (int)(aa + (ba - aa) * t));
}

// Disque a DEGRADE RADIAL (centre -> bord) via cercles concentriques interpoles.
static void RadialGradientDisc(ImDrawList* dl, ImVec2 c, float rOut, ImU32 colIn, ImU32 colOut, int steps) {
    for (int s = steps; s >= 1; s--) {          // du plus grand (bord) au plus petit (centre)
        float t = (float)s / (float)steps;
        dl->AddCircleFilled(c, rOut * t, RadLerpCol(colIn, colOut, t), 96);
    }
}

// Secteur annulaire (rIn..rOut, a0..a1) rempli. OK pour des secteurs etroits.
static void RadialSector(ImDrawList* dl, ImVec2 c, float rIn, float rOut, float a0, float a1, ImU32 col) {
    dl->PathClear();
    dl->PathArcTo(c, rOut, a0, a1, 20);
    dl->PathArcTo(c, rIn,  a1, a0, 20);
    dl->PathFillConvex(col);
}

// Reste entier sur un ecran etroit, sans devenir minuscule en paysage.
static float RadialOuterRadius(float sc) {
    const ImVec2 d = ImGui::GetIO().DisplaySize;
    return ImClamp(258.0f * sc, 165.0f, ImMax(165.0f, ImMin(d.x, d.y) * 0.40f));
}

static void DrawRadialMenu(ImVec2 c, int sel) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const float sc = g_IconScale;
    const float rOut = RadialOuterRadius(sc), rIn = rOut * 0.305f, rMid = rIn + (rOut - rIn) * 0.58f;
    const int n = RADIAL_N;
    const float slice = RAD_TAU / (float)n;
    const float base = -RAD_TAU * 0.25f - slice * 0.5f; // Tasks en haut, sens horaire.
    const float gap = 0.022f;

    // Voile + anneaux lumineux : lisible sur toutes les cartes du jeu.
    dl->AddRectFilled(ImVec2(0, 0), display, IM_COL32(0, 0, 0, 72));
    for (int k = 4; k >= 1; --k)
        dl->AddCircle(c, rOut + k * 4.0f * sc, IM_COL32(245, 26, 39, 8 + k * 7), 96, 1.3f * sc);
    RadialGradientDisc(dl, c, rOut, IM_COL32(8, 7, 10, 248), IM_COL32(66, 9, 17, 244), 28);
    dl->AddCircle(c, rOut, IM_COL32(255, 47, 57, 235), 96, 2.2f * sc);
    dl->AddCircle(c, rOut + 9.0f * sc, IM_COL32(250, 48, 58, 140), 96, 1.0f * sc);
    for (int t = 0; t < 48; ++t) {
        const float a = (float)t * RAD_TAU / 48.0f;
        const float len = (t % 4 == 0 ? 10.0f : 5.0f) * sc;
        const ImVec2 p0(c.x + cosf(a) * (rOut + 12.0f * sc), c.y + sinf(a) * (rOut + 12.0f * sc));
        const ImVec2 p1(c.x + cosf(a) * (rOut + 12.0f * sc + len), c.y + sinf(a) * (rOut + 12.0f * sc + len));
        dl->AddLine(p0, p1, IM_COL32(255, 55, 64, t % 4 == 0 ? 185 : 78), 1.0f * sc);
    }

    ImFont* font = ImGui::GetFont();
    const float iconSz = 33.0f * sc, labelSz = 12.0f * sc;
    for (int i = 0; i < n; i++) {
        const float a0 = base + i * slice + gap, a1 = base + (i + 1) * slice - gap, ac = base + (i + 0.5f) * slice;
        const bool active = (i == sel);
        RadialSector(dl, c, rIn + 5.0f * sc, rOut - 6.0f * sc, a0, a1,
                     active ? IM_COL32(205, 22, 31, 248) : IM_COL32(15, 10, 14, 232));
        if (active) {
            RadialSector(dl, c, rIn + 8.0f * sc, rOut - 9.0f * sc, a0 + 0.010f, a1 - 0.010f, IM_COL32(252, 47, 55, 72));
            dl->PathClear(); dl->PathArcTo(c, rOut - 5.0f * sc, a0, a1, 24);
            dl->PathStroke(IM_COL32(255, 180, 180, 255), false, 2.0f * sc);
        }
        dl->PathClear(); dl->PathArcTo(c, rOut - 6.0f * sc, a0, a1, 24);
        dl->PathStroke(active ? IM_COL32(255, 80, 88, 255) : IM_COL32(151, 23, 34, 190), false, 1.0f * sc);
        dl->AddLine(ImVec2(c.x + cosf(a0) * (rIn + 5.0f * sc), c.y + sinf(a0) * (rIn + 5.0f * sc)),
                    ImVec2(c.x + cosf(a0) * (rOut - 6.0f * sc), c.y + sinf(a0) * (rOut - 6.0f * sc)),
                    IM_COL32(255, 50, 59, 175), 1.25f * sc);
        const ImVec2 ip(c.x + cosf(ac) * rMid, c.y + sinf(ac) * rMid);
        const char* icon = RADIAL_ICONS[i];
        const ImVec2 isz = font->CalcTextSizeA(iconSz, FLT_MAX, 0.0f, icon);
        const ImU32 col = active ? IM_COL32(255, 255, 255, 255) : IM_COL32(234, 225, 228, 255);
        dl->AddText(font, iconSz, ImVec2(ip.x - isz.x * 0.5f, ip.y - isz.y * 0.5f - 10.0f * sc), col, icon);
        const char* name = RadialName(i);
        const ImVec2 nsz = font->CalcTextSizeA(labelSz, FLT_MAX, 0.0f, name);
        dl->AddText(font, labelSz, ImVec2(ip.x - nsz.x * 0.5f, ip.y + iconSz * 0.48f), col, name);
    }

    // Centre : logo, nom du geste, quatre reperes. Relacher ici annule le choix.
    dl->AddCircleFilled(c, rIn, IM_COL32(16, 6, 10, 252), 80);
    dl->AddCircle(c, rIn, IM_COL32(255, 54, 63, 255), 80, 2.0f * sc);
    dl->AddCircle(c, rIn - 8.0f * sc, IM_COL32(135, 17, 28, 215), 80, 1.0f * sc);
    const float logoR = rIn * 0.48f;
    const GLuint logo = ZukeBR::LogoTexture();
    if (logo) {
        dl->AddImage(ZukeBR::AsImTex(logo), ImVec2(c.x - logoR, c.y - logoR - 10.0f * sc),
                     ImVec2(c.x + logoR, c.y + logoR - 10.0f * sc), ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, 245));
    } else {
        const char* z = "ZUKE BR"; const ImVec2 zsz = font->CalcTextSizeA(18.0f * sc, FLT_MAX, 0.0f, z);
        dl->AddText(font, 18.0f * sc, ImVec2(c.x - zsz.x * 0.5f, c.y - zsz.y * 0.5f - 8.0f * sc), IM_COL32(255, 70, 77, 255), z);
    }
    const char* hub = "QUICK MENU"; const ImVec2 hsz = font->CalcTextSizeA(9.5f * sc, FLT_MAX, 0.0f, hub);
    dl->AddText(font, 9.5f * sc, ImVec2(c.x - hsz.x * 0.5f, c.y + rIn * 0.40f), IM_COL32(238, 224, 226, 235), hub);
    for (int d = 0; d < 4; ++d) dl->AddRectFilled(ImVec2(c.x - 15.0f * sc + d * 9.0f * sc, c.y + rIn * 0.62f),
                                                    ImVec2(c.x - 9.0f * sc + d * 9.0f * sc, c.y + rIn * 0.68f),
                                                    IM_COL32(248, 42, 51, d == 0 ? 255 : 145));

    // Carte de contexte a gauche, masquee sur ecran trop etroit.
    if (sel >= 0 && sel < n && c.x - rOut > 290.0f * sc) {
        const float cw = 248.0f * sc, ch = 132.0f * sc;
        const ImVec2 a(c.x - rOut - cw - 30.0f * sc, c.y - ch * 0.5f), b(a.x + cw, a.y + ch);
        dl->AddRectFilled(a, b, IM_COL32(18, 7, 11, 242), 13.0f * sc);
        dl->AddRect(a, b, IM_COL32(247, 40, 50, 230), 13.0f * sc, 0, 1.8f * sc);
        dl->AddTriangleFilled(ImVec2(b.x + 16.0f * sc, c.y), ImVec2(b.x, c.y - 11.0f * sc), ImVec2(b.x, c.y + 11.0f * sc), IM_COL32(246, 40, 50, 235));
        const char* icon = RADIAL_ICONS[sel];
        dl->AddText(font, 31.0f * sc, ImVec2(a.x + 18.0f * sc, a.y + 20.0f * sc), IM_COL32(255, 67, 75, 255), icon);
        const char* title = RadialName(sel);
        dl->AddText(font, 17.0f * sc, ImVec2(a.x + 62.0f * sc, a.y + 23.0f * sc), IM_COL32(255, 243, 244, 255), title);
        dl->AddLine(ImVec2(a.x + 62.0f * sc, a.y + 53.0f * sc), ImVec2(b.x - 18.0f * sc, a.y + 53.0f * sc), IM_COL32(213, 30, 40, 195), 1.0f * sc);
        dl->AddText(font, 14.0f * sc, ImVec2(a.x + 22.0f * sc, b.y - 29.0f * sc), IM_COL32(255, 57, 66, 255), ICON_FA_ANGLES_RIGHT);
        dl->AddText(font, 13.0f * sc, ImVec2(a.x + 62.0f * sc, b.y - 29.0f * sc), IM_COL32(255, 57, 66, 255), "OPEN");
    }
}

// =============================[ICON]================================== //

void OpenIcon() {
    // Esconde o ícone completamente quando o menu principal estiver aberto
    if (g_ShowMenu) return;

    ImGui::SetNextWindowPos(ImVec2(50, 50), ImGuiCond_FirstUseEver);

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
                             ImGuiWindowFlags_AlwaysAutoResize |
                             ImGuiWindowFlags_NoBackground |
                             ImGuiWindowFlags_NoScrollbar |
                             ImGuiWindowFlags_NoMove;

    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, g_IconAlpha);

    ImGui::Begin("##IconWindow", nullptr, flags);

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0,0));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0,0,0,0));

    float iconSize = 130.0f * g_IconScale;
    ImVec2 sizeVec = ImVec2(iconSize, iconSize);

    // Bouton bulle : le clic n'est plus lu ici (geste gere via IsItemActivated/Active/
    // Deactivated ci-dessous) ; (void) pour eviter -Wunused sous -Werror.
    const ImVec2 bubblePos = ImGui::GetCursorScreenPos();
    (void)ImGui::InvisibleButton("##zk_bubble", sizeVec);

    // Bulle ZUKE BR (reprise de project) : halo rouge pulse + disque sombre + logo.
    // Dessinee sur la BACKGROUND draw-list : le halo deborde de la fenetre sans
    // toucher a la pile de clip. Les IM_COL32 bruts ignorent le style Alpha -> x g_IconAlpha.
    {
        ImDrawList* bdl = ImGui::GetBackgroundDrawList();
        const bool  hov = ImGui::IsItemHovered() || ImGui::IsItemActive();
        const float al  = ImClamp(g_IconAlpha, 0.0f, 1.0f);
        const ImVec2 ctr(bubblePos.x + iconSize * 0.5f, bubblePos.y + iconSize * 0.5f);
        const float rOut  = iconSize * 0.46f;
        const float pulse = 0.5f + 0.5f * sinf((float)ImGui::GetTime() * 2.5f);
        const int layers = hov ? 10 : 7;
        for (int i = layers - 1; i >= 0; --i) {
            const float t = (float)i / (float)(layers - 1);
            const float expand = (14.0f * t + 1.0f + pulse * 4.0f) * g_IconScale;
            const int a = (int)((hov ? 130.0f : 70.0f) * (1.0f - t) * (1.0f - t) * al);
            if (a < 1) continue;
            bdl->AddCircle(ctr, rOut + expand, IM_COL32(246, 30, 45, a), 48, 1.4f);
        }
        bdl->AddCircle(ctr, rOut, IM_COL32(255, 45, 61, (int)(255.0f * al)), 48, 2.4f);
        bdl->AddCircleFilled(ctr, rOut - 4.0f, IM_COL32(20, 7, 11, (int)(240.0f * al)), 48);
        bdl->AddCircleFilled(ctr, rOut - 6.0f, IM_COL32(80, 12, 25, (int)(110.0f * al)), 48);
        const GLuint logo = ZukeBR::LogoTexture();
        if (logo) {
            bdl->AddImage(ZukeBR::AsImTex(logo), ImVec2(bubblePos.x + 4.0f, bubblePos.y + 4.0f),
                          ImVec2(bubblePos.x + iconSize - 4.0f, bubblePos.y + iconSize - 4.0f),
                          ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, (int)(255.0f * al)));
        } else {
            const ImVec2 ts = ImGui::CalcTextSize("ZK");
            bdl->AddText(ImVec2(ctr.x - ts.x * 0.5f, ctr.y - ts.y * 0.5f), IM_COL32(255, 245, 245, (int)(255.0f * al)), "ZK");
        }
    }

    // ── Geste sur la bulle : TAP (toggle) / DRAG (deplacer) / APPUI LONG (roue) ──
    ImGuiIO& io = ImGui::GetIO();
    // La roue radiale s'affiche TOUJOURS au CENTRE de l'ecran (peu importe ou est la bulle).
    g_radialCenter = ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);
    const double LONGPRESS   = 0.35;     // s d'appui immobile -> roue radiale
    const float  DRAG_THRESH = 30.0f;    // px de mouvement avant longpress -> drag
    const float  radInnerR   = RadialOuterRadius(g_IconScale) * 0.305f;

    if (ImGui::IsItemActivated()) {      // debut d'appui
        g_iconGesture = 1;               // indecis
        g_iconPressT  = ImGui::GetTime();
        g_iconPressPos = io.MousePos;
        g_radialSel   = -1;
    }

    if (ImGui::IsItemActive()) {         // maintenu
        float dx = io.MousePos.x - g_iconPressPos.x;
        float dy = io.MousePos.y - g_iconPressPos.y;
        float d2 = dx * dx + dy * dy;
        double held = ImGui::GetTime() - g_iconPressT;
        if (g_iconGesture == 1) {                          // decider drag vs roue
            if (d2 > DRAG_THRESH * DRAG_THRESH)  g_iconGesture = 2;   // a bouge -> drag
            else if (held > LONGPRESS)           g_iconGesture = 3;   // immobile -> roue
        }
        if (g_iconGesture == 2) {                          // DRAG : deplacer la bulle
            ImVec2 delta = io.MouseDelta;
            ImVec2 wp = ImGui::GetWindowPos();
            ImGui::SetWindowPos("##IconWindow", ImVec2(wp.x + delta.x, wp.y + delta.y));
        } else if (g_iconGesture == 3) {                   // ROUE : viser un segment
            g_radialSel = RadialPick(g_radialCenter, io.MousePos, RADIAL_N, radInnerR);
        }
    }

    if (ImGui::IsItemDeactivated()) {    // relache
        if (g_iconGesture == 3) {
            if (g_radialSel >= 0 && g_radialSel < RADIAL_N) { g_ShowMenu = true; g_radialGoto = RADIAL_CTRLS[g_radialSel]; }  // -> page
            // zone morte (-1) = annuler
        } else if (g_iconGesture == 1) {                   // TAP court -> toggle menu
            if (io.MouseDragMaxDistanceSqr[ImGuiMouseButton_Left] < 10.0f) g_ShowMenu = !g_ShowMenu;
        }
        g_iconGesture = 0;
        g_radialSel   = -1;
    }

    if (g_iconGesture == 3) DrawRadialMenu(g_radialCenter, g_radialSel);   // overlay roue

    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar(2);
    ImGui::End();
}


// =============================[LOGIC ICON + MENU]================================== //

void UpdateUnionRect() {
    float min_x = 10000.0f, min_y = 10000.0f;
    float max_x = -10000.0f, max_y = -10000.0f;
    bool active = false;

    ImGuiContext* G = ImGui::GetCurrentContext();
    if (!G) return;

    // Percorre as janelas ativas do ImGui
    for (int i = 0; i < G->Windows.Size; i++) {
        ImGuiWindow* win = G->Windows[i];
        if (!win || !win->Active || win->Hidden) continue;

        // Se o menu principal está fechado, calcula a hitbox apenas do ícone
        if (!g_ShowMenu) {
            if (strcmp(win->Name, "##IconWindow") != 0) {
                continue;
            }
        }

        active = true;
        if (win->Pos.x < min_x) min_x = win->Pos.x;
        if (win->Pos.y < min_y) min_y = win->Pos.y;
        if (win->Pos.x + win->Size.x > max_x) max_x = win->Pos.x + win->Size.x;
        if (win->Pos.y + win->Size.y > max_y) max_y = win->Pos.y + win->Size.y;
    }

    // Se o menu radial estiver aberto (g_iconGesture == 3), expande o retângulo
    // de toque para que a camada nativa capture os gestos ao redor do centro da tela.
    if (g_iconGesture == 3) {
        float r = RadialOuterRadius(g_IconScale) + 32.0f * g_IconScale;
        if (g_radialCenter.x - r < min_x) min_x = g_radialCenter.x - r;
        if (g_radialCenter.y - r < min_y) min_y = g_radialCenter.y - r;
        if (g_radialCenter.x + r > max_x) max_x = g_radialCenter.x + r;
        if (g_radialCenter.y + r > max_y) max_y = g_radialCenter.y + r;
        active = true;
    }

    // Atualiza as variáveis globais da Union Rect
    if (active) {
        g_UnionX = (int)min_x;
        g_UnionY = (int)min_y;
        g_UnionW = (int)(max_x - min_x);
        g_UnionH = (int)(max_y - min_y);
    } else {
        g_UnionW = 0; 
        g_UnionH = 0;
    }
}


// ============================= [LOGICA Auto Scale Imgui DPI] ================================== //

// (g_userScaled est defini plus haut, a cote de g_MenuScale : LoadConfig s'en sert.)

void UpdateMobileScale() {
    // Tant que l'utilisateur n'a pas redimensionne a la main, on suit le DPI.
    // Des qu'il redimensionne (g_userScaled), g_MenuScale est GELE a sa valeur.
    //  (DPI = valeur en cache lue par hack_thread : plus d'appel a une methode du
    //   jeu depuis le thread GL a chaque frame.)
    if (!g_userScaled && g_ScreenDpi > 1.0f) {
        const float rawScale = g_ScreenDpi / 160.0f;
        // Un facteur DPI seul devient excessif en paysage : le menu est deja
        // contraint a 90 % de la hauteur mais ses lignes continuaient a grossir.
        // On borne donc l'auto-scale par l'espace vertical reel disponible.
        float target = 1.0f + (rawScale - 1.0f) * 0.35f;
        const ImGuiViewport* vp = ImGui::GetMainViewport();
        if (vp && vp->WorkSize.y > 0.0f)
            target = ImMin(target, (vp->WorkSize.y * 0.90f) / 640.0f);
        g_MenuScale = ImClamp(target, 0.60f, 1.35f);
    }

    // Texte, espacement et widgets sont redimensionnes ensemble. Le facteur
    // relatif evite de multiplier la taille plusieurs fois a chaque frame.
    g_MenuScale = ImClamp(g_MenuScale, 0.65f, 1.35f);
    ImGui::GetIO().FontGlobalScale = g_MenuScale;
    static ImGuiContext* scaledContext = nullptr;
    static float lastScale = 1.0f;
    const ImGuiContext* ctx = ImGui::GetCurrentContext();
    if (ctx != scaledContext) {
        scaledContext = ImGui::GetCurrentContext();
        lastScale = 1.0f;
    }
    if (fabsf(lastScale - g_MenuScale) > 0.0005f) {
        ImGuiStyle& style = ImGui::GetStyle();
        style.ScaleAllSizes(g_MenuScale / lastScale);
        lastScale = g_MenuScale;
        style.ItemSpacing.y = 6.0f * g_MenuScale;
        style.FramePadding.y = 4.0f * g_MenuScale;
    }
}

// =============================================================== //


ImFont *SmallFont;
ImFont *BoldFont;
ImFont* GetSmallFont();
ImFont* GetBoldFont();
void SetSmallFont(ImFont* font);
void SetBoldFont(ImFont* font);

ImFont *GetSmallFont() {
    return SmallFont;
}

ImFont *GetBoldFont() {
    return BoldFont;
}

void SetSmallFont(ImFont * font) {
    SmallFont = font;
}

void SetBoldFont(ImFont * font) {
    BoldFont = font;
}

// ============================================================================= //
