#pragma once
// ZUKE BR - Diagnostic LOCAL en lecture seule. Ne lit ni ne modifie les
// statuts serveur, et n'ecrit aucune valeur dans le jeu ou sa sauvegarde.
// Les collections verifiees sont celles effectivement chargees en memoire.
#include <atomic>
#include <mutex>
#include <unordered_set>
#include <unordered_map>
#include <vector>
#include <string>
#include <cstdio>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cerrno>
#include <ctime>
#include <cctype>

// SELECTEUR DE SAUVEGARDE LOCALE : strictement limite au choix de la
// sauvegarde, sans toucher aux requetes, aux tokens ni aux verifications.
// Signatures confirmees dans le dump IL2CPP 2026-10-20 :
// static IDictionary<string,object> SelectNewestSave(local, server).
static std::atomic<int> g_diagLocalHook{0}; // 0 non tente, 1 actif, -1 indisponible
static std::atomic<unsigned> g_diagLocalChosen{0};
static void* (*g_diagOrigSelectNewest)(void*, void*, void*) = nullptr;
static void* DiagSelectNewestHook(void* local, void* server, void* methodInfo) {
    if (g_LocalSavePriorityLive.load() && local) {
        g_diagLocalChosen.fetch_add(1);
        return local;
    }
    if (g_diagOrigSelectNewest) return g_diagOrigSelectNewest(local, server, methodInfo);
    return local ? local : server; // uniquement si le trampoline est absent
}
static void DiagInstallLocalPriorityHook() {
    const char* image = "Client.dll";
    const char* nameSpace = "Assets.Core.Manager";
    const char* klass = "PlayerLoader";
    void* origin = Il2CppGetMethodOffset(image, nameSpace, klass, "SelectNewestSave", 2);
    if (origin && DobbyHook(origin, (void*)DiagSelectNewestHook,
                             (void**)&g_diagOrigSelectNewest) == 0 && g_diagOrigSelectNewest) {
        g_diagLocalHook.store(1);
    } else {
        g_diagLocalHook.store(-1);
    }
}
// Une activation n'est permise qu'apres la creation d'une copie locale.
static std::atomic<bool> g_diagLocalEnablePending{false};
static bool g_diagLocalRiskAcknowledged = false;
static std::atomic<int> g_diagStage{0};  // scan automatique APRES la premiere attache IL2CPP; jamais avant
static std::atomic<int> g_diagSeq{0};
static std::mutex g_diagProfileMtx;
// Donnees NON SENSIBLES seulement : pas de jeton, cle d'authentification,
// reponse serveur ou contenu brut de sauvegarde.
struct DiagProfile {
    std::string nickname, serverName, uid, location, lastLocation;
    bool playerReady = false, contextReady = false;
    bool localDataReady = false, loadedDataReady = false, migratedDataReady = false;
    bool character = false, lastDeadCharacter = false, inventory = false, inbox = false;
    bool pets = false, storages = false, progression = false, resources = false;
    bool quest = false, collections = false, globalMap = false, lastSaveModel = false;
    bool loadCompleted = false, locationManager = false;
    bool healthAvailable = false; int health = 0;
};
static DiagProfile g_diagProfile;
static void DiagCaptureProfile(void* gameManager) {
    DiagProfile info;
    if (!gameManager) return;
    // Tous les getters du jeu sont lus UNIQUEMENT sur GameManager.Update.
    void* ctx = Il2CppCallPtrGetter(gameManager, "get_Context");
    info.contextReady = ctx != nullptr;
    // Bool retourne une valeur boxee : le lire sans faire croire qu'un objet existe.
    bool loadOk = false;
    void* loadBox = Il2CppInvokeSafeRet(gameManager, "get_LoadCompleted", 0, nullptr, &loadOk);
    if (loadOk && loadBox) info.loadCompleted = *(uint8_t*)((char*)loadBox + 0x10) != 0;
    if (ctx) {
        info.localDataReady = Il2CppCallPtrGetter(ctx, "get_BaseRawData") != nullptr;
        info.loadedDataReady = Il2CppCallPtrGetter(ctx, "get_PlayerLoadedData") != nullptr;
        info.migratedDataReady = Il2CppCallPtrGetter(ctx, "get_PlayerMigratedData") != nullptr;
    }
    void* player = Il2CppCallPtrGetter(gameManager, "get_Player");
    if (player) {
        info.playerReady = true;
        info.nickname = IcnReadStrU8(Il2CppCallPtrGetter(player, "get_Name"));
        info.serverName = IcnReadStrU8(Il2CppCallPtrGetter(player, "get_ServerName"));
        info.uid = IcnReadStrU8(Il2CppCallPtrGetter(player, "get_Uid"));
        void* character = Il2CppCallPtrGetter(player, "get_Character");
        info.character = character != nullptr;
        if (character) {
            bool healthOk = false;
            void* healthBox = Il2CppInvokeSafeRet(character, "get_Health", 0, nullptr, &healthOk);
            if (healthOk && healthBox) {
                info.health = *(int*)((char*)healthBox + 0x10);
                info.healthAvailable = true;
            }
        }
        info.lastDeadCharacter = Il2CppCallPtrGetter(player, "get_LastDeadCharacter") != nullptr;
        info.collections = Il2CppCallPtrGetter(player, "get_Collections") != nullptr;
        info.globalMap = Il2CppCallPtrGetter(player, "get_GlobalMapMovement") != nullptr;
        info.quest = Il2CppCallPtrGetter(player, "get_QuestsCollection") != nullptr;
        info.lastSaveModel = Il2CppCallPtrGetter(player, "get_LastSaveTs") != nullptr;
        info.inventory = Il2CppCallPtrGetter(player, "get_PlayerInventories") != nullptr;
        info.inbox = Il2CppCallPtrGetter(player, "get_ShopInbox") != nullptr;
        info.pets = Il2CppCallPtrGetter(player, "get_DogsModel") != nullptr;
        info.storages = Il2CppCallPtrGetter(player, "get_PlayerStorages") != nullptr;
        info.progression = Il2CppCallPtrGetter(player, "get_Versions") != nullptr;
        info.resources = Il2CppCallPtrGetter(player, "get_Resources") != nullptr;
    }
    void* loc = Il2CppCallPtrGetter(gameManager, "get_LocationsManager");
    info.locationManager = loc != nullptr;
    if (loc) {
        info.location = IcnReadStrU8(Il2CppCallPtrGetter(loc, "GetCurrentLocationId"));
        void* last = Il2CppCallPtrGetter(loc, "get_LastVisitedLocation");
        if (last) info.lastLocation = IcnReadStrU8(Il2CppCallPtrGetter(last, "get_Id"));
    }
    std::lock_guard<std::mutex> lock(g_diagProfileMtx);
    g_diagProfile = std::move(info);
}

