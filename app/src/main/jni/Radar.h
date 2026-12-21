// =====================================================================
//  Radar.h — Radar (NPC / Coffres / Structures) + Teleport joueur.
//
//  Dump LastDay-v1.49.5 (Client.dll) :
//    CharacterModel (Assets.Core.Models.Characters)            -> NPC
//        get_Position() | SetPosition(Vector3,4 bools) RVA 0x50B2B18 (TP natif)
//    LootObjectModel (Assets.Core.Models.LootObjects)          -> coffres/loot
//        get_Position()
//    LocationObjectModel (Assets.Core.Models.Users.LocationObject) -> structures
//        get_Position()  (classe de base = objets generiques de la map)
//    get_IsPlayerCreated (global, Hooks.h) -> Player local.
//
//  ABI : Vector3 = HFA (s0-s2). Le Vector3.h du projet a un dtor => non
//  trivialement copiable => on utilise une struct TRIVIALE V3 pour l'IL2CPP.
//
//  ANTI-FREEZE : heap-walk (scan GC) UNIQUEMENT a la demande (ouverture /
//  Actualiser / teleport). Jamais en continu.
//
//  Inclure APRES Languages.h, Globals.h, Toast.h, Keyboard.h, Hooks.h,
//  InboxAddItem.h (IBNumericField).
// =====================================================================
#pragma once

#include <vector>
#include <string>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <mutex>
#include "AutoUpdate/Il2CppLiveness.h"

struct V3 { float x, y, z; };                 // trivial -> HFA pour l'ABI IL2CPP
enum RadType { RAD_NPC = 0, RAD_LOOT = 1, RAD_STRUCT = 2 };
struct RadBlip { V3 pos; float dist; int type; };

static std::mutex            g_radMtx;
static std::vector<RadBlip>  g_radRows, g_radBack;
static volatile bool         g_radReady = false, g_radWant = false;
static bool                  g_radInit = false;

static void*  g_radPlayer = nullptr;
static V3     g_radPlayerPos = {0,0,0};
static volatile bool g_radPlayerKnown = false;
static volatile int  g_radCntNpc = 0, g_radCntLoot = 0, g_radCntStruct = 0;   // diagnostic

static volatile bool g_radTpReq = false;
static V3            g_radTpDst = {0,0,0};
static const char*           g_radStatusId = nullptr;
static volatile int  g_radStatusSeq = 0;
static int           g_radStatusSeen = 0;

static bool  g_radNpc = true, g_radLoot = true, g_radStruct = true;
static float g_radRange = 80.0f;
static char  g_radX[16] = "0", g_radY[16] = "0", g_radZ[16] = "0";

// ── Methodes ──
static bool rad_resolved = false;
static V3   (*fn_char_getpos)(void*, void*)                            = nullptr; static void* mi_char_getpos = nullptr;
static void (*fn_char_setpos)(void*, V3, bool, bool, bool, bool, void*) = nullptr; static void* mi_char_setpos = nullptr;
static V3   (*fn_loot_getpos)(void*, void*)                            = nullptr; static void* mi_loot_getpos = nullptr;
static V3   (*fn_loc_getpos)(void*, void*)                             = nullptr; static void* mi_loc_getpos  = nullptr;

// ── LOOT SCANNER : voir/recuperer le loot de la zone sans ouvrir les coffres ──
//   Lecture directe : LootObjectModel.Inventories -> InventoryParts -> Inventory.Cells
//   -> Cell.Stack -> Stack.Id/amount. Reutilise BpStackId/BpStackAmount + bp_off_* (resolus
//   a l'attache par BackpackInstallHooks) et fn_shop_add/InboxShopInbox (Inbox) pour le grab.
static size_t off_loot_inv  = 0xB8;   // LootObjectModel.<Inventories>  (auto-resolu, repli dump)
static size_t off_lt_cells  = 0x40;   // Inventory.<Cells>              (auto-resolu, repli dump)
static size_t off_char_inv  = 0x188;  // CharacterModel.<Inventories> = loot droppe par les NPC
struct LootItem { std::string id; long count; bool inCur = false; bool inOther = false; };
static std::mutex               g_lootMtx;
static std::vector<LootItem>    g_lootItems;                       // agrege (id -> total) partage
static std::vector<std::string> g_lootChecked, g_lootGrabIds;     // ids coches / snapshot au clic
static volatile bool g_lootScanWant = false, g_lootGrabWant = false, g_lootOpenWant = false;
static volatile int  g_lootOpenedCount = 0;   // coffres ouverts a distance au dernier clic
static volatile int  g_lootContainers = 0, g_lootStacks = 0, g_lootCurContainers = 0;
static volatile int  g_lootFound = 0, g_lootNpcFound = 0;   // diagnostic (objets trouves bruts)
static bool          g_lootNearOnly = false;                // filtre distance (rayon radar) ON/OFF
static char g_lootSearch[64] = "";
static const char* g_lootStatus = nullptr; static volatile int g_lootStatusSeq = 0; static int g_lootStatusSeen = 0;
// Collecte des etablis : get_OutputInventories (gshared, resolu via une classe concrete)
static void* (*fn_wb_output)(void*, void*) = nullptr; static void* mi_wb_output = nullptr;
// Skip() = LE vrai mecanisme (commande serveur qui termine le craft ; gratuit via Free Skip)
static void* (*fn_wb_skip)(void*, void*)   = nullptr; static void* mi_wb_skip   = nullptr;
static volatile bool g_wbCollectWant = false, g_wbSkipWant = false;
static volatile int  g_wbCount = 0;   // nb d'etablis avec sortie a la derniere collecte
// Liste des classes d'etablis (Workbench<T> concrets) + nom lisible
struct WbClassEntry { const char* cls; const char* name; };
static const WbClassEntry WB_CLASSES[] = {
    {"RegularWorkbench","Machine"}, {"KitchenWorkbench","Feu/Cuisine"}, {"FuelWorkbench","Fourneau"},
    {"RepairWorkbench","Reparation"}, {"GramophoneWorkbench","Gramophone"}, {"DragBoxWorkbench","Caisse"},
    {"WeaponWardrobeWorkbench","Armurerie"}, {"AcidBathWorkbench","Bain acide"},
    {"CatHouseWorkbench","Chatterie"}, {"MultiCatHouseWorkbench","Multi-chatterie"}, {"AnimalFarmWorkbench","Ferme"}
};
// Moniteur : une ligne par etabli actif
struct WbInfo { std::string name; std::string recipe; float progress; float timeLeft; int outQty; int queue; };
static std::mutex          g_wbViewMtx;
static std::vector<WbInfo> g_wbView;
static volatile bool       g_wbScanWant = false, g_wbSetQtyWant = false;
static char                g_wbSetQtyBuf[16] = "1000";   // quantite a fixer sur les sorties
static bool                g_wbInit = false;             // 1er Draw du controller Workbench

#define RAD_STATUS(id) do { g_radStatusId = (id); g_radStatusSeq++; } while (0)
#define LOOT_STATUS(id) do { g_lootStatus = (id); g_lootStatusSeq++; } while (0)

// ── GESTION NPC : kill (despawn) / rendre friendly / TP vers un NPC ──
//   Kill      = Characters.TryRemoveAvatar(CharacterModel)  (public : retire le NPC)
//   Friendly  = CharacterModel.set_AggressionLevel(0)       (ne t'attaque plus)
//   TP        = deplace le joueur (SetPosition) vers la position du NPC
//   Filtre "categorie" = barre de recherche sur le NOM (zombie/deer/wolf/raider...).
struct NpcRow { std::string name; V3 pos; float dist; void* ptr; };
static std::mutex          g_npcMtx;
static std::vector<NpcRow> g_npcRows, g_npcBack;
static volatile bool       g_npcReady = false, g_npcScanWant = false;
static volatile bool       g_npcKillWant = false, g_npcFriendlyWant = false, g_npcTpWant = false;
static V3                  g_npcTpPos = {0,0,0};
static void*               g_npcTpPtr = nullptr;   // NPC vise pour le TP (position relue en live)
static char                g_npcSearch[64] = "";
static volatile int        g_npcCount = 0, g_npcActed = 0;   // trouves / touches par la derniere action
static const char*         g_npcStatus = nullptr; static volatile int g_npcStatusSeq = 0; static int g_npcStatusSeen = 0;
#define NPC_STATUS(id) do { g_npcStatus = (id); g_npcStatusSeq++; } while (0)
// (helpers NPC definis plus bas, apres RadarFindPlayer/RadarDoTp)

