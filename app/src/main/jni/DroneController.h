// =====================================================================
//  DroneController.h — Controller Drone : etat + fix + RESYNC.
//
//  Dump (Client.dll) :
//   - PlayerDroneModel (Assets.Core.Models.PlayerDrone) :
//        _player     @0x38  (Player)
//        _droneModel @0x50  (Drone)  <- NULL = drone PAS construit (le bug)
//        IsDroneExist(), StartCharge()
//   - DroneSender (Assets.Core.Models.PlayerDrone) — commandes SERVEUR :
//        CheatAddDrone(Player)   (async : ajoute le drone cote serveur)
//   - SyncSynchronizer (Assets.Core.Models.InventoryModels.SyncSynchronization) :
//        MarkToSynchronize()  (static, 0-arg) -> force une resync client/serveur
//        = repare l'etat apres une desync "Synchronization error" SANS redemarrer.
//
//  IMPORTANT (anti-lag) : le scan du tas (Il2CppFindObjects = parcours GC
//  COMPLET, tres couteux) ne se fait QUE quand la page Drone est ouverte, et
//  au plus ~3x/seconde. En jeu (page fermee) : AUCUN scan -> aucun freeze.
//  Tous les appels il2cpp se font dans le tick (thread du JEU) via un flag
//  "pending" pose par l'UI (anti-crash).
//
//  Inclure APRES Languages.h, Globals.h, FishingController.h.
// =====================================================================
#pragma once

#include <vector>
#include <cstdint>
#include <cstdio>
#include "AutoUpdate/Il2CppLiveness.h"

// MACROS, pas des variables : oxorany() renvoie un pointeur vers un buffer
// TEMPORAIRE, valide seulement le temps de l'expression courante. Un
// "static const char* X = oxorany(...)" laisserait donc un pointeur PENDANT.
// En macro, le dechiffrement a lieu a chaque appel et le buffer vit jusqu'a
// la fin de l'expression -> sur, et plus rien en clair dans .rodata.
#define DRONE_IMG oxorany("Client.dll")
#define DRONE_NS  oxorany("Assets.Core.Models.PlayerDrone")
#define DRONE_CLS oxorany("PlayerDroneModel")
#define SYNC_NS   oxorany("Assets.Core.Models.InventoryModels.SyncSynchronization")

static size_t off_drone_player = 0;   // PlayerDroneModel._player
static size_t off_drone_coll   = 0;   // PlayerDroneModel._droneCollection
static size_t off_drone_modcol = 0;   // PlayerDroneModel._modulesCollection
static size_t off_drone_model  = 0;   // PlayerDroneModel._droneModel (NULL = pas construit)

// etat lu dans le tick (quand la page est ouverte), affiche dans l'UI
static volatile int  g_droneN      = 0;     // nb de PlayerDroneModel trouves
static volatile bool g_droneBuilt  = false; // _droneModel != null (drone reellement construit)
static volatile bool g_droneHasCol = false; // _droneCollection != null
static volatile bool g_droneHasMod = false; // _modulesCollection != null
static volatile bool g_droneExist  = false; // IsDroneExist() (le jeu pense que tu l'as)
static volatile double g_droneChargeDur = 0.0;  // GetChargeDuration()
static volatile double g_droneSegDur    = 0.0;  // GetOneSegmentChargeDuration()
static volatile bool   g_droneChargeOk  = false;// lecture charge reussie ?

static bool drone_init     = false;   // le tick ne tourne qu'apres la 1ere ouverture
static bool drone_resolved = false;
static volatile bool drone_want = false;   // scan a la demande (pose par l'UI a chaque frame visible)
static int  g_droneTick = 0;               // throttle du scan

// action ponctuelle : 1 = Fix/Build (CheatAddDrone), 2 = Start charge, 3 = Resync
static volatile int drone_pend = 0;

// cache
static std::vector<void*> g_droneCache;
static void* g_droneKlass = nullptr;

static size_t DroneFieldOff(const char* field, size_t fb) {
    size_t o = Il2CppGetFieldOffset(DRONE_IMG, DRONE_NS, DRONE_CLS, field);
    return (o == (size_t)-1 || o < 0x10 || o > 0x400) ? fb : o;
}
static void DroneResolve() {
    if (drone_resolved) return;
    drone_resolved = true;
    off_drone_player = DroneFieldOff("_player",            0x38);
    off_drone_coll   = DroneFieldOff("_droneCollection",   0x40);
    off_drone_modcol = DroneFieldOff("_modulesCollection", 0x48);
    off_drone_model  = DroneFieldOff("_droneModel",        0x50);
}

static void* DroneGetPlayer() {
    for (void* p : g_droneCache) {
        if (p && (uintptr_t)p > 0x10000 && *(void**)p == g_droneKlass) {
            void* pl = *(void**)((char*)p + off_drone_player);
            if (pl && (uintptr_t)pl > 0x10000) return pl;
        }
    }
    std::vector<void*> ps = Il2CppFindObjects(DRONE_IMG, "Assets.Core.Models.Users", "Player");
    for (void* pl : ps) if (pl && (uintptr_t)pl > 0x10000) return pl;
    return nullptr;
}