// Actions de la page Diagnostic : demandes depuis ImGui, execution UNIQUEMENT
// sur GameManager.Update. Le moteur de sauvegarde du jeu n'est jamais patche.
static std::atomic<bool> g_diagLinkWanted{false};
static std::atomic<bool> g_diagBackupWanted{false};
static std::atomic<int> g_diagLinkResult{0};  // 0 aucun, 1 lance, 2 interface absente, 3 jeu pas charge, 4 erreur
static std::atomic<int> g_diagBackupResult{0}; // 0 aucun, 1 fait, 2 aucun fichier, 3 erreur
static std::mutex g_diagBackupMtx;
static std::string g_diagBackupInfo;

static bool DiagSuffix(const std::string& s, const char* suffix) {
    const size_t n = strlen(suffix);
    return s.size() >= n && s.compare(s.size() - n, n, suffix) == 0;
}
static bool DiagIsSaveFile(const std::string& name) {
    std::string lo = name;
    for (char& c : lo) c = (char)std::tolower((unsigned char)c);
    // N'inclure ni jetons, ni fichiers d'authentification, ni metadata IL2CPP.
    if (lo.find("auth") != std::string::npos || lo.find("token") != std::string::npos ||
        lo.find("credential") != std::string::npos || lo.find("login") != std::string::npos ||
        lo.find("identity") != std::string::npos || lo.find("metadata") != std::string::npos)
        return false;
    return DiagSuffix(lo, ".sdat") || DiagSuffix(lo, ".fdat") ||
           DiagSuffix(lo, ".sav") || DiagSuffix(lo, ".save") || DiagSuffix(lo, ".blob");
}
static bool DiagCopyFile(const std::string& src, const std::string& dst, size_t limit, size_t& copied) {
    copied = 0;
    struct stat st{};
    if (lstat(src.c_str(), &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0 ||
        (uint64_t)st.st_size > (uint64_t)limit) return false;
    FILE* in = fopen(src.c_str(), "rb");
    if (!in) return false;
    FILE* out = fopen(dst.c_str(), "wb");
    if (!out) { fclose(in); return false; }
    char buf[16384]; bool ok = true; size_t n;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (copied + n > limit || fwrite(buf, 1, n, out) != n) { ok = false; break; }
        copied += n;
    }
    if (ferror(in)) ok = false;
    if (fflush(out) != 0) ok = false;
    fclose(out); fclose(in);
    if (!ok || copied != (size_t)st.st_size) { unlink(dst.c_str()); return false; }
    return true;
}
static std::string DiagGetSaveRoot() {
    // Methode OFFICIELLE SaveRootPath.Get du jeu (pas de chemin Android forge).
    const char* image = Il2CppFindImageOfClass("Assets.Core.Helpers", "SaveRootPath");
    if (!image) return {};
    void* mi = Il2CppGetMethod(image, "Assets.Core.Helpers", "SaveRootPath", "Get", 0);
    if (!mi) return {};
    bool ok = false;
    const std::string root = IcnReadStrU8(Il2CppInvokeSafeMi(nullptr, mi, nullptr, &ok));
    if (!ok || root.empty() || root[0] != '/' || root.size() > 768 ||
        root.find("..") != std::string::npos) return {};
    return root;
}
static void DiagBackupSaveFiles() {
    const std::string root = DiagGetSaveRoot();
    int result = 3;
    std::string msg;
    if (root.empty()) { msg = "SaveRootPath inaccessible ou non reconnu."; }
    else {
        DIR* d = opendir(root.c_str());
        if (!d) { msg = "Le chemin de sauvegarde du jeu n'est pas un dossier accessible."; }
        else {
            std::string backupDir = root + "/ZukeBR_LocalBackups";
            // Un seul dossier reserve aux copies, jamais aux donnees actives.
            struct stat st{};
            if ((mkdir(backupDir.c_str(), 0700) == 0 ||
                 (lstat(backupDir.c_str(), &st) == 0 && S_ISDIR(st.st_mode))) &&
                backupDir.size() < 850) {
                backupDir += "/copy_" + std::to_string((long long)time(nullptr));
                if (mkdir(backupDir.c_str(), 0700) == 0) {
                    int files = 0; size_t bytes = 0; const size_t cap = 64u*1024u*1024u;
                    struct dirent* de;
                    while ((de = readdir(d)) && files < 80 && bytes < cap) {
                        const std::string name(de->d_name);
                        if (!DiagIsSaveFile(name) || name.find('/') != std::string::npos) continue;
                        size_t one = 0;
                        if (DiagCopyFile(root + "/" + name, backupDir + "/" + name, cap - bytes, one)) {
                            files++; bytes += one;
                        }
                    }
                    if (files > 0) {
                        result = 1;
                        msg = "Copie locale : " + std::to_string(files) + " fichier(s), " +
                              std::to_string(bytes / 1024) + " Kio. Dossier ZukeBR_LocalBackups.";
                    } else { result = 2; msg = "Aucun fichier de sauvegarde reconnu. Aucun original modifie."; }
                } else msg = "Impossible de creer le dossier de copie (permissions/nom existant).";
            } else msg = "Impossible de creer le dossier prive de copies.";
            closedir(d);
        }
    }
    { std::lock_guard<std::mutex> lock(g_diagBackupMtx); g_diagBackupInfo = std::move(msg); }
    g_diagBackupResult = result;
    // Activer uniquement si la copie des donnees a REUSSI.
    if (g_diagLocalEnablePending.exchange(false) && result == 1) {
        g_LocalSavePriority = true;
        g_LocalSavePriorityLive.store(true);
        SaveConfig();
    }
}
static void DiagTryOfficialKefirLink(void* gameManager) {
    // La liaison effective passe par les dialogues authentiques du jeu.
    // Ne jamais generer, capturer ou soumettre de JWT depuis le mod.
    bool ok = false;
    void* loadedBox = Il2CppInvokeSafeRet(gameManager, "get_LoadCompleted", 0, nullptr, &ok);
    if (!ok || !loadedBox || *(uint8_t*)((char*)loadedBox + 0x10) == 0) {
        g_diagLinkResult = 3; return;
    }
    const char* img = Il2CppFindImageOfClass("Assets.Core.Game.Dialogs.Auth", "KefirIdConnectController");
    if (!img) { g_diagLinkResult = 2; return; }
    const std::vector<void*> controllers = Il2CppFindObjects(img, "Assets.Core.Game.Dialogs.Auth", "KefirIdConnectController");
    for (void* controller : controllers) {
        if (!controller || (uintptr_t)controller < 0x10000u) continue;
        if (Il2CppInvokeSafe0(controller, "LinkKefirId")) {
            g_diagLinkResult = 1; return;
        }
    }
    g_diagLinkResult = 2;
}