static void RadarResolve() {
    if (rad_resolved) return;
    rad_resolved = true;
    const char* IMG = "Client.dll";
    fn_char_getpos = (V3(*)(void*,void*)) Il2CppGetMethodOffset(IMG, "Assets.Core.Models.Characters", "CharacterModel", "get_Position", 0);
    mi_char_getpos =                      Il2CppGetMethod      (IMG, "Assets.Core.Models.Characters", "CharacterModel", "get_Position", 0);
    fn_char_setpos = (void(*)(void*,V3,bool,bool,bool,bool,void*)) Il2CppGetMethodOffset(IMG, "Assets.Core.Models.Characters", "CharacterModel", "SetPosition", 5);
    mi_char_setpos =                      Il2CppGetMethod      (IMG, "Assets.Core.Models.Characters", "CharacterModel", "SetPosition", 5);
    fn_loot_getpos = (V3(*)(void*,void*)) Il2CppGetMethodOffset(IMG, "Assets.Core.Models.LootObjects", "LootObjectModel", "get_Position", 0);
    mi_loot_getpos =                      Il2CppGetMethod      (IMG, "Assets.Core.Models.LootObjects", "LootObjectModel", "get_Position", 0);
    fn_loc_getpos  = (V3(*)(void*,void*)) Il2CppGetMethodOffset(IMG, "Assets.Core.Models.Users.LocationObject", "LocationObjectModel", "get_Position", 0);
    mi_loc_getpos  =                      Il2CppGetMethod      (IMG, "Assets.Core.Models.Users.LocationObject", "LocationObjectModel", "get_Position", 0);
    // offsets du loot scanner (repli = valeurs du dump si la resolution echoue)
    { size_t o = Il2CppGetFieldOffset(IMG, "Assets.Core.Models.LootObjects", "LootObjectModel", "<Inventories>k__BackingField"); if (o && o <= 0x1000u) off_loot_inv  = o; }
    { size_t o = Il2CppGetFieldOffset(IMG, "Assets.Core.Models.InventoryModels.Inventory", "Inventory", "<Cells>k__BackingField"); if (o && o <= 0x1000u) off_lt_cells = o; }
    { size_t o = Il2CppGetFieldOffset(IMG, "Assets.Core.Models.Characters", "CharacterModel", "<Inventories>k__BackingField"); if (o && o <= 0x1000u) off_char_inv = o; }
    // get_OutputInventories : gshared (lit juste le champ _outputInventories) -> resolu via
    // RegularWorkbench (classe concrete) et appelable sur TOUT etabli (memes offsets de champ).
    fn_wb_output = (void*(*)(void*,void*)) Il2CppGetMethodOffset(IMG, "Assets.Core.Models.Builder.Workbench", "RegularWorkbench", "get_OutputInventories", 0);
    mi_wb_output =                         Il2CppGetMethod      (IMG, "Assets.Core.Models.Builder.Workbench", "RegularWorkbench", "get_OutputInventories", 0);
    fn_wb_skip   = (void*(*)(void*,void*)) Il2CppGetMethodOffset(IMG, "Assets.Core.Models.Builder.Workbench", "RegularWorkbench", "Skip", 0);
    mi_wb_skip   =                         Il2CppGetMethod      (IMG, "Assets.Core.Models.Builder.Workbench", "RegularWorkbench", "Skip", 0);
}

static inline void RadPush(std::vector<RadBlip>& v, V3 p, V3 pp, int type) {
    float dx = p.x - pp.x, dz = p.z - pp.z;
    RadBlip b; b.pos = p; b.dist = sqrtf(dx*dx + dz*dz); b.type = type;
    v.push_back(b);
}

// Heap-walk des CharacterModel -> Player local + sa position. A LA DEMANDE.
static void RadarFindPlayer() {
    g_radPlayer = nullptr;
    std::vector<void*> cms = Il2CppFindObjects("Client.dll", "Assets.Core.Models.Characters", "CharacterModel");
    for (void* cm : cms) {
        if (!cm || (uintptr_t)cm < 0x10000) continue;
        if (get_IsPlayerCreated && get_IsPlayerCreated(cm)) { g_radPlayer = cm; break; }
    }
    if (g_radPlayer && fn_char_getpos) { g_radPlayerPos = fn_char_getpos(g_radPlayer, mi_char_getpos); g_radPlayerKnown = true; }
    else g_radPlayerKnown = false;
}

// Declarations anticipees (definies plus bas, apres RadarCurLoc) : utilisees ici par
// RadarBuild avant leur definition -> forward decl obligatoire.
static void* RadarCurLocationModel();
static void  RadarCollValues(void* coll, std::vector<void*>& out);

// Snapshot (THREAD DU JEU, a la demande seulement).
static void RadarBuild() {
    RadarFindPlayer();
    std::vector<RadBlip> blips;
    int cN = 0, cL = 0, cS = 0;
    if (g_radPlayerKnown) {
        V3 pp = g_radPlayerPos;
        // Precision : objets de la LocationModel COURANTE (fini le heap-scan global qui
        // incluait des objets caches d'autres zones -> TP dans le vide / points nuls).
        void* curLoc = RadarCurLocationModel();
        bool ok = false;
        std::vector<void*> npcs, loots, structs;
        if (curLoc) {
            RadarCollValues(Il2CppInvokeSafeRet(curLoc, "get_Characters",      0, nullptr, &ok), npcs);
            RadarCollValues(Il2CppInvokeSafeRet(curLoc, "get_LootObjects",     0, nullptr, &ok), loots);
            RadarCollValues(Il2CppInvokeSafeRet(curLoc, "get_LocationObjects", 0, nullptr, &ok), structs);
        }
        if (g_radNpc && fn_char_getpos) {
            if (npcs.empty()) npcs = Il2CppFindObjects("Client.dll", "Assets.Core.Models.Characters", "CharacterModel");
            cN = (int)npcs.size();
            for (void* cm : npcs) { if (!cm || cm == g_radPlayer) continue; V3 p = fn_char_getpos(cm, mi_char_getpos); RadPush(blips, p, pp, RAD_NPC); }
        }
        if (g_radLoot && fn_loot_getpos) {
            if (loots.empty()) loots = Il2CppFindObjects("Client.dll", "Assets.Core.Models.LootObjects", "LootObjectModel");
            cL = (int)loots.size();
            for (void* lo : loots) { if (!lo) continue; V3 p = fn_loot_getpos(lo, mi_loot_getpos); RadPush(blips, p, pp, RAD_LOOT); }
        }
        if (g_radStruct && fn_loc_getpos) {
            if (structs.empty()) structs = Il2CppFindObjects("Client.dll", "Assets.Core.Models.Users.LocationObject", "LocationObjectModel");
            cS = (int)structs.size();
            for (void* lo : structs) { if (!lo) continue; V3 p = fn_loc_getpos(lo, mi_loc_getpos); RadPush(blips, p, pp, RAD_STRUCT); }
        }
    }
    g_radCntNpc = cN; g_radCntLoot = cL; g_radCntStruct = cS;
    std::sort(blips.begin(), blips.end(), [](const RadBlip& a, const RadBlip& b){ return a.dist < b.dist; });
    std::lock_guard<std::mutex> lk(g_radMtx);
    g_radBack.swap(blips);
    g_radReady = true;
}

static void RadarDoTp() {
    RadarFindPlayer();
    if (!g_radPlayer || !fn_char_setpos) { RAD_STATUS(TR(rad_noplayer)); return; }
    fn_char_setpos(g_radPlayer, g_radTpDst, true, false, true, false, mi_char_setpos);
    RAD_STATUS(TR(rad_tpdone));
}

// helpers UI (coche)
static bool lootIsChecked(const std::string& id) { for (auto& x : g_lootChecked) if (x == id) return true; return false; }
static void lootToggle(const std::string& id, bool on) {
    for (size_t k = 0; k < g_lootChecked.size(); k++)
        if (g_lootChecked[k] == id) { if (!on) g_lootChecked.erase(g_lootChecked.begin() + k); return; }
    if (on) g_lootChecked.push_back(id);
}

// Parcourt un IInventories (parts -> cells -> stacks) et agrege les items. isCur =
// le conteneur appartient a la ZONE COURANTE (sinon = cache d'une autre zone). -> true si non vide.
static bool LootReadInv(void* invs, std::vector<LootItem>& agg, int& nStacks, bool isCur) {
    if (!invs || (uintptr_t)invs < 0x10000) return false;
    auto parts = (Il2CppList<void*>*)*(void**)((char*)invs + bp_off_parts);       // List<IInventory>
    int np = (parts && parts->items) ? parts->size : 0;
    if (np < 0 || np > 64) return false;
    bool any = false;
    for (int i = 0; i < np; i++) {
        void* part = (*parts)[i];
        if (!part || (uintptr_t)part < 0x10000) continue;
        auto cells = (Il2CppList<void*>*)*(void**)((char*)part + off_lt_cells);   // List<IInventoryCell>
        int ncell = (cells && cells->items) ? cells->size : 0;
        if (ncell < 0 || ncell > 2000) continue;
        for (int j = 0; j < ncell; j++) {
            void* cell = (*cells)[j];
            if (!cell || (uintptr_t)cell < 0x10000) continue;
            void* stack = *(void**)((char*)cell + bp_off_cellStack);
            if (!stack || (uintptr_t)stack < 0x10000) continue;
            std::string id = BpStackId(stack);
            if (id.empty()) continue;
            long amt = BpStackAmount(stack); if (amt <= 0) amt = 1;
            LootItem* it = nullptr;
            for (auto& x : agg) if (x.id == id) { it = &x; break; }
            if (!it) { agg.push_back({ id, 0 }); it = &agg.back(); }
            it->count += amt; nStacks++; any = true;
            if (isCur) it->inCur = true; else it->inOther = true;   // provenance zone
        }
    }
    return any;
}
// Location d'un objet (via Entity.get_Location, anti-crash). nullptr si echec.
static void* LootObjLoc(void* obj) {
    if (!obj || (uintptr_t)obj < 0x10000) return nullptr;
    bool ok = false;
    void* loc = Il2CppInvokeSafeRet(obj, "get_Location", 0, nullptr, &ok);
    return (ok && (uintptr_t)loc >= 0x10000) ? loc : nullptr;
}
// Location de la ZONE COURANTE : d'abord le BattleController (autoritaire : la scene
// active), repli sur get_Location du joueur. (Le joueur seul renvoyait souvent null ->
// tout etait tague "other zone".)
static void* RadarCurLoc() {
    std::vector<void*> bcs = Il2CppFindObjects("Client.dll", "Assets.Core.Game.Battle", "BattleController");
    for (void* bc : bcs) {
        void* loc = LootObjLoc(bc);
        if (loc) return loc;
    }
    return LootObjLoc(g_radPlayer);
}
// ID de la location d'un objet (get_Location -> get_Id). "" si echec. Comparaison par ID
// = robuste aux instances differentes (pointeur strict donnait 0/N).
static std::string LootLocId(void* obj) {
    void* loc = LootObjLoc(obj);
    if (!loc) return "";
    return IBReadStr(Il2CppCallPtrGetter(loc, "get_Id"));
}