// scan du tas (COUTEUX) — appele au plus ~3x/s et SEULEMENT page ouverte
static void DroneScan() {
    g_droneCache = Il2CppFindObjects(DRONE_IMG, DRONE_NS, DRONE_CLS);
    g_droneKlass = nullptr;
    g_droneN = (int)g_droneCache.size();
    for (void* p : g_droneCache) if (p && (uintptr_t)p > 0x10000) { g_droneKlass = *(void**)p; break; }
    bool built = false, hasCol = false, hasMod = false, exist = false;
    double cd = 0.0, sd = 0.0; bool cok = false;
    for (void* p : g_droneCache) {
        if (p && (uintptr_t)p > 0x10000) {
            void* dm  = *(void**)((char*)p + off_drone_model);
            void* col = *(void**)((char*)p + off_drone_coll);
            void* mc  = *(void**)((char*)p + off_drone_modcol);
            built  = (dm  && (uintptr_t)dm  > 0x10000);
            hasCol = (col && (uintptr_t)col > 0x10000);
            hasMod = (mc  && (uintptr_t)mc  > 0x10000);
            exist  = (Il2CppCallIntGetter(p, "IsDroneExist") != 0);  // le jeu pense que tu l'as
            // charge (anti-crash : exception capturee si le drone n'est pas construit)
            bool a = Il2CppInvokeSafeDoubleRet(p, "GetChargeDuration", &cd);
            bool b = Il2CppInvokeSafeDoubleRet(p, "GetOneSegmentChargeDuration", &sd);
            cok = (a || b);
            break;
        }
    }
    g_droneBuilt = built; g_droneHasCol = hasCol; g_droneHasMod = hasMod; g_droneExist = exist;
    g_droneChargeDur = cd; g_droneSegDur = sd; g_droneChargeOk = cok;
}

// ── tick game-thread ──
void DroneGameTick() {
    if (!drone_init) return;          // rien tant que la page n'a jamais ete ouverte
    DroneResolve();

    // action ponctuelle (thread du jeu = safe pour il2cpp)
    if (drone_pend) {
        int act = drone_pend;
        void* player = (act == 3) ? nullptr : DroneGetPlayer();
        if (act == 1 && player) {
            Il2CppCallStaticPtrObjArg(DRONE_IMG, DRONE_NS, "DroneSender", "CheatAddDrone", player);  // ajoute/build
        } else if (act == 2) {
            for (void* p : g_droneCache)
                if (p && (uintptr_t)p > 0x10000 && *(void**)p == g_droneKlass) { Il2CppInvokeSafe0(p, "StartCharge"); break; }
        } else if (act == 3) {
            Il2CppCallStaticVoid0(DRONE_IMG, SYNC_NS, oxorany("SyncSynchronizer"), oxorany("MarkToSynchronize"));      // resync
        }
        drone_pend = 0;
        drone_want = true;            // rafraichit l'etat apres l'action
    }

    // scan SEULEMENT si la page est ouverte (drone_want pose par l'UI), throttle ~3x/s.
    // page fermee -> drone_want reste false -> AUCUN scan -> aucun freeze en jeu.
    if (drone_want) {
        drone_want = false;
        if (++g_droneTick >= 20) { g_droneTick = 0; DroneScan(); }
    }
}