// Appelé UNIQUEMENT depuis GameManager.Update (thread du jeu). Les 4 scans
// sont volontairement repartis sur trois ticks pour limiter les freezes.
void DiagGameTick(void* gameManager) {
    if (g_diagLinkWanted.exchange(false)) DiagTryOfficialKefirLink(gameManager);
    if (g_diagBackupWanted.exchange(false)) DiagBackupSaveFiles();
    const int stage = g_diagStage.load();
    if (stage == 0) {
        DiagCaptureProfile(gameManager);
        g_diagStage = 1;
    } else if (stage == 1) {
        if (!g_ibWorking.load() && g_ibPendKind == 0) {
            InboxResolveMethods();
            InboxBuildView();
        }
        g_diagStage = 2;
    } else if (stage == 2) {
        if (g_bpInit && g_bpOp == BP_NONE && !g_bpWorking.load()) BpBuildSnapshot();
        g_diagStage = 3;
    } else if (stage == 3) {
        if (pet_init && pet_pend == 0 && cat_pend == 0) PetFind();
        g_diagStage = -1;
        g_diagSeq.fetch_add(1);
    }
}

struct DiagFinding { int severity; std::string text; }; // 1 avertissement, 2 anomalie
struct DiagReport {
    int inbox = 0, backpack = 0, pets = 0, inventories = 0;
    int notes = 0, warnings = 0, errors = 0;
    bool inboxLoaded = false, bpLoaded = false, petsLoaded = false, catalogLoaded = false;
    std::vector<DiagFinding> findings;
};
static DiagReport g_diagReport;
static int g_diagLastSeq = -1;