// GameManager (Assets.Core.Manager) via heap-scan (THREAD DU JEU uniquement).
static void* RadarGameManager() {
    std::vector<void*> gms = Il2CppFindObjects("Client.dll", "Assets.Core.Manager", "GameManager");
    for (void* gm : gms) if (gm && (uintptr_t)gm >= 0x10000) return gm;
    return nullptr;
}
// LocationModel de la ZONE COURANTE — source AUTORITAIRE :
//   GameManager.LocationsManager.Current  (marche base / settlement / location / bunker)
// Repli : BattleController.get_Location / joueur (RadarCurLoc). Corrige le "toujours 0"
// quand BattleController.get_Location renvoyait null (hors combat).
static void* RadarCurLocationModel() {
    bool ok = false;
    void* gm = RadarGameManager();
    if (gm) {
        void* lm = Il2CppInvokeSafeRet(gm, "get_LocationsManager", 0, nullptr, &ok);
        if (ok && lm && (uintptr_t)lm >= 0x10000) {
            void* cur = Il2CppInvokeSafeRet(lm, "get_Current", 0, nullptr, &ok);
            if (ok && cur && (uintptr_t)cur >= 0x10000) return cur;
        }
    }
    return RadarCurLoc();
}
// Enumere les VALEURS d'un IndexedCollection<T,Ctx> : champ _items = Dictionary<string,T>.
// Offset _items resolu via la CLASSE REELLE (generique -> jamais hardcode). Dict mscorlib :
// entries@0x18, count@0x20, entry{hash@0,next@4,key@8,val@0x10} stride 0x18.
static void RadarCollValues(void* coll, std::vector<void*>& out) {
    if (!coll || (uintptr_t)coll < 0x10000) return;
    size_t o = Il2CppGetFieldOffsetFromObject(coll, "_items");
    if (o == (size_t)-1 || o < 0x8 || o > 0x400) return;
    void* dict = *(void**)((char*)coll + o);
    if (!dict || (uintptr_t)dict < 0x10000) return;
    void* entries = *(void**)((char*)dict + 0x18);
    int   count   = *(int*)((char*)dict + 0x20);
    if (!entries || (uintptr_t)entries < 0x10000 || count <= 0 || count > 20000) return;
    char* d = (char*)entries + 0x20;
    for (int i = 0; i < count; i++) {
        char* e = d + (size_t)i * 0x18;
        if (*(int*)(e + 0x0) < 0) continue;               // slot libre
        void* val = *(void**)(e + 0x10);
        if (val && (uintptr_t)val >= 0x10000) out.push_back(val);
    }
}
static char g_lootCurLocId[64] = "";   // id de la zone courante (diagnostic)
static inline float LootDist2(V3 a, V3 b) { float dx = a.x - b.x, dz = a.z - b.z; return dx*dx + dz*dz; }

// THREAD DU JEU : loot de la ZONE OU ON EST (pas la base) = conteneurs non ouverts
// + inventaire des NPC/zombies (ce qu'ils droppent). Filtre par distance au joueur
// (rayon = g_radRange) -> exclut les objets en cache d'autres locations / de la base.
static void LootScanBuild() {
    RadarFindPlayer();
    V3 pp = g_radPlayerPos;
    float r2 = g_radRange * g_radRange;
    bool useFilter = g_lootNearOnly && g_radPlayerKnown;   // filtre distance seulement si demande
    void* curLoc = RadarCurLocationModel();                // LocationModel de la ZONE COURANTE (autoritaire)
    std::string curLocId = curLoc ? IBReadStr(Il2CppCallPtrGetter(curLoc, "get_Id")) : "";
    snprintf(g_lootCurLocId, sizeof(g_lootCurLocId), "%s", curLocId.empty() ? "?" : curLocId.c_str());
    std::vector<LootItem> agg;
    int nContainers = 0, nStacks = 0, nFound = 0, nNpc = 0, nCur = 0;

    // Source PRIMAIRE : collections de la LocationModel courante (LootObjects/Characters) =
    // zone courante par CONSTRUCTION (aucun objet cache d'une autre zone). Repli : ancien
    // heap-scan global filtre par ID de zone si l'enumeration echoue.
    std::vector<void*> loots, chars;
    bool ok = false;
    if (curLoc) {
        RadarCollValues(Il2CppInvokeSafeRet(curLoc, "get_LootObjects", 0, nullptr, &ok), loots);
        RadarCollValues(Il2CppInvokeSafeRet(curLoc, "get_Characters",  0, nullptr, &ok), chars);
    }
    bool viaColl = !loots.empty() || !chars.empty();
    if (!viaColl) {
        loots = Il2CppFindObjects("Client.dll", "Assets.Core.Models.LootObjects", "LootObjectModel");
        chars = Il2CppFindObjects("Client.dll", "Assets.Core.Models.Characters", "CharacterModel");
    }

    // 1) conteneurs de loot de la ZONE COURANTE (crates, boxes...)
    if (fn_loot_getpos) {
        nFound = (int)loots.size();
        for (void* lo : loots) {
            if (!lo || (uintptr_t)lo < 0x10000) continue;
            if (useFilter && LootDist2(fn_loot_getpos(lo, mi_loot_getpos), pp) > r2) continue;
            bool isCur = viaColl ? true : (!curLocId.empty() && LootLocId(lo) == curLocId);
            if (!isCur) continue;                                         // zone courante UNIQUEMENT
            if (LootReadInv(*(void**)((char*)lo + off_loot_inv), agg, nStacks, true)) { nContainers++; nCur++; }
        }
    }
    // 2) loot des NPC/zombies de la ZONE COURANTE (leur inventaire = butin a droper)
    if (fn_char_getpos) {
        for (void* cm : chars) {
            if (!cm || (uintptr_t)cm < 0x10000 || cm == g_radPlayer) continue;
            if (get_IsPlayerCreated && get_IsPlayerCreated(cm)) continue;  // ignore les joueurs
            nNpc++;
            if (useFilter && LootDist2(fn_char_getpos(cm, mi_char_getpos), pp) > r2) continue;
            bool isCur = viaColl ? true : (!curLocId.empty() && LootLocId(cm) == curLocId);
            if (!isCur) continue;
            if (LootReadInv(*(void**)((char*)cm + off_char_inv), agg, nStacks, true)) { nContainers++; nCur++; }
        }
    }

    std::sort(agg.begin(), agg.end(), [](const LootItem& a, const LootItem& b){ return a.id < b.id; });
    g_lootContainers = nContainers; g_lootStacks = nStacks; g_lootFound = nFound; g_lootNpcFound = nNpc; g_lootCurContainers = nCur;
    std::lock_guard<std::mutex> lk(g_lootMtx);
    g_lootItems.swap(agg);
}

// THREAD DU JEU : envoie les items coches dans l'inbox du joueur (fiable, auto-suffisant).
static void LootGrab() {
    InboxResolveMethods();
    void* si = InboxShopInbox();
    std::vector<std::string> ids; std::vector<LootItem> items;
    { std::lock_guard<std::mutex> lk(g_lootMtx); ids = g_lootGrabIds; items = g_lootItems; }
    if (!si || !fn_shop_add || ids.empty()) { LOOT_STATUS(TR(loot_grab_fail)); return; }
    int given = 0;
    for (const std::string& id : ids) {
        long cnt = 1;
        for (auto& x : items) if (x.id == id) { cnt = x.count; break; }
        if (cnt <= 0) cnt = 1; if (cnt > 999999) cnt = 999999;
        void* s = (void*)Il2CppString::Create(id.c_str());
        if (s) { fn_shop_add(si, s, (int)cnt, g_ibPlayer, nullptr, mi_shop_add); given++; }
    }
    LOOT_STATUS(given ? TR(loot_grabbed) : TR(loot_grab_fail));
}

// THREAD DU JEU : scanne TOUS les etablis actifs, lit leur OutputInventories (items
// transformes/finis) et les envoie dans l'inbox du joueur.
static void WbCollect() {
    InboxResolveMethods();
    void* si = InboxShopInbox();
    if (!fn_wb_output || !si || !fn_shop_add) { LOOT_STATUS(TR(loot_grab_fail)); return; }
    std::vector<LootItem> agg; int nStacks = 0, nWb = 0;
    for (const WbClassEntry& e : WB_CLASSES) {
        std::vector<void*> wbs = Il2CppFindObjects("Client.dll", "Assets.Core.Models.Builder.Workbench", e.cls);
        for (void* wb : wbs) {
            if (!wb || (uintptr_t)wb < 0x10000) continue;
            void* out = fn_wb_output(wb, mi_wb_output);          // OutputInventories (items finis)
            if (LootReadInv(out, agg, nStacks, true)) nWb++;     // etablis = local (tag zone non utilise ici)
        }
    }
    g_wbCount = nWb;
    int given = 0;
    for (auto& it : agg) {
        long c = it.count; if (c <= 0) c = 1; if (c > 999999) c = 999999;
        void* s = (void*)Il2CppString::Create(it.id.c_str());
        if (s) { fn_shop_add(si, s, (int)c, g_ibPlayer, nullptr, mi_shop_add); given++; }
    }
    LOOT_STATUS(given ? TR(loot_grabbed) : TR(loot_grab_fail));
}