// ─────────────────────────────────────────────────────────────────────
//  UI — "Drone"
// ─────────────────────────────────────────────────────────────────────
void DrawDroneController() {
    drone_init = true;                 // active le tick a la 1ere ouverture
    drone_want = true;                 // demande le scan tant que la page est visible
    ImGui::PushID("ldoe_drone");
    const ImVec4 ORANGE(1.0f,0.80f,0.30f,1.0f), GREY(0.6f,0.6f,0.6f,1.0f),
                 GREEN(0.45f,1.0f,0.55f,1.0f), RED(1.0f,0.40f,0.36f,1.0f),
                 CYAN(0.45f,0.80f,1.0f,1.0f), GOLD(1.0f,0.80f,0.35f,1.0f);
    float sc = g_MenuScale;

    ImGui::TextColored(ORANGE, "Drone Controller");
    ImGui::SameLine(); ImGui::TextDisabled("drones=%d", g_droneN);
    ImGui::Separator();

    // ── DIAGNOSTIC complet (lectures de champ = 100% sur) ──
    ImGui::TextColored(CYAN, "DIAGNOSTIC");
    ImGui::Text(TR(dr_found), g_droneN);

    // couleurs VIVES pour la valeur (bien visibles)
    const ImVec4 VGREEN(0.25f, 1.0f, 0.45f, 1.0f), VRED(1.0f, 0.30f, 0.30f, 1.0f);
    auto Row = [&](const char* label, bool ok, const char* okTxt, const char* koTxt) {
        ImGui::BulletText("%s", label);
        const char* val = ok ? okTxt : koTxt;
        float vw = ImGui::CalcTextSize(val).x;
        ImGui::SameLine();
        float avail = ImGui::GetContentRegionAvail().x;           // aligne la valeur A DROITE
        if (avail > vw + 8.0f) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail - vw - 8.0f));
        ImGui::TextColored(ok ? VGREEN : VRED, "%s", val);
    };
    // IsDroneExist() = LE seul indicateur fiable (le jeu reconnait le drone ou non).
    // _droneModel/collections sont des conteneurs toujours presents -> pas fiables.
    Row(TR(dr_row_own), g_droneExist,  TR(dr_yes), TR(dr_no));
    Row(TR(dr_row_coll),    g_droneHasCol, "OK",  "null");
    Row(TR(dr_row_mod),  g_droneHasMod, "OK",  "null");

    ImGui::Spacing();
    if (g_droneN == 0)
        ImGui::TextColored(GREY, TR(dr_v_none));
    else if (g_droneExist)
        ImGui::TextColored(GREEN, TR(dr_v_own));
    else
        ImGui::TextWrapped("%s", TR(dr_v_no));

    ImGui::Spacing();
    if (g_droneChargeOk)
        ImGui::TextColored(CYAN, TR(dr_charge),
                           (double)g_droneChargeDur, (double)g_droneSegDur);
    else
        ImGui::TextColored(GREY, TR(dr_charge_na));

    ImGui::Spacing();
    ImGui::TextColored(GREY, TR(dr_mat1));
    ImGui::TextColored(GREY, TR(dr_mat2));
    ImGui::TextColored(GREY, TR(dr_mat3));

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // ── "J'AI UN DRONE" : force IsDroneExist() -> true (le jeu reconnait le drone) ──
    ImGui::TextColored(GOLD, TR(dr_have_t));
    ImGui::Checkbox(TR(dr_have_cb), (bool*)&var.HaveDrone);
    ImGui::TextColored(GREY, TR(dr_have_d1));
    ImGui::TextColored(GREY, TR(dr_have_d2));
    // ── INVERSE : "PAS de drone" -> IsDroneExist() -> false (re-declencher l'event Hub) ──
    if (ImGui::Checkbox(TR(dr_fake_cb), (bool*)&var.FakeNoDrone) && var.FakeNoDrone) { var.HaveDrone = false; var.NoDroneRequired = false; ApplyPresets(); }
    ImGui::TextColored(GREY, TR(dr_fake_d));

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // ── DEBLOQUER BLUEPRINTS DRONE (table / docking station) ──
    //   Force les requirements drone/modules -> "existe" = les blueprints gates par le drone
    //   (drone table, docking...) se debloquent. A combiner avec 'Unlock Blueprints' (Build)
    //   pour le plan du batiment lui-meme.
    ImGui::TextColored(GOLD, TR(dr_bp_t));
    // Patchs appliques sur CHANGEMENT via ApplyPresets (plus d'ecriture memoire a chaque frame).
    if (ImGui::Checkbox(TR(dr_bp_cb), (bool*)&var.NoDroneRequired)) {
        if (var.NoDroneRequired) var.FakeNoDrone = false;
        ApplyPresets();
    }
    ImGui::TextColored(GREY, TR(dr_bp_d));

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // ── 1) RESYNC (repare la desync sans redemarrer) ──
    ImGui::TextColored(GOLD, TR(dr_rs_t));
    ImGui::TextWrapped("%s", TR(dr_rs_d));
    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.75f,0.55f,0.15f,1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.90f,0.68f,0.20f,1.0f));
    if (ImGui::Button(TR(dr_rs_btn), ImVec2(-1.0f, 44 * sc))) drone_pend = 3;
    ImGui::PopStyleColor(2);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // ── 2) FIX / BUILD ──
    ImGui::TextColored(GOLD, TR(dr_fix_t));
    ImGui::TextWrapped("%s", TR(dr_fix_d));
    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.16f,0.55f,0.30f,1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.20f,0.68f,0.38f,1.0f));
    if (ImGui::Button("Fix / Build Drone", ImVec2(-1.0f, 44 * sc))) drone_pend = 1;
    ImGui::PopStyleColor(2);

    ImGui::Spacing();

    // ── 3) Start charge ──
    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.20f,0.42f,0.80f,1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.26f,0.52f,0.95f,1.0f));
    if (ImGui::Button("Start Charge", ImVec2(-1.0f, 34 * sc))) drone_pend = 2;
    ImGui::PopStyleColor(2);

    if (drone_pend)
        ImGui::TextColored(ORANGE, TR(dr_proc));

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextColored(GREY, TR(dr_tip1));
    ImGui::TextColored(GREY, TR(dr_tip2));
    ImGui::TextColored(GREY, TR(dr_tip3));

    ImGui::PopID();
}