// Peu de champs (libelles de page), traduction directe dans les 7 langues.
struct DiagLabels {
    const char* title; const char* scan; const char* scanning; const char* state;
    const char* notVerified; const char* localOnly; const char* inbox;
    const char* backpack; const char* dogs; const char* anomalies;
    const char* noProblems; const char* incomplete; const char* details;
};
static const DiagLabels kDiagLabels[LANG_COUNT] = {
    {"Diagnostico da conta", "Analisar novamente", "Analise em andamento...", "Flag de trapaça (servidor)", "Nao verificavel", "Somente dados locais visiveis; nenhuma garantia sobre o servidor.", "Itens na Inbox", "Itens no inventario aberto", "Caes", "Alertas", "Nenhuma anomalia detectada nos dados analisados.", "Dados parciais: abra Inbox, Backpack e Pets para mais detalhes.", "Verificacoes"},
    {"Save diagnostics", "Scan again", "Scanning...", "Cheater flag (server)", "Not verifiable", "Read-only local data; does not establish server account status.", "Inbox items", "Open inventory items", "Dogs", "Warnings", "No anomalies found in the data inspected.", "Partial coverage: open Inbox, Backpack and Pets to load their data.", "Checks"},
    {"Diagnostica salvataggio", "Analizza di nuovo", "Analisi in corso...", "Segnalazione cheat (server)", "Non verificabile", "Solo dati locali; nessuna garanzia sullo stato server.", "Oggetti Inbox", "Oggetti inventario aperto", "Cani", "Avvisi", "Nessuna anomalia nei dati analizzati.", "Dati parziali: apri Inbox, Zaino e Animali.", "Controlli"},
    {"Diagnostico de guardado", "Analizar otra vez", "Analizando...", "Marca de trampas (servidor)", "No verificable", "Solo datos locales visibles; no confirma el estado del servidor.", "Objetos Inbox", "Objetos del inventario abierto", "Perros", "Avisos", "Sin anomalias en los datos analizados.", "Datos parciales: abre Inbox, Mochila y Mascotas.", "Comprobaciones"},
    {"Диагностика сохранения", "Проверить ещё раз", "Проверка...", "Флаг читера (сервер)", "Нельзя проверить", "Только локальные данные; статус сервера неизвестен.", "Предметы Inbox", "Предметы открытого инвентаря", "Собаки", "Предупреждения", "Аномалий в проверенных данных нет.", "Данные неполные: откройте Inbox, рюкзак и питомцев.", "Проверки"},
    {"Diagnostik save", "Pindai lagi", "Memindai...", "Flag cheat (server)", "Tidak dapat diverifikasi", "Hanya data lokal; status server tidak diketahui.", "Item Inbox", "Item inventaris terbuka", "Anjing", "Peringatan", "Tidak ada anomali pada data yang diperiksa.", "Data sebagian: buka Inbox, Backpack dan Pets.", "Pemeriksaan"},
    {"Diagnostic sauvegarde", "Analyser à nouveau", "Analyse en cours...", "Statut cheater (serveur)", "Non vérifiable", "Lecture seule des données locales : aucun accès au statut de ton compte sur le serveur.", "Objets Inbox", "Objets de l'inventaire ouvert", "Chiens", "Alertes", "Aucune anomalie détectée dans les données examinées.", "Analyse partielle : ouvre Inbox, Backpack et Pets pour charger davantage de données.", "Vérifications"}
};
static const DiagLabels& DiagL() { return kDiagLabels[ImClamp(selectedLanguage, 0, LANG_COUNT-1)]; }