// Compte total d'items dans un IInventories (quantite de sortie d'un etabli).
static int WbCountInv(void* invs) {
    if (!invs || (uintptr_t)invs < 0x10000) return 0;
    auto parts = (Il2CppList<void*>*)*(void**)((char*)invs + bp_off_parts);
    int np = (parts && parts->items) ? parts->size : 0;
    if (np < 0 || np > 64) return 0;
    int total = 0;
    for (int i = 0; i < np; i++) {
        void* part = (*parts)[i];
        if (!part || (uintptr_t)part < 0x10000) continue;
        auto cells = (Il2CppList<void*>*)*(void**)((char*)part + off_lt_cells);
        int nc = (cells && cells->items) ? cells->size : 0;
        if (nc < 0 || nc > 2000) continue;
        for (int j = 0; j < nc; j++) {
            void* cell = (*cells)[j];
            if (!cell || (uintptr_t)cell < 0x10000) continue;
            void* stack = *(void**)((char*)cell + bp_off_cellStack);
            if (!stack || (uintptr_t)stack < 0x10000) continue;
            long a = BpStackAmount(stack); total += (a > 0 ? (int)a : 1);
        }
    }
    return total;
}
// Appelle un getter string 0-arg via la VRAIE classe de l'objet (generiques OK).
static std::string WbCallStr(void* obj, const char* name) {
    void* mi = Il2CppGetMethodFromObject(obj, name, 0);
    if (!mi) return "";
    void* fn = *(void**)mi;                          // methodPointer = 1er champ du MethodInfo
    if (!fn) return "";
    void* s = ((void*(*)(void*,void*))fn)(obj, mi);
    return IBReadStr(s);
}

// THREAD DU JEU : construit le moniteur (1 ligne par etabli actif : nom, recette,
// progression, temps restant, quantite en sortie).
static void WbBuildView() {
    std::vector<WbInfo> rows;
    for (const WbClassEntry& e : WB_CLASSES) {
        std::vector<void*> wbs = Il2CppFindObjects("Client.dll", "Assets.Core.Models.Builder.Workbench", e.cls);
        for (void* wb : wbs) {
            if (!wb || (uintptr_t)wb < 0x10000) continue;
            std::string recipe = WbCallStr(wb, "get_CurrentRecipeId");
            int outQty = fn_wb_output ? WbCountInv(fn_wb_output(wb, mi_wb_output)) : 0;
            if (recipe.empty() && outQty == 0) continue;     // etabli inactif -> ignore
            double prog = 0.0, rtime = 0.0;
            Il2CppInvokeSafeDoubleRet(wb, "get_Progress", &prog);
            Il2CppInvokeSafeDoubleRet(wb, "GetRecipeTime", &rtime);
            if (prog < 0.0) prog = 0.0; if (prog > 1.0) prog = 1.0;
            // GetRecipeCount accede a la recette : sur un etabli SANS recette (idle) ->
            // NullReferenceException -> crash (appel brut). On ne l'appelle donc QUE si une
            // recette est active. (idle = pas de file de toute facon)
            int queue = 0;
            if (!recipe.empty()) queue = Il2CppCallIntGetter(wb, "GetRecipeCount");
            if (queue < 0 || queue > 100000) queue = 0;
            WbInfo w;
            w.name     = e.name;
            w.recipe   = recipe.empty() ? "-" : recipe;
            w.progress = (float)prog;
            w.timeLeft = (float)(rtime * (1.0 - prog));
            w.outQty   = outQty;
            w.queue    = queue;
            rows.push_back(w);
        }
    }
    std::lock_guard<std::mutex> lk(g_wbViewMtx);
    g_wbView.swap(rows);
}

// THREAD DU JEU : fixe la quantite de TOUTES les sorties d'etablis a g_wbSetQtyBuf.
// (client -> peut desync a la resync serveur ; combine avec Collect pour tout ramasser.)
static void WbSetOutputQty() {
    int n = atoi(g_wbSetQtyBuf); if (n < 0) n = 0; if (n > 999999) n = 999999;
    int changed = 0;
    for (const WbClassEntry& e : WB_CLASSES) {
        std::vector<void*> wbs = Il2CppFindObjects("Client.dll", "Assets.Core.Models.Builder.Workbench", e.cls);
        for (void* wb : wbs) {
            if (!wb || (uintptr_t)wb < 0x10000 || !fn_wb_output) continue;
            void* invs = fn_wb_output(wb, mi_wb_output);
            if (!invs || (uintptr_t)invs < 0x10000) continue;
            auto parts = (Il2CppList<void*>*)*(void**)((char*)invs + bp_off_parts);
            int np = (parts && parts->items) ? parts->size : 0; if (np < 0 || np > 64) continue;
            bool any = false;
            for (int i = 0; i < np; i++) {
                void* part = (*parts)[i]; if (!part || (uintptr_t)part < 0x10000) continue;
                auto cells = (Il2CppList<void*>*)*(void**)((char*)part + off_lt_cells);
                int nc = (cells && cells->items) ? cells->size : 0; if (nc < 0 || nc > 2000) continue;
                for (int j = 0; j < nc; j++) {
                    void* cell = (*cells)[j]; if (!cell || (uintptr_t)cell < 0x10000) continue;
                    void* stack = *(void**)((char*)cell + bp_off_cellStack); if (!stack || (uintptr_t)stack < 0x10000) continue;
                    BpStackSetAmount(stack, n); any = true;
                }
            }
            if (any) { if (m_inv_changed) m_inv_changed(invs, mi_inv_changed); changed++; }
        }
    }
    g_wbCount = changed;
    LOOT_STATUS(changed ? TR(loot_grabbed) : TR(loot_grab_fail));
}

// THREAD DU JEU : appelle Skip() sur chaque etabli AVEC une recette active. Skip() est
// la commande serveur (gratuite via Free Skip) qui TERMINE reellement le craft (le seul
// vrai moyen, car le craft est serveur-autoritaire). fire-and-forget (retourne un IAwaiter).
static void WbSkipAll() {
    if (!fn_wb_skip) { LOOT_STATUS(TR(loot_grab_fail)); return; }
    int skipped = 0;
    for (const WbClassEntry& e : WB_CLASSES) {
        std::vector<void*> wbs = Il2CppFindObjects("Client.dll", "Assets.Core.Models.Builder.Workbench", e.cls);
        for (void* wb : wbs) {
            if (!wb || (uintptr_t)wb < 0x10000) continue;
            std::string recipe = WbCallStr(wb, "get_CurrentRecipeId");
            if (recipe.empty()) continue;      // pas de craft -> rien a skip (evite crash)
            fn_wb_skip(wb, mi_wb_skip);         // fire-and-forget
            skipped++;
        }
    }
    g_wbCount = skipped;
    LOOT_STATUS(skipped ? TR(loot_grabbed) : TR(loot_grab_fail));
    g_wbScanWant = true;                        // re-scan pour rafraichir
}

// ── OUVRIR LES COFFRES A DISTANCE : LootObjectModel.get_UnlockModel() ->
//    UnlockModel.Unlock(IEntity player, IArguments) sur chaque coffre de la zone,
//    sans avoir a le toucher. Anti-crash. (Combine avec "Instant Open" pour zero
//    delai.) On tente Unlock sur tous (l'anti-crash gere les deja-ouverts) -> pas de
//    dependance a get_IsUnlocked, donc compatible avec le toggle Unlock Stations.
static void LootOpenAll() {
    RadarFindPlayer();
    void* player = g_radPlayer;
    int opened = 0;
    // Coffres de la ZONE COURANTE (LocationModel.LootObjects), repli heap-scan global.
    void* curLoc = RadarCurLocationModel();
    bool ok0 = false;
    std::vector<void*> loots;
    if (curLoc) RadarCollValues(Il2CppInvokeSafeRet(curLoc, "get_LootObjects", 0, nullptr, &ok0), loots);
    if (loots.empty()) loots = Il2CppFindObjects("Client.dll", "Assets.Core.Models.LootObjects", "LootObjectModel");
    for (void* lo : loots) {
        if (!lo || (uintptr_t)lo < 0x10000) continue;
        bool ok = false;
        void* um = Il2CppInvokeSafeRet(lo, "get_UnlockModel", 0, nullptr, &ok);
        if (!ok || !um || (uintptr_t)um < 0x10000) continue;
        // NB : on NE lit PLUS get_IsUnlocked (le toggle Unlock Stations le force a true).
        // On tente Unlock sur tous : l'anti-crash gere les coffres deja ouverts.
        // Unlock(IEntity player, IArguments args=null)
        void* params[2] = { player, nullptr };
        bool ok2 = false;
        Il2CppInvokeSafeRet(um, "Unlock", 2, params, &ok2);
        if (ok2) opened++;
    }
    g_lootOpenedCount = opened;
    LOOT_STATUS(opened > 0 ? TR(loot_opened) : TR(loot_grab_fail));
}