static void DiagAdd(DiagReport& d, int sev, const std::string& msg) {
    if (d.findings.size() >= 100) return; // ne pas geler l'interface
    d.findings.push_back({sev, msg});
    if (sev >= 2) ++d.errors; else ++d.warnings;
}
static void DiagBuildReport() {
    DiagReport r;
    std::vector<IbItem> inbox;
    std::vector<BpRow> backpack;
    std::vector<BpInvEntry> inventories;
    std::vector<PetRow> pets;
    {
        std::lock_guard<std::mutex> lock(g_ibViewMtx);
        inbox = g_ibViewBack;
        // Une analyse terminee ne signifie pas que l'Inbox a ete initialisee.
        r.inboxLoaded = g_ibViewInit || !inbox.empty();
    }
    {
        std::lock_guard<std::mutex> lock(g_bpMtx);
        backpack = g_bpRowsBack;
        inventories = g_bpInvsBack;
        r.bpLoaded = g_bpInit && !inventories.empty();
    }
    {
        std::lock_guard<std::mutex> lock(pet_mtx);
        pets = g_petBack;
        r.petsLoaded = pet_init;
    }
    r.inbox = (int)inbox.size();
    r.backpack = (int)backpack.size();
    r.inventories = (int)inventories.size();
    r.pets = (int)pets.size();
    std::unordered_set<std::string> known(g_ibItemIds.begin(), g_ibItemIds.end());
    r.catalogLoaded = !known.empty();
    for (const IbItem& x : inbox) {
        if (x.stackId.empty()) DiagAdd(r, 2, "Inbox: identifiant d'objet vide");
        if (x.count <= 0) DiagAdd(r, 2, "Inbox: quantité nulle ou négative : " + x.stackId);
        if (x.count > 999999) DiagAdd(r, 1, "Inbox: quantité très élevée : " + x.stackId);
        if (r.catalogLoaded && !x.stackId.empty() && !known.count(x.stackId)) DiagAdd(r, 1, "Inbox: objet absent du catalogue local : " + x.stackId);
    }
    std::unordered_set<std::string> seenCells;
    for (const BpRow& x : backpack) {
        if (x.itemId.empty()) DiagAdd(r, 2, "Backpack: identifiant d'objet vide");
        if (x.amount <= 0) DiagAdd(r, 2, "Backpack: quantité nulle ou négative : " + x.itemId);
        if (x.amount > 999999) DiagAdd(r, 1, "Backpack: quantité très élevée : " + x.itemId);
        if (r.catalogLoaded && !x.itemId.empty() && !known.count(x.itemId)) DiagAdd(r, 1, "Backpack: objet absent du catalogue local : " + x.itemId);
        char unique[128]; snprintf(unique, sizeof(unique), "%p/%d", x.inv, x.cellIndex);
        if (!seenCells.insert(unique).second) DiagAdd(r, 1, "Backpack: case d'inventaire référencée plusieurs fois");
    }
    for (const BpInvEntry& x : inventories) {
        if (x.total < 0 || x.cells < 0 || x.cells > x.total)
            DiagAdd(r, 2, "Backpack: compteur de cases incohérent : " + x.name);
    }
    std::unordered_set<int> dogUids;
    for (const PetRow& p : pets) {
        if (p.uid != 0 && !dogUids.insert(p.uid).second) DiagAdd(r, 1, "Chiens: identifiant répété dans la vue");
        if (p.perks < 0 || p.perks > 4) DiagAdd(r, 1, "Chien: nombre de perks inhabituel (" + std::to_string(p.perks) + ")");
        if (p.rank < 0 || p.rank > PET_RANK_MAX) DiagAdd(r, 1, "Chien: rang hors de la plage attendue");
    }
    g_diagReport = std::move(r);
}

static void DrawSaveDiagnostics() {
    using namespace ZukeBR;
    const float s = S();
    const DiagLabels& l = DiagL();
    BeginBox("##diag_page", 1);
    Header(ICON_FA_SHIELD_HALVED, l.title);
    Note(l.localOnly);
    const bool scanRunning = g_diagStage.load() >= 0;
    if (Btn(l.scan, ImVec2(-1.0f, 0.0f), BTN_PRIMARY, !scanRunning)) {
        g_diagStage = 0;
    }
    if (scanRunning) Note(l.scanning);
    if (g_diagLastSeq != g_diagSeq.load()) {
        g_diagLastSeq = g_diagSeq.load();
        DiagBuildReport();
    }
    RowSeparator();
    DiagProfile profile;
    { std::lock_guard<std::mutex> lock(g_diagProfileMtx); profile = g_diagProfile; }
    Header(ICON_FA_USER, selectedLanguage == LANG_FR ? "Profil et sauvegarde" : "Player and save profile");
    Note(selectedLanguage == LANG_FR
        ? "Lecture du joueur charge, sans toucher a sa sauvegarde ou a la synchronisation."
        : "Read-only loaded-player snapshot. No save or sync changes.");
    auto diagValue = [&](const char* label, const std::string& value) {
        ImGui::TextColored(ColMuted(), "%s", label); ImGui::SameLine();
        ImGui::TextWrapped("%s", value.empty() ? "Indisponible" : value.c_str());
    };
    diagValue(selectedLanguage == LANG_FR ? "Pseudo :" : "Nickname:", profile.nickname);
    diagValue("ServerName :", profile.serverName);
    diagValue(selectedLanguage == LANG_FR ? "Zone actuelle :" : "Current location:", profile.location);
    diagValue(selectedLanguage == LANG_FR ? "Derniere zone :" : "Last visited location:", profile.lastLocation);
    // UID affiche dans l'interface seulement, jamais dans les logs ni les exports.
    diagValue("UID :", profile.uid);
    if (profile.healthAvailable) ImGui::Text("Vie du personnage : %d", profile.health);
    else Note("Vie indisponible : personnage non initialise ou getter absent.");
    ImGui::Spacing();
    const struct { const char* name; bool ready; } checks[] = {
        {"Jeu entierement charge", profile.loadCompleted},
        {"Contexte du jeu", profile.contextReady},
        {"Donnees locales chargees", profile.localDataReady},
        {"Donnees joueur chargees", profile.loadedDataReady},
        {"Donnees migrees", profile.migratedDataReady},
        {"Joueur", profile.playerReady}, {"Personnage", profile.character},
        {"Dernier personnage mort", profile.lastDeadCharacter},
        {"Inventaires", profile.inventory}, {"Inbox", profile.inbox},
        {"Chiens", profile.pets}, {"Stockages", profile.storages},
        {"Progression / versions", profile.progression}, {"Quetes", profile.quest},
        {"Collections", profile.collections}, {"Carte globale", profile.globalMap},
        {"Gestionnaire des lieux", profile.locationManager},
        {"Modele de derniere sauvegarde", profile.lastSaveModel},
        {"Ressources", profile.resources}
    };
    for (const auto& c : checks) {
        ImGui::TextColored(c.ready ? ColGood() : ColWarn(), "%s", c.ready ? ICON_FA_CHECK : ICON_FA_CIRCLE_INFO);
        ImGui::SameLine(); ImGui::Text("%s", c.name);
    }
    ImGui::Spacing();
    Header(ICON_FA_CLOUD, "Sauvegarde locale et Kefir ID");
    Note(selectedLanguage == LANG_FR
        ? "Le jeu decide entre sauvegarde locale et serveur. Rien ici ne force le choix ni l'envoi au serveur."
        : "The game resolves local/server saves. This panel never overrides that decision.");
    Note(selectedLanguage == LANG_FR
        ? "Liaison via le vrai dialogue Kefir ID du jeu (aucun mot de passe ni jeton dans ZUKE BR)."
        : "Uses the game's official Kefir ID dialog; no password or token enters ZUKE BR.");
    if (Btn("Lier Kefir ID (officiel)###diag_kefir", ImVec2(-1.0f, 0.0f), BTN_PRIMARY,
            profile.loadCompleted && !g_diagLinkWanted.load())) {
        g_diagLinkResult = 0; g_diagLinkWanted = true;
    }
    switch (g_diagLinkResult.load()) {
      case 1: Note("Dialogue Kefir demande. Termine la connexion dans le jeu."); break;
      case 2: Note("Controleur officiel absent : ouvre les Parametres du jeu, puis Connexion/Kefir ID."); break;
      case 3: Note("Jeu non charge : impossible de demarrer la liaison en securite."); break;
      case 4: Note("Erreur du controleur Kefir ID."); break;
      default: break;
    }
    ImGui::Spacing();
    Header(ICON_FA_FOLDER_OPEN, "Copie de secours locale");
    Note("Copie des fichiers de sauvegarde identifies par le jeu, sans modifier les originaux."
         " Ce n'est pas un mode hors-ligne et cela ne bloque PAS la synchronisation serveur."
         " Pas de restauration automatique.");
    if (Btn("Creer une copie locale###diag_backup", ImVec2(-1.0f, 0.0f), BTN_SECONDARY,
            !g_diagBackupWanted.load())) {
        g_diagBackupResult = 0; g_diagBackupWanted = true;
    }
    if (g_diagBackupResult.load() != 0) {
        std::string info;
        { std::lock_guard<std::mutex> lock(g_diagBackupMtx); info = g_diagBackupInfo; }
        if (!info.empty()) Note(info.c_str());
    }
    ImGui::Spacing();
    Header(ICON_FA_SHIELD_HALVED, selectedLanguage == LANG_FR
        ? "Priorite locale (experimental)" : "Local-save priority (experimental)");
    Note(selectedLanguage == LANG_FR
        ? "Selectionne la sauvegarde locale lorsqu'elle existe, lors d'un PROCHAIN appel du selecteur du jeu."
          " N'empeche pas la connexion ni les controles du serveur."
          " Les envois serveur restent geres par le jeu."
        : "Prefer local data on the NEXT game save-selection call."
          " It does not disable server auth, checks, or cloud uploads.");
    if (g_diagLocalHook.load() != 1) {
        ImGui::TextColored(ColWarn(), "%s", selectedLanguage == LANG_FR
            ? "Selecteur indisponible : aucune priorite locale ne peut etre garantie."
            : "Save selector hook unavailable: local selection cannot be guaranteed.");
    }
    if (g_LocalSavePriority) {
        ImGui::TextColored(ColWarn(), "%s", "Priorite locale ACTIVE (pas de desynchronisation complete)");
        if (Btn("Desactiver la priorite locale###diag_localoff", ImVec2(-1.0f, 0.0f), BTN_SECONDARY)) {
            g_LocalSavePriority = false;
            g_LocalSavePriorityLive.store(false);
            SaveConfig();
        }
    } else {
        ImGui::Checkbox("Je comprends : risque de conflit de progression###diag_localack",
                        &g_diagLocalRiskAcknowledged);
        if (Btn("Copier puis preferer la save locale###diag_localon", ImVec2(-1.0f, 0.0f), BTN_PRIMARY,
                g_diagLocalRiskAcknowledged && !g_diagBackupWanted.load() &&
                !g_diagLocalEnablePending.load() && g_diagLocalHook.load() == 1)) {
            g_diagBackupResult = 0;
            g_diagLocalEnablePending = true;
            g_diagBackupWanted = true;
        }
        if (g_diagLocalEnablePending.load()) Note("Copie de securite demandee avant activation...");
    }
    ImGui::TextColored(ColMuted(), "Selecteur : %s  |  choix locaux : %u",
                       g_diagLocalHook.load() == 1 ? "actif" : "indisponible",
                       g_diagLocalChosen.load());
    Note("Le hook est pose apres ouverture du menu : il ne peut pas annuler un choix serveur DEJA effectue."
         " Ne remplace PAS la sauvegarde serveur et ne permet PAS de jouer hors ligne.");
    ImGui::Spacing();
    Header(ICON_FA_SUITCASE, "Backpack / recherche du blocage");
    if (profile.inventory && !g_diagReport.bpLoaded)
        Note("Le modele d'inventaire du joueur existe, mais l'inventaire actif n'est pas ouvert."
             " Un compteur Backpack a zero ne prouve pas que le sac est vide.");
    else if (!profile.inventory)
        Note("Le modele PlayerInventories n'est pas charge. Un diagnostic d'objets du sac est impossible a ce stade.");
    else Note("Modele Backpack disponible ; consulte la page Backpack pour analyser les cases.");
    if (!profile.location.empty()) {
        ImGui::TextColored(ColMuted(), "Zone enregistree : %s", profile.location.c_str());
    } else Note("Zone inconnue : impossible de determiner un point de teleportation sur ce chargement.");
    Note("Mort forcee / teleportation pendant EngineInitializationStep : desactivees pour proteger la sauvegarde.");
    RowSeparator();
    Label(l.state);
    ImGui::SameLine();
    ImGui::TextColored(ColWarn(), "%s", l.notVerified);
    ImGui::Spacing();
    ImGui::Text("%s : %d", l.inbox, g_diagReport.inbox);
    ImGui::Text("%s : %d", l.backpack, g_diagReport.backpack);
    ImGui::Text("%s : %d", l.dogs, g_diagReport.pets);
    if (!g_diagReport.inboxLoaded || !g_diagReport.bpLoaded || !g_diagReport.petsLoaded)
        Note(l.incomplete);
    ImGui::Spacing();
    Header(ICON_FA_TRIANGLE_EXCLAMATION, l.anomalies, g_diagReport.errors + g_diagReport.warnings);
    if (g_diagReport.findings.empty() && g_diagSeq.load() > 0) Note(l.noProblems);
    if (g_diagSeq.load() == 0) Note(l.incomplete);
    if (!g_diagReport.findings.empty()) {
        const float height = ImMax(100.0f*s, ImMin(280.0f*s, ImGui::GetContentRegionAvail().y));
        ImGui::BeginChild("##diag_issues", ImVec2(0.0f, height), true);
        for (size_t i = 0; i < g_diagReport.findings.size(); ++i) {
            const DiagFinding& f = g_diagReport.findings[i];
            ImGui::PushID((int)i);
            ImGui::TextColored(f.severity >= 2 ? ColBad() : ColWarn(), "%s", f.severity >= 2 ? ICON_FA_CIRCLE_XMARK : ICON_FA_TRIANGLE_EXCLAMATION);
            ImGui::SameLine();
            ImGui::TextWrapped("%s", f.text.c_str());
            ImGui::PopID();
        }
        ImGui::EndChild();
    }
    LoadTraceDrawPanel();
    EndBox();
}