// ── Helpers NPC (kill / friendly / TP) — definis ICI car ils utilisent RadarFindPlayer ──
static std::string NpcName(void* cm) {
    std::string n = IBReadStr(Il2CppCallPtrGetter(cm, "get_Name"));
    if (n.empty()) n = IBReadStr(Il2CppCallPtrGetter(cm, "get_Id"));
    if (n.empty()) n = "npc";
    return n;
}
static void NpcScanBuild() {                                // liste NPC (nom + pos + distance + ptr)
    RadarFindPlayer();
    V3 pp = g_radPlayerPos;
    std::vector<NpcRow> rows;
    // NPC de la ZONE COURANTE (LocationModel.Characters) -> plus de TP vers des NPC
    // d'autres zones (invisibles). Repli heap-scan global si enumeration vide.
    void* curLoc = RadarCurLocationModel();
    bool ok0 = false;
    std::vector<void*> v;
    if (curLoc) RadarCollValues(Il2CppInvokeSafeRet(curLoc, "get_Characters", 0, nullptr, &ok0), v);
    if (v.empty()) v = Il2CppFindObjects("Client.dll", "Assets.Core.Models.Characters", "CharacterModel");
    int n = (int)v.size(); if (n > 800) n = 800;
    for (int i = 0; i < n; i++) {
        void* cm = v[i];
        if (!cm || cm == g_radPlayer || (uintptr_t)cm < 0x10000) continue;
        if (get_IsPlayerCreated && get_IsPlayerCreated(cm)) continue;   // jamais le joueur
        V3 p = fn_char_getpos ? fn_char_getpos(cm, mi_char_getpos) : V3{0,0,0};
        float dx = p.x - pp.x, dz = p.z - pp.z;
        rows.push_back({ NpcName(cm), p, sqrtf(dx*dx + dz*dz), cm });
    }
    std::sort(rows.begin(), rows.end(), [](const NpcRow& a, const NpcRow& b){ return a.dist < b.dist; });
    g_npcCount = (int)rows.size();
    std::lock_guard<std::mutex> lk(g_npcMtx);
    g_npcBack.swap(rows);
    g_npcReady = true;
}
// VRAI KILL : StraightHit(int damage, HitSource=0) inflige des degats reels -> mort
// (pas un despawn). 999999 = one-shot. Anti-crash (runtime_invoke).
static void NpcKillAll() {
    RadarFindPlayer();
    int killed = 0;
    std::vector<void*> v = Il2CppFindObjects("Client.dll", "Assets.Core.Models.Characters", "CharacterModel");
    for (void* cm : v) {
        if (!cm || cm == g_radPlayer || (uintptr_t)cm < 0x10000) continue;
        if (get_IsPlayerCreated && get_IsPlayerCreated(cm)) continue;
        if (g_npcSearch[0] && !IBContainsCI(NpcName(cm), g_npcSearch)) continue;
        int dmg = 999999, hs = 0; void* params[2] = { &dmg, &hs }; bool ok = false;
        Il2CppInvokeSafeRet(cm, "StraightHit", 2, params, &ok);
        if (ok) killed++;
    }
    g_npcActed = killed;
    NPC_STATUS(killed > 0 ? TR(npc_killed) : TR(npc_none));
    g_npcScanWant = true;                                   // rafraichir la liste
}
// VRAI FRIENDLY : SetParties("player") met le NPC dans la faction du joueur -> ne
// t'attaque plus (l'aggression seule ne suffit pas). + AggressionLevel=0 en renfort.
static void NpcFriendlyAll() {
    RadarFindPlayer();
    void* playerStr = (void*)Il2CppString::Create("player");
    int cnt = 0;
    std::vector<void*> v = Il2CppFindObjects("Client.dll", "Assets.Core.Models.Characters", "CharacterModel");
    for (void* cm : v) {
        if (!cm || cm == g_radPlayer || (uintptr_t)cm < 0x10000) continue;
        if (get_IsPlayerCreated && get_IsPlayerCreated(cm)) continue;
        if (g_npcSearch[0] && !IBContainsCI(NpcName(cm), g_npcSearch)) continue;
        if (playerStr) Il2CppInvokeSafeObjArg(cm, "SetParties", playerStr);
        Il2CppCallVoidIntArg(cm, "set_AggressionLevel", 0);
        cnt++;
    }
    g_npcActed = cnt;
    NPC_STATUS(cnt > 0 ? TR(npc_friended) : TR(npc_none));
}
// TP : position LIVE du NPC (relue si le ptr est toujours vivant) + petit decalage
// pour ne pas atterrir dans le NPC. Repli sur la position memorisee si despawn.
static void NpcDoTp() {
    RadarFindPlayer();
    if (!g_radPlayer || !fn_char_setpos) { NPC_STATUS(TR(rad_noplayer)); return; }
    V3 dst = g_npcTpPos;
    if (g_npcTpPtr && fn_char_getpos) {                     // valider le ptr contre le tas vivant
        std::vector<void*> v = Il2CppFindObjects("Client.dll", "Assets.Core.Models.Characters", "CharacterModel");
        for (void* cm : v) if (cm == g_npcTpPtr) { dst = fn_char_getpos(cm, mi_char_getpos); break; }
    }
    dst.x += 1.5f;                                          // a cote, pas dessus
    fn_char_setpos(g_radPlayer, dst, true, false, true, false, mi_char_setpos);
    NPC_STATUS(TR(rad_tpdone));
}

// Traitement des demandes NPC (partage) : appele par SpawnGameTick (page Spawn).
void SpawnNpcTick() {
    RadarResolve();
    if (g_npcTpWant)      { g_npcTpWant = false; NpcDoTp(); }
    if (g_npcKillWant)    { g_npcKillWant = false; NpcKillAll(); }
    if (g_npcFriendlyWant){ g_npcFriendlyWant = false; NpcFriendlyAll(); }
    if (g_npcScanWant)    { g_npcScanWant = false; NpcScanBuild(); }
}

// ═══════════════════════════════════════════════════════════════════════
//  TELEPORT DE LOCATION (changer de zone sans passer par la map)
//  GameManager.LocationsManager -> get_GlobalMap().get_Description().get_Locations()
//     = Dictionary<string, GlobalMapLocationDescription> (id -> desc de CHAQUE location).
//  Voyage via GlobalMapMovement (LocationsManager._globalMapMovement) :
//     MoveToPoint(desc) + BoostMovement() (finit le trajet instant.) + EnterCurrentLocation().
//  "Home" : SetLocationToHome() + EnterCurrentLocation().
//  NB : voyage server-authoritative -> on utilise les primitives DU JEU (boost = action
//  legitime) + anti-crash. Combine avec FreeTravel (cout nul). Best-effort.
// ═══════════════════════════════════════════════════════════════════════
static std::mutex               g_tpMtx;
static std::vector<std::string> g_tpList, g_tpBack;
static volatile bool            g_tpReady = false, g_tpScanWant = false, g_tpGoWant = false, g_tpHomeWant = false;
static char                     g_tpSelId[96]  = "";
static char                     g_tpSearch[64] = "";
static char                     g_tpCurLoc[96] = "";        // id de la location actuelle
static const char*              g_tpStatus = nullptr;
static size_t                   g_off_lmMovement = 0x28;    // LocationsManager._globalMapMovement (auto-resolu)

static void* TpLocationsManager() {
    bool ok = false; void* gm = RadarGameManager();
    if (!gm) return nullptr;
    void* lm = Il2CppInvokeSafeRet(gm, "get_LocationsManager", 0, nullptr, &ok);
    return (ok && lm && (uintptr_t)lm >= 0x10000) ? lm : nullptr;
}
// Enumere un Dictionary<string,V> (mscorlib) -> (cle, valeur).
static void TpDictKV(void* dict, std::vector<std::pair<std::string,void*>>& out) {
    if (!dict || (uintptr_t)dict < 0x10000) return;
    void* entries = *(void**)((char*)dict + 0x18);
    int   count   = *(int*)((char*)dict + 0x20);
    if (!entries || (uintptr_t)entries < 0x10000 || count <= 0 || count > 20000) return;
    char* d = (char*)entries + 0x20;
    for (int i = 0; i < count; i++) {
        char* e = d + (size_t)i * 0x18;
        if (*(int*)(e + 0x0) < 0) continue;
        void* k = *(void**)(e + 0x8), *v = *(void**)(e + 0x10);
        if (!k) continue;
        std::string id = IBReadStr(k);
        if (!id.empty()) out.push_back(std::make_pair(id, v));
    }
}
// GlobalMapDescription.Locations = Dict<string, GlobalMapLocationDescription>.
static void* TpLocationsDict(void* lm) {
    if (!lm) return nullptr; bool ok = false;
    void* gmm = Il2CppInvokeSafeRet(lm, "get_GlobalMap", 0, nullptr, &ok);
    if (!ok || !gmm || (uintptr_t)gmm < 0x10000) return nullptr;
    void* desc = Il2CppInvokeSafeRet(gmm, "get_Description", 0, nullptr, &ok);
    if (!ok || !desc || (uintptr_t)desc < 0x10000) return nullptr;
    void* dict = Il2CppInvokeSafeRet(desc, "get_Locations", 0, nullptr, &ok);
    return (ok && dict && (uintptr_t)dict >= 0x10000) ? dict : nullptr;
}
static void* TpMovement(void* lm) {
    if (!lm) return nullptr;
    static bool res = false;
    if (!res) { res = true; size_t o = Il2CppGetFieldOffset("Client.dll", "Assets.Core.Manager", "LocationsManager", "_globalMapMovement"); if (o && o <= 0x400u) g_off_lmMovement = o; }
    void* mv = *(void**)((char*)lm + g_off_lmMovement);
    return (mv && (uintptr_t)mv >= 0x10000) ? mv : nullptr;
}
static void TpScan() {
    std::vector<std::string> rows;
    void* lm = TpLocationsManager();
    if (lm) {
        bool ok = false;
        std::string cur = IBReadStr(Il2CppInvokeSafeRet(lm, "GetCurrentLocationId", 0, nullptr, &ok));
        snprintf(g_tpCurLoc, sizeof(g_tpCurLoc), "%s", cur.empty() ? "?" : cur.c_str());
        std::vector<std::pair<std::string,void*>> kv; TpDictKV(TpLocationsDict(lm), kv);
        for (auto& p : kv) rows.push_back(p.first);
    }
    std::sort(rows.begin(), rows.end());
    std::lock_guard<std::mutex> lk(g_tpMtx);
    g_tpBack.swap(rows); g_tpReady = true;
}
static void TpGo() {
    if (!g_tpSelId[0]) { g_tpStatus = TR(tp_nosel); return; }
    void* lm = TpLocationsManager();
    void* mv = TpMovement(lm);
    if (!lm || !mv) { g_tpStatus = TR(tp_fail); return; }
    std::vector<std::pair<std::string,void*>> kv; TpDictKV(TpLocationsDict(lm), kv);
    void* desc = nullptr;
    for (auto& p : kv) if (p.first == g_tpSelId) { desc = p.second; break; }
    if (!desc || (uintptr_t)desc < 0x10000) { g_tpStatus = TR(tp_fail); return; }
    bool ok = false;
    void* dparam[1] = { desc };
    Il2CppInvokeSafeRet(mv, "MoveToPoint", 1, dparam, &ok);   // vise la destination
    Il2CppInvokeSafe0(mv, "BoostMovement");                   // finit le trajet instant.
    Il2CppInvokeSafe0(mv, "EnterCurrentLocation");            // entre dans la location
    g_tpStatus = ok ? TR(tp_done) : TR(tp_fail);
}
static void TpHome() {
    void* lm = TpLocationsManager();
    void* mv = TpMovement(lm);
    if (!mv) { g_tpStatus = TR(tp_fail); return; }
    Il2CppInvokeSafe0(mv, "SetLocationToHome");
    Il2CppInvokeSafe0(mv, "EnterCurrentLocation");
    g_tpStatus = TR(tp_done);
}

static void RadarTick() {
    RadarResolve();
    if (g_radTpReq)    { g_radTpReq = false; RadarDoTp(); g_radWant = true; return; }
    if (g_lootScanWant){ g_lootScanWant = false; LootScanBuild(); }
    if (g_lootGrabWant){ g_lootGrabWant = false; LootGrab(); }
    if (g_lootOpenWant){ g_lootOpenWant = false; LootOpenAll(); }
    if (g_tpScanWant)  { g_tpScanWant = false; TpScan(); }
    if (g_tpGoWant)    { g_tpGoWant   = false; TpGo();   }
    if (g_tpHomeWant)  { g_tpHomeWant = false; TpHome(); }
    if (g_radWant)     { g_radWant  = false; RadarBuild(); }
}
void RadarGameTick() { if (!g_radInit) return; RadarTick(); }

// ── Controller Workbench : tick dedie (scan / collecte / set qty) ──
void WorkbenchGameTick() {
    if (!g_wbInit) return;
    RadarResolve();   // resout fn_wb_output + offsets (idempotent)
    if (g_wbSkipWant)   { g_wbSkipWant   = false; WbSkipAll(); }
    if (g_wbScanWant)   { g_wbScanWant   = false; WbBuildView(); }
    if (g_wbSetQtyWant) { g_wbSetQtyWant = false; WbSetOutputQty(); }
    if (g_wbCollectWant){ g_wbCollectWant= false; WbCollect(); }
}

// ─────────────────────────────────────────────────────────────────────
//  UI
// ─────────────────────────────────────────────────────────────────────
static ImU32 RadColor(int t) {
    if (t == RAD_NPC)  return IM_COL32(255, 80, 70, 255);
    if (t == RAD_LOOT) return IM_COL32(255, 200, 60, 255);
    return IM_COL32(70, 200, 255, 255);                        // structure
}
static const char* RadTypeName(int t) {
    if (t == RAD_NPC)  return TR(rad_npc);
    if (t == RAD_LOOT) return TR(rad_loot);
    return TR(rad_struct);
}
// Inverse le signe de la valeur dans le buffer (pour coords negatives).
static void RadSign(char* buf, size_t sz) {
    if (buf[0] == '-') { memmove(buf, buf + 1, strlen(buf) + 1); }
    else { size_t l = strlen(buf); if (l + 1 < sz) { memmove(buf + 1, buf, l + 1); buf[0] = '-'; } }
}
// Champ d'axe : bouton +/- (signe) + champ numerique (clavier).
static void RadAxis(const char* tag, const char* label, char* buf, size_t sz, float sc) {
    ImGui::PushID(tag);
    ImGui::TextUnformatted(label); ImGui::SameLine();
    if (ImGui::Button((buf[0] == '-') ? "-###sgn" : "+###sgn", ImVec2(26 * sc, 0))) RadSign(buf, sz);
    ImGui::SameLine();
    IBNumericField("v", buf, sz, 86 * sc);
    ImGui::PopID();
}

void DrawRadar() {
    ImGui::PushID("ldoe_radar");
    if (!g_radInit) { g_radInit = true; g_radWant = true; g_tpScanWant = true; }

    if (g_radReady) { std::lock_guard<std::mutex> lk(g_radMtx); g_radRows = g_radBack; g_radReady = false; }
    if (g_radStatusSeq != g_radStatusSeen) {
        g_radStatusSeen = g_radStatusSeq;
        if (g_radStatusId != nullptr) ShowToast(g_radStatusId, g_radStatusId == TR(rad_tpdone));
    }

    const ImVec4 ORANGE(1.0f,0.80f,0.30f,1.0f), GREY(0.6f,0.6f,0.6f,1.0f), GREEN(0.45f,1.0f,0.55f,1.0f);
    float sc = g_MenuScale;

    ImGui::TextColored(ORANGE, "%s", TR(rad_title));
    ImGui::SameLine();
    if (ImGui::SmallButton(ICON_FA_DOWNLOAD "###radref")) g_radWant = true;

    // filtres de type
    if (ImGui::Checkbox(TR(rad_npc),    &g_radNpc))    g_radWant = true; ImGui::SameLine();
    if (ImGui::Checkbox(TR(rad_loot),   &g_radLoot))   g_radWant = true; ImGui::SameLine();
    if (ImGui::Checkbox(TR(rad_struct), &g_radStruct)) g_radWant = true;
    ImGui::SetNextItemWidth(220 * sc);
    ImGui::SliderFloat(TR(rad_range), &g_radRange, 10.0f, 500.0f, "%.0f m");

    if (!g_radPlayerKnown)
        ImGui::TextColored(GREY, "%s", TR(rad_noplayer));
    ImGui::TextDisabled("found  NPC %d  Loot %d  Struct %d", g_radCntNpc, g_radCntLoot, g_radCntStruct);

    // ── Radar visuel ──
    float rsz = 220.0f * sc;
    ImGui::BeginChild("##radarvis", ImVec2(rsz, rsz), false, ImGuiWindowFlags_NoScrollbar);
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 o = ImGui::GetCursorScreenPos();
        ImVec2 c(o.x + rsz * 0.5f, o.y + rsz * 0.5f);
        float R = rsz * 0.5f - 4.0f * sc;
        dl->AddCircleFilled(c, R, IM_COL32(14, 16, 22, 235), 64);
        dl->AddCircle(c, R, IM_COL32(255,255,255, 45), 64, 1.5f * sc);
        dl->AddCircle(c, R * 0.66f, IM_COL32(255,255,255, 22), 56, 1.0f * sc);
        dl->AddCircle(c, R * 0.33f, IM_COL32(255,255,255, 22), 48, 1.0f * sc);
        dl->AddLine(ImVec2(c.x - R, c.y), ImVec2(c.x + R, c.y), IM_COL32(255,255,255, 16), 1.0f);
        dl->AddLine(ImVec2(c.x, c.y - R), ImVec2(c.x, c.y + R), IM_COL32(255,255,255, 16), 1.0f);
        float range = g_radRange > 1.0f ? g_radRange : 1.0f;
        for (int i = 0; i < (int)g_radRows.size(); i++) {
            const RadBlip& b = g_radRows[i];
            if (b.dist > range) continue;
            if (b.type == RAD_NPC && !g_radNpc) continue;
            if (b.type == RAD_LOOT && !g_radLoot) continue;
            if (b.type == RAD_STRUCT && !g_radStruct) continue;
            float sx = c.x + ((b.pos.x - g_radPlayerPos.x) / range) * R;
            float sy = c.y - ((b.pos.z - g_radPlayerPos.z) / range) * R;
            dl->AddCircleFilled(ImVec2(sx, sy), 3.0f * sc, RadColor(b.type), 10);
        }
        dl->AddCircleFilled(c, 4.5f * sc, IM_COL32(80, 170, 255, 255), 16);
        dl->AddCircle(c, 4.5f * sc, IM_COL32(255,255,255, 220), 16, 1.5f * sc);
    }
    ImGui::EndChild();

    // ── Position + teleport manuel (avec signe +/-) ──
    ImGui::TextColored(ORANGE, "%s", TR(rad_curpos)); ImGui::SameLine();
    ImGui::TextColored(GREEN, "X %.1f  Y %.1f  Z %.1f", g_radPlayerPos.x, g_radPlayerPos.y, g_radPlayerPos.z);
    ImGui::TextColored(ORANGE, "%s", TR(rad_manual));
    RadAxis("ax", "X", g_radX, sizeof(g_radX), sc); ImGui::SameLine();
    RadAxis("ay", "Y", g_radY, sizeof(g_radY), sc); ImGui::SameLine();
    RadAxis("az", "Z", g_radZ, sizeof(g_radZ), sc);
    if (ImGui::Button(TR(rad_fill), ImVec2(175 * sc, 0))) {
        snprintf(g_radX, sizeof(g_radX), "%.1f", g_radPlayerPos.x);
        snprintf(g_radY, sizeof(g_radY), "%.1f", g_radPlayerPos.y);
        snprintf(g_radZ, sizeof(g_radZ), "%.1f", g_radPlayerPos.z);
    }
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f,0.45f,0.85f,1.0f));
    if (ImGui::Button(TR(rad_tp), ImVec2(175 * sc, 0)) && !g_radTpReq) {
        g_radTpDst.x = (float)atof(g_radX);
        g_radTpDst.y = (float)atof(g_radY);
        g_radTpDst.z = (float)atof(g_radZ);
        g_radTpReq = true;
    }
    ImGui::PopStyleColor();

    // ── Table : toutes les infos ──
    ImGui::Separator();
    ImGui::TextColored(ORANGE, "%s  (%d)", TR(rad_nearby), (int)g_radRows.size());
    static ImGuiTableFlags tf = ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY;
    if (ImGui::BeginTable("RadTable", 6, tf, ImVec2(0, 200 * sc))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 90 * sc);
        ImGui::TableSetupColumn("Dist", ImGuiTableColumnFlags_WidthFixed, 60 * sc);
        ImGui::TableSetupColumn("X",    ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Y",    ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Z",    ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("TP",   ImGuiTableColumnFlags_WidthFixed, 60 * sc);
        ImGui::TableHeadersRow();
        int shown = 0;
        for (int i = 0; i < (int)g_radRows.size() && shown < 80; i++) {
            const RadBlip& b = g_radRows[i];
            if (b.dist > g_radRange) continue;
            if (b.type == RAD_NPC && !g_radNpc) continue;
            if (b.type == RAD_LOOT && !g_radLoot) continue;
            if (b.type == RAD_STRUCT && !g_radStruct) continue;
            ImGui::PushID(i);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImU32 col = RadColor(b.type);
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(col), "%s", RadTypeName(b.type));
            ImGui::TableNextColumn(); ImGui::Text("%.0f m", b.dist);
            ImGui::TableNextColumn(); ImGui::Text("%.0f", b.pos.x);
            ImGui::TableNextColumn(); ImGui::Text("%.0f", b.pos.y);
            ImGui::TableNextColumn(); ImGui::Text("%.0f", b.pos.z);
            ImGui::TableNextColumn();
            if (ImGui::SmallButton(TR(rad_tp)) && !g_radTpReq) { g_radTpDst = b.pos; g_radTpReq = true; }
            ImGui::PopID();
            shown++;
        }
        ImGui::EndTable();
    }

    // ─────────────────────── LOOT DE LA ZONE (voir + recuperer sans ouvrir) ───────────────────────
    ImGui::Separator();
    ImGui::TextColored(ORANGE, "%s", TR(loot_title));
    if (g_lootStatusSeq != g_lootStatusSeen) { g_lootStatusSeen = g_lootStatusSeq; if (g_lootStatus) ShowToast(g_lootStatus, g_lootStatus == TR(loot_grabbed)); }
    ImGui::TextWrapped("%s", TR(loot_desc));

    if (ImGui::Button(TR(loot_scan), ImVec2(160 * sc, 0))) g_lootScanWant = true;
    ImGui::SameLine();
    ImGui::Checkbox(TR(loot_near), &g_lootNearOnly);   // filtrer sur le rayon radar (sinon = tout le chargement)
    // OUVRIR TOUS LES COFFRES A DISTANCE (sans les toucher). Combine avec "Instant Open".
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f,0.45f,0.85f,1.0f));
    if (ImGui::Button(TR(loot_open), ImVec2(230 * sc, 0)) && !g_lootOpenWant) g_lootOpenWant = true;
    ImGui::PopStyleColor();
    if (g_lootOpenedCount > 0) { ImGui::SameLine(); ImGui::TextColored(GREEN, "%d", g_lootOpenedCount); }

    std::vector<LootItem> view;
    { std::lock_guard<std::mutex> lk(g_lootMtx); view = g_lootItems; }
    // DIAGNOSTIC : loot bruts trouves | NPC | conteneurs avec items | items uniques.
    //   Loot=0 -> rien trouve (pas dans une zone de loot). Loot>0 mais items=0 -> contenu
    //   cote serveur (rempli a l'ouverture) OU filtre trop strict (decoche "proche").
    ImGui::TextDisabled("Loot %d | NPC %d | %s %d | items %d",
                        g_lootFound, g_lootNpcFound, TR(loot_containers), g_lootContainers, (int)view.size());
    ImGui::TextColored(g_lootCurContainers > 0 ? ImVec4(0.45f,1.0f,0.55f,1.0f) : ImVec4(1.0f,0.6f,0.2f,1.0f),
                       ICON_FA_CIRCLE_CHECK " %s: %d / %d  (zone: %s)", TR(loot_here), g_lootCurContainers, g_lootContainers, g_lootCurLocId);

    // recherche (clavier) + tout cocher (sur le filtre courant)
    ImGui::SetNextItemWidth(200 * sc);
    ImGui::InputText("##lootsearch", g_lootSearch, sizeof(g_lootSearch), ImGuiInputTextFlags_ReadOnly);
    if (ImGui::IsItemClicked()) ActivateKeyboard(g_lootSearch, sizeof(g_lootSearch));
    ImGui::SameLine(); ImGui::TextDisabled("%s", TR(bp_search));
    ImGui::SameLine();
    if (ImGui::SmallButton(TR(loot_checkall)))
        for (auto& it : view) if (!g_lootSearch[0] || IBContainsCI(it.id, g_lootSearch)) lootToggle(it.id, true);

    // liste filtree + cases a cocher
    ImGui::BeginChild("##lootlist", ImVec2(0, 190 * sc), true);
    if (view.empty()) ImGui::TextColored(GREY, "%s", TR(loot_none));
    for (int i = 0; i < (int)view.size(); i++) {
        const LootItem& it = view[i];
        if (g_lootSearch[0] && !IBContainsCI(it.id, g_lootSearch)) continue;
        ImGui::PushID(i);
        bool chk = lootIsChecked(it.id);
        if (ImGui::Checkbox("##c", &chk)) lootToggle(it.id, chk);
        ImGui::SameLine(); ImGui::Text("%s", it.id.c_str());
        ImGui::SameLine(); ImGui::TextColored(GREEN, "x%ld", it.count);
        // provenance : zone actuelle (vert) vs autre zone / cache (orange)
        ImGui::SameLine();
        if (it.inCur) ImGui::TextColored(GREEN, "%s", TR(loot_here));
        else if (it.inOther) ImGui::TextColored(ImVec4(1.0f,0.6f,0.2f,1.0f), "%s", TR(loot_other));
        ImGui::PopID();
    }
    ImGui::EndChild();

    // actions (recuperer les coches -> inbox)
    int nchk = (int)g_lootChecked.size();
    ImGui::TextColored(nchk ? GREEN : GREY, "%s %d", TR(bp_checked), nchk);
    if (nchk > 0) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f,0.55f,0.30f,1.0f));
        if (ImGui::Button(TR(loot_grab), ImVec2(180 * sc, 0)) && !g_lootGrabWant) {
            { std::lock_guard<std::mutex> lk(g_lootMtx); g_lootGrabIds = g_lootChecked; }
            g_lootGrabWant = true;
        }
        ImGui::PopStyleColor();
        ImGui::SameLine();
        if (ImGui::Button(TR(bp_uncheck_all), ImVec2(130 * sc, 0))) g_lootChecked.clear();
    }

    // ─────────── TELEPORT LOCATION (changer de zone sans la map) ───────────
    ImGui::Spacing(); ImGui::Separator();
    if (g_tpReady) { std::lock_guard<std::mutex> lk(g_tpMtx); g_tpList = g_tpBack; g_tpReady = false; }
    ImGui::TextColored(ORANGE, ICON_FA_MAP_LOCATION_DOT "  %s", TR(tp_title));
    ImGui::Text("%s", TR(tp_current)); ImGui::SameLine();
    ImGui::TextColored((g_tpCurLoc[0] && g_tpCurLoc[0] != '?') ? GREEN : GREY, "%s", g_tpCurLoc[0] ? g_tpCurLoc : "?");
    ImGui::SameLine();
    if (ImGui::SmallButton(ICON_FA_ARROWS_ROTATE "##tprf")) g_tpScanWant = true;

    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f,0.45f,0.75f,1.0f));
    char homeBtn[64]; snprintf(homeBtn, sizeof(homeBtn), ICON_FA_HOUSE "  %s", TR(tp_home));
    if (ImGui::Button(homeBtn, ImVec2(160 * sc, 0)) && !g_tpHomeWant) g_tpHomeWant = true;
    ImGui::PopStyleColor();

    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##tpsearch", TR(tp_search), g_tpSearch, sizeof(g_tpSearch));
    if (ImGui::IsItemClicked()) ActivateKeyboard(g_tpSearch, sizeof(g_tpSearch));

    ImGui::BeginChild("##tplist", ImVec2(0, 150 * sc), true);
    int tpShown = 0;
    for (const std::string& id : g_tpList) {
        if (g_tpSearch[0] && !IBContainsCI(id, g_tpSearch)) continue;
        bool sel = (strcmp(id.c_str(), g_tpSelId) == 0);
        if (ImGui::Selectable(id.c_str(), sel)) snprintf(g_tpSelId, sizeof(g_tpSelId), "%s", id.c_str());
        tpShown++;
    }
    if (tpShown == 0) ImGui::TextColored(GREY, "%s", TR(tp_nolist));
    ImGui::EndChild();

    ImGui::Text("%s", TR(sp_selected)); ImGui::SameLine();
    ImGui::TextColored(g_tpSelId[0] ? GREEN : GREY, "%s", g_tpSelId[0] ? g_tpSelId : "-");

    bool canTp = g_tpSelId[0] && !g_tpGoWant;
    if (!canTp) ImGui::BeginDisabled();
    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.20f,0.55f,0.75f,1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.28f,0.68f,0.90f,1.0f));
    char tpBtn[96]; snprintf(tpBtn, sizeof(tpBtn), ICON_FA_PLANE "  %s", TR(tp_teleport));
    if (ImGui::Button(tpBtn, ImVec2(-1.0f, 38 * sc))) g_tpGoWant = true;
    ImGui::PopStyleColor(2);
    if (!canTp) ImGui::EndDisabled();

    if (g_tpStatus) ImGui::TextColored(GREEN, "%s", g_tpStatus);
    ImGui::TextColored(GREY, ICON_FA_CIRCLE_INFO "  %s", TR(tp_warn));

    if (g_radTpReq) ImGui::TextColored(ORANGE, "%s", TR(bp_processing));
    ImGui::PopID();
}

// ─────────────────────────────────────────────────────────────────────
//  Section NPC (kill / friendly / TP) — dessinee DANS le controller Spawn
//  (DrawSpawnNpc appelee depuis DrawSpawn ; les *Want sont traites par
//   SpawnGameTick). Les helpers/globals NPC sont definis plus haut.
// ─────────────────────────────────────────────────────────────────────
void DrawSpawnNpc() {
    const ImVec4 ORANGE(1.0f,0.80f,0.30f,1.0f), GREY(0.6f,0.6f,0.6f,1.0f), GREEN(0.45f,1.0f,0.55f,1.0f);
    float sc = g_MenuScale;
    (void)GREY;

    ImGui::Separator();
    ImGui::TextColored(ORANGE, ICON_FA_SKULL "  %s", TR(npc_title));
    if (g_npcStatusSeq != g_npcStatusSeen) { g_npcStatusSeen = g_npcStatusSeq; if (g_npcStatus) ShowToast(g_npcStatus, g_npcStatus == TR(rad_tpdone) || g_npcStatus == TR(npc_killed) || g_npcStatus == TR(npc_friended)); }

    if (g_npcReady) { std::lock_guard<std::mutex> lk(g_npcMtx); g_npcRows = g_npcBack; g_npcReady = false; }

    // filtre CATEGORIE (nom) + scan
    ImGui::SetNextItemWidth(200 * sc);
    ImGui::InputText("##npcsearch", g_npcSearch, sizeof(g_npcSearch), ImGuiInputTextFlags_ReadOnly);
    if (ImGui::IsItemClicked()) ActivateKeyboard(g_npcSearch, sizeof(g_npcSearch));
    ImGui::SameLine(); ImGui::TextDisabled("%s", TR(npc_search));
    ImGui::SameLine();
    if (ImGui::SmallButton(TR(wb_scan))) g_npcScanWant = true;

    // actions globales (respectent le filtre nom)
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.75f,0.20f,0.20f,1.0f));
    if (ImGui::Button(TR(npc_killall), ImVec2(175 * sc, 0)) && !g_npcKillWant) g_npcKillWant = true;
    ImGui::PopStyleColor();
    ImGui::SameLine();
    // Pacify = TOGGLE global (patch AI HaveTarget->false) : aucun NPC n'attaque, animaux
    // ET zombies. Bien plus fiable que set_AggressionLevel/SetParties (qui n'agissent pas
    // sur l'IA des animaux). On declenche aussi un SetParties one-shot en bonus (humains).
    if (ImGui::Checkbox(TR(npc_friendly), &var.NpcPacify)) {
        // Meme methode que Freeze zombies : ApplyPresets pilote le patch commun.
        ApplyPresets();
        if (var.NpcPacify) g_npcFriendlyWant = true;
    }
    ImGui::SameLine(); ImGui::TextDisabled("NPC %d", g_npcCount);

    // liste des NPC (nom + distance + TP)
    static ImGuiTableFlags ntf = ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY;
    if (ImGui::BeginTable("NpcTable", 3, ntf, ImVec2(0, 175 * sc))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn(TR(npc_title), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Dist", ImGuiTableColumnFlags_WidthFixed, 60 * sc);
        ImGui::TableSetupColumn(TR(rad_tp),  ImGuiTableColumnFlags_WidthFixed, 60 * sc);
        ImGui::TableHeadersRow();
        int shownN = 0;
        for (int i = 0; i < (int)g_npcRows.size() && shownN < 120; i++) {
            const NpcRow& r = g_npcRows[i];
            if (g_npcSearch[0] && !IBContainsCI(r.name, g_npcSearch)) continue;
            ImGui::PushID(i);
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::TextUnformatted(r.name.c_str());
            ImGui::TableNextColumn(); ImGui::Text("%.0f m", r.dist);
            ImGui::TableNextColumn();
            if (ImGui::SmallButton(TR(rad_tp)) && !g_npcTpWant) { g_npcTpPos = r.pos; g_npcTpPtr = r.ptr; g_npcTpWant = true; }
            ImGui::PopID();
            shownN++;
        }
        ImGui::EndTable();
    }
}

// ─────────────────────────────────────────────────────────────────────
//  Controller WORKBENCH : moniteur des etablis + collecte + set quantite
// ─────────────────────────────────────────────────────────────────────
void DrawWorkbench() {
    ImGui::PushID("ldoe_workbench");
    if (!g_wbInit) { g_wbInit = true; g_wbScanWant = true; }   // 1er open -> scan auto

    if (g_lootStatusSeq != g_lootStatusSeen) { g_lootStatusSeen = g_lootStatusSeq; if (g_lootStatus) ShowToast(g_lootStatus, g_lootStatus == TR(loot_grabbed)); }

    const ImVec4 ORANGE(1.0f,0.80f,0.30f,1.0f), GREEN(0.45f,1.0f,0.55f,1.0f), GREY(0.6f,0.6f,0.6f,1.0f);
    float sc = g_MenuScale;

    ImGui::TextColored(ORANGE, "%s", TR(wb_title));
    if (ImGui::Button(TR(wb_scan), ImVec2(140 * sc, 0))) g_wbScanWant = true;
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.55f,0.35f,0.15f,1.0f));
    if (ImGui::Button(TR(wb_collect), ImVec2(180 * sc, 0)) && !g_wbCollectWant) g_wbCollectWant = true;
    ImGui::PopStyleColor();

    // LE VRAI "terminer" : Skip() = commande serveur (gratuite via Free Skip) qui finit
    // reellement le craft. (Fast Workbench ne fait qu'afficher 100%, sans produire.)
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f,0.55f,0.30f,1.0f));
    if (ImGui::Button(TR(wb_skipall), ImVec2(-1.0f, 0)) && !g_wbSkipWant) g_wbSkipWant = true;
    ImGui::PopStyleColor();

    // (Ancien toggle "Fast Workbench" v1 retire : son patch etait desactive dans
    //  ApplyPresets, la case ne faisait rien. Le Fast Workbench actif est dans S+Feature.)
    if (ImGui::Checkbox(TR(cb_free_skip_craft), &var.FreeSkipCraft)) ApplyPresets();

    // changer la quantite de TOUTES les sorties (deja finies) -> puis Collect
    ImGui::TextUnformatted(TR(bp_qty)); ImGui::SameLine();
    IBNumericField("wbqty", g_wbSetQtyBuf, sizeof(g_wbSetQtyBuf), 110 * sc);
    ImGui::SameLine();
    if (ImGui::Button(TR(wb_setqty), ImVec2(180 * sc, 0)) && !g_wbSetQtyWant) g_wbSetQtyWant = true;

    ImGui::Separator();
    std::vector<WbInfo> wbrows;
    { std::lock_guard<std::mutex> lk(g_wbViewMtx); wbrows = g_wbView; }
    if (wbrows.empty()) { ImGui::TextDisabled("%s", TR(wb_none)); ImGui::PopID(); return; }
    if (ImGui::BeginTable("WbTable2", 6, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY, ImVec2(0, 0))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Etabli", ImGuiTableColumnFlags_WidthFixed, 90 * sc);
        ImGui::TableSetupColumn("Craft",  ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("File",   ImGuiTableColumnFlags_WidthFixed, 42 * sc);   // en attente
        ImGui::TableSetupColumn("%",      ImGuiTableColumnFlags_WidthFixed, 40 * sc);
        ImGui::TableSetupColumn("Temps",  ImGuiTableColumnFlags_WidthFixed, 58 * sc);
        ImGui::TableSetupColumn("Sortie", ImGuiTableColumnFlags_WidthFixed, 48 * sc);
        ImGui::TableHeadersRow();
        for (int i = 0; i < (int)wbrows.size(); i++) {
            const WbInfo& w = wbrows[i];
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::TextColored(ImVec4(0.7f,0.85f,1.0f,1.0f), "%s", w.name.c_str());
            ImGui::TableNextColumn(); ImGui::Text("%s", w.recipe.c_str());
            ImGui::TableNextColumn(); ImGui::TextColored(w.queue > 0 ? ORANGE : GREY, "%d", w.queue);
            ImGui::TableNextColumn(); ImGui::Text("%.0f", w.progress * 100.0f);
            ImGui::TableNextColumn();
            int t = (int)w.timeLeft;
            if (t <= 0)       ImGui::TextColored(GREEN, "OK");
            else if (t < 60)  ImGui::Text("%ds", t);
            else              ImGui::Text("%dm%02d", t / 60, t % 60);
            ImGui::TableNextColumn(); ImGui::TextColored(w.outQty > 0 ? GREEN : GREY, "%d", w.outQty);
        }
        ImGui::EndTable();
    }
    ImGui::PopID();
}
