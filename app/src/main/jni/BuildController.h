// =====================================================================
//  BuildController.h — Voir / supprimer les BUILDS POSES, classes par categorie.
//
//  Dump LastDay-v1.49.5 (Client.dll) :
//    BuilderModel (Core.Models.Builder.BuilderModel) tient les 4 collections :
//        <Foundations> @0x80 = IGradableBuildingsCollection (sols/fondations)
//        <Walls>       @0x88 = IGradableBuildingsCollection (murs)
//        <Furnitures>  @0x90 = IFurnitureBuildings          (meubles)
//        <WallDecors>  @0x98 = IFurnitureBuildings          (decos murales/posters)
//    -> il faut traiter les 4, pas juste une. (Bug precedent : seule
//       l'instance la plus remplie etait nettoyee, le poster restait.)
//
//    FurnitureBuildings (...BuildingCollections.FurnitureBuildings)
//        _buildings      @0x28 = Dictionary<string guid, IFurnitureBuilding>
//        _typedBuildings @0x30 = Dictionary<string TYPE, IList<IFurnitureBuilding>>
//        RemoveItem(string index) | Clear()
//    GradableBuildingsCollectionCollection (...BuildingCollections.GradableBuildings)
//        _buildings @0x20 = Dictionary<string guid, IGradableBuilding>
//        RemoveItem(string index) | Clear()
//    Dictionary<K,V> : _entries @0x18 | _count @0x20 ; Entry{hash@0,next@4,key@8,val@0x10}(0x18)
//    List<T>         : _items @0x10 | _size @0x18 ; donnees du tableau a +0x20.
//
//  Le TYPE de chaque meuble = la CLE de _typedBuildings (lecture de dict,
//  fiable). Chaque meuble est relie a son guid via _buildings (ptr -> guid).
//  IBuilding.X/Y = coords de GRILLE (pas monde) -> pas de teleport fiable.
//
//  Heap-walk SEULEMENT a la demande (anti-freeze). Suppression de masse
//  protegee par la popup 10 s ; suppression d'un build = instantanee.
//
//  Inclure APRES Languages.h, Globals.h, Toast.h, InboxAddItem.h (IBReadStr).
// =====================================================================
#pragma once

#include <vector>
#include <string>
#include <utility>
#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include "AutoUpdate/Il2CppLiveness.h"

static const char* BLD_IMG   = "Client.dll";
static const char* BLD_MSCOR = "mscorlib.dll";                                                  // BCL
static const char* BLD_NSBM  = "Core.Models.Builder";                                           // BuilderModel
static const char* BLD_NSF   = "Assets.Core.Models.Builder.BuildingCollections.FurnitureBuildings";
static const char* BLD_NSG   = "Assets.Core.Models.Builder.BuildingCollections.GradableBuildings";
static const char* BLD_NSGEN = "System.Collections.Generic";

// === Offsets resolus en AUTO par IL2CPP (BuildResolve). Les valeurs ici ne
//     sont que des replis si la resolution echoue. Rien a mettre a jour a la main.
static size_t off_bm_found = 0, off_bm_walls = 0, off_bm_furn = 0, off_bm_decor = 0;
static size_t off_furn_buildings = 0, off_furn_typed = 0, off_grad_buildings = 0;
static size_t off_grad_grade = 0;       // GradableBuilding._grade (niveau actuel, 0-based)
static size_t off_graddesc_grades = 0;  // GradableBuildingDescription._grades (IList -> count = niveau max)
static size_t off_dict_entries = 0, off_dict_count = 0;
static size_t off_list_items = 0, off_list_size = 0;
static size_t off_refs_furn = 0;   // References.BuilderFurnitures (Dictionary<id, IFurnitureBuildingDescription>)
static size_t off_loc_current = 0;  // LocationsManager._current (LocationModel courante)
static size_t off_loc_builder = 0;  // LocationModel.<BuilderModel> (IBuilderModel)
// Building<T>._innerDescription : champ generique (pas de classe concrete connue
// pour le resoudre) -> best-effort. Le swap copie ce champ d'un build a l'autre
// (meme offset, meme type de ptr) donc reste crash-safe meme si l'offset differe.
static const size_t BLD_OFF_INNERDESC = 0x98;

// === Constantes d'ABI il2cpp/.NET (PAS des champs du jeu : invariantes entre versions).
static const size_t BLD_ARR_DATA  = 0x20;  // debut des donnees d'un tableau il2cpp
static const size_t BLD_ENTRY_SZ  = 0x18;  // Dictionary.Entry<ref,ref> : taille
static const size_t BLD_ENTRY_KEY = 0x08;  // Entry.key    (hashCode@0x0, next@0x4)
static const size_t BLD_ENTRY_VAL = 0x10;  // Entry.value
static const size_t BLD_PTR_SZ    = 0x08;  // taille d'un pointeur (arm64)

// category : 0=Building(structures) 1=Workbenches 2=Furniture 3=Special 4=Decorations
struct BuildRow { void* coll; int isGrad; std::string guid; std::string type; int category; void* build; void* desc;
                  int grade = -1; int maxGrade = -1; };   // gradables (floor/wall) : niveau actuel / max

static bool          g_buildInit = false;
static volatile bool g_buildWant = false;
static bool          g_build_resolved = false;
static int           g_buildFilter = -1;     // -1 = toutes les categories

static std::mutex            g_buildMtx;
static std::vector<BuildRow> g_buildRows, g_buildBack;
static volatile bool         g_buildReady = false;

// les 4 collections de la base courante
static void*        g_collFurn  = nullptr;   // Furnitures
static void*        g_collDecor = nullptr;   // WallDecors
static void*        g_collFound = nullptr;   // Foundations
static void*        g_collWalls = nullptr;   // Walls
static volatile int g_buildFurnCount = 0, g_buildGradCount = 0;

static volatile int g_buildPend = 0;          // 0=rien 3=clear tout 4=remove un 5=upgrade 6=replace-desc
static char         g_buildRmGuid[80] = "";
static void*        g_buildRmColl = nullptr;
static int          g_buildRmIsGrad = 0;
static int          g_buildConfirmKind = 0;
static float        g_buildHold = 0.0f;
// amelioration : build cible de Grade(player)
static void* volatile g_replaceBuild = nullptr;
static volatile int    g_setGradeTo  = -1;    // niveau cible pour SetGrade (bouton Max)

// ── REMPLACER TOUT PAR TOUT : catalogue complet des types (References.BuilderFurnitures
//    = DebugDictionary<string id, IFurnitureBuildingDescription> -> meme layout qu'un
//    Dictionary). On ecrit la description choisie dans _innerDescription du build cible.
static void* volatile g_replaceDesc = nullptr;                        // description a ecrire
static std::vector<std::pair<std::string,void*>> g_catalog;          // (id, desc*) trie
static bool  g_catalogLoaded = false;
static char  g_catSearch[64]  = "";                                  // filtre de recherche
static std::string g_replaceTargetType;                              // type du build en cours de remplacement
static bool  g_showCatalog = false;                                  // panneau catalogue inline visible (pas une modale : compatible clavier virtuel)

// recherche insensible a la casse (BuildController est inclus avant ValueEditor -> pas de VEContainsCI)
static bool BuildMatchCI(const std::string& hay, const char* needle) {
    if (!needle || !needle[0]) return true;
    std::string h = hay, n = needle;
    for (char& c : h) c = (char)tolower((unsigned char)c);
    for (char& c : n) c = (char)tolower((unsigned char)c);
    return h.find(n) != std::string::npos;
}

static const char*          g_buildStatusId = nullptr;
static volatile int g_buildStatusSeq = 0;
static int          g_buildStatusSeen = 0;
#define BUILD_STATUS(id) do { g_buildStatusId = (id); g_buildStatusSeq++; } while (0)

static void (*fn_furn_clear)(void*, void*)        = nullptr; static void* mi_furn_clear  = nullptr;
static void (*fn_furn_remove)(void*, void*, void*)= nullptr; static void* mi_furn_remove = nullptr;
static void (*fn_grad_clear)(void*, void*)        = nullptr; static void* mi_grad_clear  = nullptr;
static void (*fn_grad_remove)(void*, void*, void*)= nullptr; static void* mi_grad_remove = nullptr;
// BuilderModel.BuildFurnitureOnClient(this, player, location, guid, desc, x, y, rot, sendEvent, ignorePrice, mi)
static void* (*fn_build_furn)(void*,void*,void*,void*,void*,int,int,int,bool,bool,void*) = nullptr;
static void* mi_build_furn = nullptr;
static void* (*fn_new_index)(void*) = nullptr; static void* mi_new_index = nullptr; // FurnitureBuildings.GetNewUniqueIndex (static)
static void* g_builderModel = nullptr;   // instance BuilderModel

// Resout un offset de champ via IL2CPP ; repli (fb) si echec / valeur aberrante.
static size_t BFieldOff(const char* img, const char* ns, const char* cls, const char* field, size_t fb) {
    size_t o = Il2CppGetFieldOffset(img, ns, cls, field);
    return (o == (size_t)-1 || o < 0x10 || o > 0x400) ? fb : o;
}

static void BuildResolve() {
    if (g_build_resolved) return;
    g_build_resolved = true;
    // --- offsets de champs : 100% auto (IL2CPP), repli = valeur connue ---
    off_bm_found = BFieldOff(BLD_IMG, BLD_NSBM, "BuilderModel", "<Foundations>k__BackingField", 0x80);
    off_bm_walls = BFieldOff(BLD_IMG, BLD_NSBM, "BuilderModel", "<Walls>k__BackingField",       0x88);
    off_bm_furn  = BFieldOff(BLD_IMG, BLD_NSBM, "BuilderModel", "<Furnitures>k__BackingField",  0x90);
    off_bm_decor = BFieldOff(BLD_IMG, BLD_NSBM, "BuilderModel", "<WallDecors>k__BackingField",  0x98);
    off_furn_buildings = BFieldOff(BLD_IMG, BLD_NSF, "FurnitureBuildings", "_buildings",      0x28);
    off_furn_typed     = BFieldOff(BLD_IMG, BLD_NSF, "FurnitureBuildings", "_typedBuildings", 0x30);
    off_grad_buildings = BFieldOff(BLD_IMG, BLD_NSG, "GradableBuildingsCollectionCollection", "_buildings", 0x20);
    off_grad_grade      = BFieldOff(BLD_IMG, "Assets.Core.Models.Builder.Building", "GradableBuilding",            "_grade",  0xC8);
    off_graddesc_grades = BFieldOff(BLD_IMG, "Assets.Core.Models.Builder.Building", "GradableBuildingDescription", "_grades", 0x18);
    off_dict_entries = BFieldOff(BLD_MSCOR, BLD_NSGEN, "Dictionary`2", "_entries", 0x18);
    off_dict_count   = BFieldOff(BLD_MSCOR, BLD_NSGEN, "Dictionary`2", "_count",   0x20);
    off_list_items   = BFieldOff(BLD_MSCOR, BLD_NSGEN, "List`1", "_items", 0x10);
    off_list_size    = BFieldOff(BLD_MSCOR, BLD_NSGEN, "List`1", "_size",  0x18);
    off_refs_furn    = BFieldOff(BLD_IMG, "Client.Models.References", "References", "<BuilderFurnitures>k__BackingField", 0x270);
    off_loc_current  = BFieldOff(BLD_IMG, "Assets.Core.Manager", "LocationsManager", "_current", 0x38);
    off_loc_builder  = BFieldOff(BLD_IMG, "Assets.Core.Models.Users", "LocationModel", "<BuilderModel>k__BackingField", 0xF0);
    // --- methodes : deja en auto ---
    fn_build_furn = (void*(*)(void*,void*,void*,void*,void*,int,int,int,bool,bool,void*))
                    Il2CppGetMethodOffset(BLD_IMG, BLD_NSBM, "BuilderModel", "BuildFurnitureOnClient", 9);
    mi_build_furn = Il2CppGetMethod      (BLD_IMG, BLD_NSBM, "BuilderModel", "BuildFurnitureOnClient", 9);
    fn_new_index  = (void*(*)(void*)) Il2CppGetMethodOffset(BLD_IMG, BLD_NSF, "FurnitureBuildings", "GetNewUniqueIndex", 0);
    mi_new_index  =                   Il2CppGetMethod      (BLD_IMG, BLD_NSF, "FurnitureBuildings", "GetNewUniqueIndex", 0);
    fn_furn_clear  = (void(*)(void*,void*))  Il2CppGetMethodOffset(BLD_IMG, BLD_NSF, "FurnitureBuildings", "Clear", 0);
    mi_furn_clear  =                         Il2CppGetMethod      (BLD_IMG, BLD_NSF, "FurnitureBuildings", "Clear", 0);
    fn_furn_remove = (void(*)(void*,void*,void*)) Il2CppGetMethodOffset(BLD_IMG, BLD_NSF, "FurnitureBuildings", "RemoveItem", 1);
    mi_furn_remove =                         Il2CppGetMethod      (BLD_IMG, BLD_NSF, "FurnitureBuildings", "RemoveItem", 1);
    fn_grad_clear  = (void(*)(void*,void*))  Il2CppGetMethodOffset(BLD_IMG, BLD_NSG, "GradableBuildingsCollectionCollection", "Clear", 0);
    mi_grad_clear  =                         Il2CppGetMethod      (BLD_IMG, BLD_NSG, "GradableBuildingsCollectionCollection", "Clear", 0);
    fn_grad_remove = (void(*)(void*,void*,void*)) Il2CppGetMethodOffset(BLD_IMG, BLD_NSG, "GradableBuildingsCollectionCollection", "RemoveItem", 1);
    mi_grad_remove =                         Il2CppGetMethod      (BLD_IMG, BLD_NSG, "GradableBuildingsCollectionCollection", "RemoveItem", 1);
}

// Classe un type de meuble dans une categorie (best-effort par mot-cle).
static int BuildClassify(const std::string& raw) {
    std::string t; t.reserve(raw.size());
    for (char c : raw) t.push_back((char)tolower((unsigned char)c));
    #define HAS(k) (t.find(k) != std::string::npos)
    if (HAS("workbench")||HAS("bench")||HAS("forge")||HAS("furnace")||HAS("stove")||
        HAS("machine")||HAS("station")||HAS("press")||HAS("mill")||HAS("craft")) return 1;  // Workbenches
    if (HAS("special")||HAS("event")||HAS("premium")) return 3;                              // Special
    if (HAS("decor")||HAS("paint")||HAS("carpet")||HAS("rug")||HAS("plant")||HAS("flower")||
        HAS("poster")||HAS("statue")||HAS("trophy")||HAS("lamp")||HAS("light")||HAS("flag")||
        HAS("banner")||HAS("garland")||HAS("tree")) return 4;                                // Decorations
    #undef HAS
    return 2;                                                                                // Furniture (defaut)
}

// Lit les entrees d'un Dictionary<string, X> -> (cle string, valeur ptr).
static void BuildDictEntries(void* coll, size_t dictOff, std::vector<std::pair<std::string,void*>>& out) {
    out.clear();
    if (!coll || (uintptr_t)coll < 0x10000) return;
    void* dict = *(void**)((char*)coll + dictOff);
    if (!dict || (uintptr_t)dict < 0x10000) return;
    void* entries = *(void**)((char*)dict + off_dict_entries);
    int   count   = *(int*)((char*)dict + off_dict_count);
    if (!entries || (uintptr_t)entries < 0x10000 || count < 0 || count > 20000) return;
    char* data = (char*)entries + BLD_ARR_DATA;
    for (int i = 0; i < count; i++) {
        char* e = data + (size_t)i * BLD_ENTRY_SZ;
        if (*(int*)(e + 0x0) < 0) continue;                // slot libere (hashCode@0x0 < 0)
        void* key = *(void**)(e + BLD_ENTRY_KEY);
        void* val = *(void**)(e + BLD_ENTRY_VAL);
        if (!key) continue;
        out.push_back(std::make_pair(IBReadStr(key), val));
    }
}

// Meubles (Furnitures ou WallDecors) : type via _typedBuildings, guid via _buildings.
static void BuildReadFurniture(void* coll, bool forceDecor, std::vector<BuildRow>& rows) {
    if (!coll || (uintptr_t)coll < 0x10000) return;
    std::vector<std::pair<std::string,void*>> bs;
    BuildDictEntries(coll, off_furn_buildings, bs);
    std::unordered_map<void*, std::string> ptr2guid;
    for (auto& p : bs) if (p.second) ptr2guid[p.second] = p.first;

    std::vector<std::pair<std::string,void*>> ts;
    BuildDictEntries(coll, off_furn_typed, ts);
    std::unordered_set<void*> seen;
    for (auto& t : ts) {
        void* list = t.second;
        if (!list || (uintptr_t)list < 0x10000) continue;
        void* items = *(void**)((char*)list + off_list_items);   // List._items
        int   size  = *(int*)((char*)list + off_list_size);      // List._size
        if (!items || (uintptr_t)items < 0x10000 || size < 0 || size > 20000) continue;
        char* idata = (char*)items + BLD_ARR_DATA;
        int cat = forceDecor ? 4 : BuildClassify(t.first);
        for (int j = 0; j < size; j++) {
            void* bptr = *(void**)(idata + (size_t)j * BLD_PTR_SZ);
            if (!bptr) continue;
            auto it = ptr2guid.find(bptr);
            if (it == ptr2guid.end()) continue;
            BuildRow r; r.coll = coll; r.isGrad = 0; r.guid = it->second; r.type = t.first; r.category = cat;
            r.build = bptr; r.desc = *(void**)((char*)bptr + BLD_OFF_INNERDESC);
            rows.push_back(r);
            seen.insert(bptr);
        }
    }
    // securite : meubles dans _buildings mais absents de _typedBuildings
    for (auto& p : bs) {
        if (!p.second || seen.count(p.second)) continue;
        BuildRow r; r.coll = coll; r.isGrad = 0; r.guid = p.first; r.type = ""; r.category = forceDecor ? 4 : 2;
        r.build = p.second; r.desc = *(void**)((char*)p.second + BLD_OFF_INNERDESC);
        rows.push_back(r);
    }
}

// niveau MAX d'un gradable = nb de paliers dans sa description.
// desc @0x98 -> _grades @0x18 (IList=List<T>) -> _size @0x18.
static int BuildGradableMax(void* build) {
    void* desc = *(void**)((char*)build + BLD_OFF_INNERDESC);
    if (!desc || (uintptr_t)desc < 0x10000) return -1;
    void* grades = *(void**)((char*)desc + off_graddesc_grades);
    if (!grades || (uintptr_t)grades < 0x10000) return -1;
    int n = *(int*)((char*)grades + off_list_size);
    return (n > 0 && n < 1000) ? n : -1;
}
// Structures (Foundations=Floor ou Walls=Wall) : categorie Building + niveau/max.
static void BuildReadGradable(void* coll, bool isWall, std::vector<BuildRow>& rows) {
    if (!coll || (uintptr_t)coll < 0x10000) return;
    std::vector<std::pair<std::string,void*>> bs;
    BuildDictEntries(coll, off_grad_buildings, bs);
    for (auto& p : bs) {
        if (!p.second || (uintptr_t)p.second < 0x10000) continue;
        BuildRow r; r.coll = coll; r.isGrad = 1; r.guid = p.first;
        r.type = isWall ? "Wall" : "Floor"; r.category = 0;
        r.build = p.second; r.desc = nullptr;   // pas de swap pour les structures
        int g = *(int*)((char*)p.second + off_grad_grade);       // niveau actuel (0-based)
        r.grade    = (g >= 0 && g < 1000) ? g : -1;
        r.maxGrade = BuildGradableMax(p.second);                 // niveau max
        rows.push_back(r);
    }
}

// Location COURANTE : LocationsManager._current -> LocationModel.
static void* BuildCurrentLocation() {
    std::vector<void*> ms = Il2CppFindObjects(BLD_IMG, "Assets.Core.Manager", "LocationsManager");
    for (void* m : ms) {
        if (!m || (uintptr_t)m < 0x10000) continue;
        void* cur = *(void**)((char*)m + off_loc_current);
        if (cur && (uintptr_t)cur > 0x10000) return cur;
    }
    return nullptr;
}

// Lit les 4 collections du BuilderModel de la LOCATION COURANTE (logique : peu
// importe ou on est, on gere les builds de la location active) + snapshot.
static void BuildFindAndCount() {
    g_collFurn = g_collDecor = g_collFound = g_collWalls = nullptr;
    void* loc = BuildCurrentLocation();
    void* bm  = (loc && (uintptr_t)loc > 0x10000) ? *(void**)((char*)loc + off_loc_builder) : nullptr;
    g_builderModel = bm;
    if (bm && (uintptr_t)bm > 0x10000) {
        g_collFurn  = *(void**)((char*)bm + off_bm_furn);
        g_collDecor = *(void**)((char*)bm + off_bm_decor);
        g_collFound = *(void**)((char*)bm + off_bm_found);
        g_collWalls = *(void**)((char*)bm + off_bm_walls);
    }
    std::vector<BuildRow> rows;
    BuildReadFurniture(g_collFurn,  false, rows);   // meubles : classement par mot-cle
    BuildReadFurniture(g_collDecor, true,  rows);   // decos murales : Decorations
    BuildReadGradable (g_collFound, false, rows);   // Foundations -> Floor
    BuildReadGradable (g_collWalls, true,  rows);   // Walls -> Wall

    int fc = 0, gc = 0;
    for (auto& r : rows) { if (r.isGrad) gc++; else fc++; }
    g_buildFurnCount = fc; g_buildGradCount = gc;

    std::lock_guard<std::mutex> lk(g_buildMtx);
    g_buildBack.swap(rows);
    g_buildReady = true;
}

static void BuildDoClear(int kind) {
    (void)kind;   // seul "tout" est expose dans l'UI -> on nettoie les 4 collections
    if (g_collFurn  && fn_furn_clear) fn_furn_clear(g_collFurn,  mi_furn_clear);
    if (g_collDecor && fn_furn_clear) fn_furn_clear(g_collDecor, mi_furn_clear);
    if (g_collFound && fn_grad_clear) fn_grad_clear(g_collFound, mi_grad_clear);
    if (g_collWalls && fn_grad_clear) fn_grad_clear(g_collWalls, mi_grad_clear);
    BUILD_STATUS(TR(build_cleared));
}
static void BuildDoRemoveOne() {
    void (*fn)(void*,void*,void*) = g_buildRmIsGrad ? fn_grad_remove : fn_furn_remove;
    void* mi = g_buildRmIsGrad ? mi_grad_remove : mi_furn_remove;
    if (!g_buildRmColl || !fn || !g_buildRmGuid[0]) { BUILD_STATUS(TR(build_none)); return; }
    void* s = (void*)Il2CppString::Create(g_buildRmGuid);
    if (s) fn(g_buildRmColl, s, mi);
    BUILD_STATUS(TR(bp_st_removed));
}
static void* BuildFindPlayer() {
    std::vector<void*> ps = Il2CppFindObjects(BLD_IMG, "Assets.Core.Models.Users", "Player");
    for (void* o : ps) if (o && (uintptr_t)o > 0x10000) return o;
    return nullptr;
}
// AMELIORER le build : appelle Grade(player) sur sa classe REELLE. Grade existe
// sur les batiments gradables (mur/structure -> monte d'un palier) ; sur un
// meuble/deco sans Grade, l'appel est un no-op (aucun crash).
static void BuildDoUpgrade() {
    if (!g_replaceBuild || (uintptr_t)g_replaceBuild < 0x10000) { BUILD_STATUS(TR(build_none)); return; }
    void* player = BuildFindPlayer();
    if (!player || (uintptr_t)player < 0x10000) { BUILD_STATUS(TR(build_none)); return; }
    Il2CppCallVoidObjArg(g_replaceBuild, "Grade", player);
    BUILD_STATUS(TR(build_upgraded));
}
// MAX LEVEL (gradables) : SetGrade(gradeIndex) -> saute directement au palier max.
static void BuildDoSetGrade() {
    if (!g_replaceBuild || (uintptr_t)g_replaceBuild < 0x10000 || g_setGradeTo < 0) { BUILD_STATUS(TR(build_none)); return; }
    Il2CppInvokeSafeIntArg(g_replaceBuild, "SetGrade", g_setGradeTo);
    g_setGradeTo = -1;
    BUILD_STATUS(TR(build_upgraded));
}
// MAX pour TOUTE une collection gradable (Foundations ou Walls) d'un coup.
static void BuildMaxAllInColl(void* coll) {
    if (!coll || (uintptr_t)coll < 0x10000) return;
    std::vector<std::pair<std::string,void*>> bs;
    BuildDictEntries(coll, off_grad_buildings, bs);
    for (auto& p : bs) {
        void* b = p.second;
        if (!b || (uintptr_t)b < 0x10000) continue;
        int mx = BuildGradableMax(b);
        if (mx > 1) Il2CppInvokeSafeIntArg(b, "SetGrade", mx - 1);   // palier max
    }
}
// Ameliorer TOUS les floors ET walls au niveau max d'un seul coup.
static void BuildDoMaxAllGradable() {
    BuildMaxAllInColl(g_collFound);   // Floors
    BuildMaxAllInColl(g_collWalls);   // Walls
    BUILD_STATUS(TR(build_upgraded));
}

// Charge le catalogue COMPLET des types de meubles (References.BuilderFurnitures).
// A la demande (heap-walk) + une seule fois. DebugDictionary : Dictionary -> memes
// offsets _entries/_count, on reutilise BuildDictEntries.
static void BuildLoadCatalog() {
    if (g_catalogLoaded) return;
    std::vector<void*> refs = Il2CppFindObjects(BLD_IMG, "Client.Models.References", "References");
    for (void* ref : refs) {
        if (!ref || (uintptr_t)ref < 0x10000) continue;
        std::vector<std::pair<std::string,void*>> cat;
        BuildDictEntries(ref, off_refs_furn, cat);   // (id, IFurnitureBuildingDescription*)
        if (cat.empty()) continue;
        g_catalog.clear();
        for (auto& p : cat)
            if (p.second && (uintptr_t)p.second > 0x10000 && !p.first.empty())
                g_catalog.push_back(p);
        std::sort(g_catalog.begin(), g_catalog.end(),
                  [](const std::pair<std::string,void*>& a, const std::pair<std::string,void*>& b){ return a.first < b.first; });
        g_catalogLoaded = true;
        break;
    }
}

// REMPLACER : ecrit la description choisie (catalogue) dans _innerDescription du
// build cible. Meme type de base (meuble -> meuble) donc crash-safe. Le visuel se
// met a jour au rechargement de la location (re-entrer dans la base).
static void BuildDoReplaceDesc() {
    if (!g_replaceBuild || (uintptr_t)g_replaceBuild < 0x10000) { BUILD_STATUS(TR(build_none)); return; }
    if (!g_replaceDesc  || (uintptr_t)g_replaceDesc  < 0x10000) { BUILD_STATUS(TR(build_none)); return; }
    *(void**)((char*)g_replaceBuild + BLD_OFF_INNERDESC) = g_replaceDesc;
    g_replaceDesc = nullptr;
    BUILD_STATUS(TR(build_replaced));
}

// ── BLUEPRINT SUPPLY : recuperer / vider les materiaux deposes dans les drafts ──
//   BuildingCollection (Assets.Core.Models.Builder.Collections) stocke les materiaux
//   remplis dans un blueprint (les 40/40, 20/20...). CompensateResourcesToInbox() =
//   l'INVERSE de "Fill Up" -> renvoie tout dans l'inbox. Reset() = vide.
static volatile int g_supplyN = 0;   // nb de BuildingCollection trouves (diag)
static void BuildDoRetrieveSupply() {
    std::vector<void*> cs = Il2CppFindObjects(BLD_IMG, "Assets.Core.Models.Builder.Collections", "BuildingCollection");
    int n = 0;
    for (void* c : cs) if (c && (uintptr_t)c >= 0x10000) { if (Il2CppInvokeSafe0(c, "CompensateResourcesToInbox")) n++; }
    g_supplyN = (int)cs.size();
    BUILD_STATUS(n > 0 ? TR(bp_sup_ok) : TR(build_none));
}
static void BuildDoEmptySupply() {
    std::vector<void*> cs = Il2CppFindObjects(BLD_IMG, "Assets.Core.Models.Builder.Collections", "BuildingCollection");
    int n = 0;
    for (void* c : cs) if (c && (uintptr_t)c >= 0x10000) { if (Il2CppInvokeSafe0(c, "Reset")) n++; }
    g_supplyN = (int)cs.size();
    BUILD_STATUS(n > 0 ? TR(bp_sup_ok) : TR(build_none));
}

// ── TICK game-thread (heap-walk a la demande) ──
static void BuildTick() {
    BuildResolve();
    int p = g_buildPend;
    if (p) {
        g_buildPend = 0;
        if (p == 11) BuildDoEmptySupply();
        else if (p == 10) BuildDoRetrieveSupply();
        else if (p == 8) BuildDoMaxAllGradable();
        else if (p == 7) BuildDoSetGrade();
        else if (p == 6) BuildDoReplaceDesc();
        else if (p == 5) BuildDoUpgrade();
        else if (p == 4) BuildDoRemoveOne();
        else BuildDoClear(p);
        g_buildWant = true;
        return;
    }
    if (g_buildWant) { g_buildWant = false; BuildFindAndCount(); BuildLoadCatalog(); }
}
void BuildGameTick() { if (!g_buildInit) return; BuildTick(); }

// ── Popup confirmation IRREVERSIBLE (maintenir 10 s) ──
static void BuildConfirmPopup() {
    ImGui::SetNextWindowSize(ImVec2(430 * g_MenuScale, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 16.0f * g_MenuScale);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18*g_MenuScale, 16*g_MenuScale));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.10f,0.10f,0.12f,0.98f));
    ImGui::PushStyleColor(ImGuiCol_Border,  ImVec4(0.95f,0.30f,0.28f,0.55f));
    if (ImGui::BeginPopupModal("##buildconfirm", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextColored(ImVec4(1.0f,0.35f,0.32f,1.0f), "%s", TR(ib_confirm_title));
        ImGui::Spacing();
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextColored(ImVec4(0.85f,0.85f,0.88f,1.0f), "%s", TR(ib_confirm_msg));
        ImGui::PopTextWrapPos();
        ImGui::Spacing(); ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.55f,0.15f,0.14f,1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.70f,0.18f,0.16f,1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.85f,0.22f,0.20f,1.0f));
        ImGui::Button(TR(ib_hold), ImVec2(-1.0f, 52 * g_MenuScale));
        bool active = ImGui::IsItemActive();
        ImGui::PopStyleColor(3);
        if (active) g_buildHold += ImGui::GetIO().DeltaTime; else g_buildHold = 0.0f;
        float prog = g_buildHold / 10.0f; if (prog > 1.0f) prog = 1.0f;
        char ptxt[24]; snprintf(ptxt, sizeof(ptxt), "%.1f / 10.0 s", g_buildHold);
        ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.95f,0.30f,0.26f,1.0f));
        ImGui::ProgressBar(prog, ImVec2(-1.0f, 16 * g_MenuScale), ptxt);
        ImGui::PopStyleColor();
        if (g_buildHold >= 10.0f) { g_buildPend = g_buildConfirmKind; g_buildHold = 0.0f; ImGui::CloseCurrentPopup(); }
        ImGui::Spacing();
        if (ImGui::Button(TR(ib_cancel), ImVec2(-1.0f, 40 * g_MenuScale))) { g_buildHold = 0.0f; ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);
}

// couleur d'une categorie
static ImVec4 BuildCatColor(int c) {
    switch (c) {
        case 0: return ImVec4(0.45f,0.80f,1.00f,1.0f);   // Building  - cyan
        case 1: return ImVec4(1.00f,0.65f,0.25f,1.0f);   // Workbench - orange
        case 2: return ImVec4(1.00f,0.85f,0.40f,1.0f);   // Furniture - gold
        case 3: return ImVec4(1.00f,0.45f,0.47f,1.0f);   // Special   - rouge clair ZUKE BR
        case 4: return ImVec4(0.50f,1.00f,0.60f,1.0f);   // Decor     - vert
    }
    return ImVec4(0.7f,0.7f,0.7f,1.0f);
}

// ─────────────────────────────────────────────────────────────────────
//  UI — "Build Controller"
// ─────────────────────────────────────────────────────────────────────
// ── Panneau CATALOGUE (INLINE, pas une modale -> compatible clavier virtuel) ──
// Choisir le nouveau type pour le build cible. Le search est un InputText ReadOnly
// qui ouvre le clavier virtuel du mod au clic (comme le picker du Backpack).
static void BuildCatalogPanel() {
    if (!g_showCatalog) return;
    float sc = g_MenuScale;

    ImGui::Separator();
    ImGui::TextColored(ImVec4(1.00f,0.30f,0.31f,1.0f), "Remplacer :");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(1.0f,0.80f,0.35f,1.0f), "%s", g_replaceTargetType.empty() ? "?" : g_replaceTargetType.c_str());
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.50f,0.15f,0.15f,1.0f));
    if (ImGui::SmallButton("Fermer X")) { g_showCatalog = false; ImGui::PopStyleColor(); return; }
    ImGui::PopStyleColor();

    ImGui::TextDisabled(TR(build_swap_pick), (int)g_catalog.size());

    // search : ReadOnly -> clic ouvre le CLAVIER VIRTUEL du mod (pas le clavier systeme)
    ImGui::SetNextItemWidth(-1);
    ImGui::InputText("##catsearch", g_catSearch, sizeof(g_catSearch), ImGuiInputTextFlags_ReadOnly);
    if (ImGui::IsItemClicked()) ActivateKeyboard(g_catSearch, sizeof(g_catSearch));

    ImGui::BeginChild("##catlist", ImVec2(0, 240 * sc), true);
    if (!g_catalogLoaded) {
        ImGui::TextColored(ImVec4(0.6f,0.6f,0.6f,1.0f), "Chargement du catalogue... (appuie sur Refresh)");
    } else {
        int shownC = 0;
        for (auto& c : g_catalog) {
            if (!BuildMatchCI(c.first, g_catSearch)) continue;
            if (ImGui::Selectable(c.first.c_str()) && g_buildPend == 0) {
                g_replaceDesc = c.second;
                g_buildPend   = 6;                 // execute BuildDoReplaceDesc (thread du jeu)
                g_showCatalog = false;
            }
            if (++shownC > 2000) break;            // garde-fou
        }
        if (shownC == 0) ImGui::TextColored(ImVec4(0.6f,0.6f,0.6f,1.0f), "(aucun type ne correspond)");
    }
    ImGui::EndChild();
    ImGui::Separator();
}

static const char* BuildCatName(int c){
    const char* a[]={TR(build_cat_building),TR(build_cat_workbench),TR(build_cat_furniture),TR(build_cat_special),TR(build_cat_decor)};
    return (c>=0 && c<5)?a[c]:a[0];
}

void DrawBuildController() {
    ImGui::PushID("ldoe_build");
    if (!g_buildInit) { g_buildInit = true; g_buildWant = true; }

    if (g_buildReady) { std::lock_guard<std::mutex> lk(g_buildMtx); g_buildRows = g_buildBack; g_buildReady = false; }
    if (g_buildStatusSeq != g_buildStatusSeen) {
        g_buildStatusSeen = g_buildStatusSeq;
        if (g_buildStatusId != nullptr) ShowToast(g_buildStatusId, true);
    }

    const ImVec4 ORANGE(1.0f,0.80f,0.30f,1.0f), GREY(0.6f,0.6f,0.6f,1.0f), GREEN(0.45f,1.0f,0.55f,1.0f),
                 GOLD(1.0f,0.80f,0.35f,1.0f), CYAN(0.45f,0.80f,1.0f,1.0f);
    float sc = g_MenuScale;

    ImGui::TextColored(ORANGE, "%s", TR(build_title));
    ImGui::SameLine();
    char refLbl[48];
    snprintf(refLbl, sizeof(refLbl), "%s %s###bldref", ICON_FA_DOWNLOAD, TR(build_refresh));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f,0.45f,0.85f,1.0f));
    if (ImGui::Button(refLbl, ImVec2(0, 30 * g_MenuScale))) g_buildWant = true;
    ImGui::PopStyleColor();

    // compteurs
    ImGui::TextUnformatted(TR(build_furn)); ImGui::SameLine(); ImGui::TextColored(GOLD, "(%d)", g_buildFurnCount);
    ImGui::TextUnformatted(TR(build_grad)); ImGui::SameLine(); ImGui::TextColored(CYAN, "(%d)", g_buildGradCount);

    // ── Filtres par categorie ──
    auto catBtn = [&](int cat, const char* sid) {
        bool sel = (g_buildFilter == cat);
        if (sel) { ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f,0.55f,0.95f,1.0f)); }
        else     { ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.22f,0.24f,0.30f,1.0f)); }
        if (ImGui::SmallButton(sid)) g_buildFilter = cat;
        ImGui::PopStyleColor();
    };
    catBtn(-1, TR(build_cat_all));       ImGui::SameLine();
    catBtn(0,  TR(build_cat_building));  ImGui::SameLine();
    catBtn(1,  TR(build_cat_workbench));
    catBtn(2,  TR(build_cat_furniture)); ImGui::SameLine();
    catBtn(3,  TR(build_cat_special));   ImGui::SameLine();
    catBtn(4,  TR(build_cat_decor));

    // suppression de masse (tout) — popup 10 s
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.60f,0.10f,0.10f,1.0f));
    if (ImGui::Button(TR(build_everything), ImVec2(-1.0f, 38 * sc)) && (g_buildFurnCount + g_buildGradCount) > 0) { g_buildConfirmKind = 3; g_buildHold = 0; ImGui::OpenPopup("##buildconfirm"); }
    ImGui::PopStyleColor();

    // ── Ameliorer TOUS les floors + walls au MAX d'un coup ──
    if (g_buildGradCount > 0) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.75f,0.55f,0.15f,1.0f));
        char mlbl[64];
        snprintf(mlbl, sizeof(mlbl), "Max ALL Floors/Walls (%d)", g_buildGradCount);
        if (ImGui::Button(mlbl, ImVec2(-1.0f, 34 * sc)) && g_buildPend == 0) g_buildPend = 8;
        ImGui::PopStyleColor();
    }

    ImGui::Separator();

    // ── Panneau CATALOGUE (s'affiche EN HAUT quand on clique Swap -> bien visible,
    //    + compatible clavier virtuel car ce n'est PAS une modale) ──
    BuildCatalogPanel();

    // ── Table : chaque build (choix individuel) ──
    int shown = 0;
    for (const BuildRow& r : g_buildRows) if (g_buildFilter < 0 || r.category == g_buildFilter) shown++;
    ImGui::TextColored(ORANGE, "%s  (%d)", TR(rad_nearby), shown);

    static ImGuiTableFlags tf = ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY;
    if (ImGui::BeginTable("BuildTable", 5, tf, ImVec2(0, 300 * sc))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("#",                        ImGuiTableColumnFlags_WidthFixed, 36 * sc);
        ImGui::TableSetupColumn(TR(build_col_type), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("",                         ImGuiTableColumnFlags_WidthFixed, 95 * sc);
        ImGui::TableSetupColumn("Actions",                  ImGuiTableColumnFlags_WidthFixed, 165 * sc);
        ImGui::TableSetupColumn("Del",                      ImGuiTableColumnFlags_WidthFixed, 70 * sc);
        ImGui::TableHeadersRow();
        int idx = 0;
        for (int i = 0; i < (int)g_buildRows.size(); i++) {
            const BuildRow& r = g_buildRows[i];
            if (g_buildFilter >= 0 && r.category != g_buildFilter) continue;
            idx++;
            ImGui::PushID(i);
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::Text("%d", idx);
            ImGui::TableNextColumn();
            if (r.isGrad && r.grade >= 0) {   // Floor / Wall : montre le niveau
                ImGui::TextUnformatted(r.type.c_str());
                ImGui::SameLine();
                if (r.maxGrade > 0) ImGui::TextColored(CYAN, "Lv %d/%d", r.grade + 1, r.maxGrade);
                else                ImGui::TextColored(CYAN, "Lv %d", r.grade + 1);
            } else if (!r.type.empty()) {
                ImGui::TextUnformatted(r.type.c_str());
            } else {
                ImGui::TextColored(GREY, "%s", TR(build_cat_building));
            }
            ImGui::TableNextColumn();
            ImGui::TextColored(BuildCatColor(r.category), "%s", BuildCatName(r.category));
            ImGui::TableNextColumn();
            if (r.build) {   // ameliorer : Grade(player) -> monte d'un palier (gradables)
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f,0.55f,0.35f,1.0f));
                if (ImGui::SmallButton(TR(build_upgrade)) && g_buildPend == 0) {
                    g_replaceBuild = r.build;
                    g_buildPend = 5;
                }
                ImGui::PopStyleColor();
                // Max : gradables (Floor/Wall) pas encore au palier max -> SetGrade(max-1)
                if (r.isGrad && r.maxGrade > 1 && r.grade >= 0 && r.grade < r.maxGrade - 1) {
                    ImGui::SameLine();
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.75f,0.55f,0.15f,1.0f));
                    if (ImGui::SmallButton("Max") && g_buildPend == 0) {
                        g_replaceBuild = r.build;
                        g_setGradeTo   = r.maxGrade - 1;
                        g_buildPend    = 7;
                    }
                    ImGui::PopStyleColor();
                }
                // Swap : remplacer par N'IMPORTE QUEL type du catalogue (meubles seulement,
                // pas les structures gradables -> r.desc valide requis).
                if (r.category != 0 && r.desc) {
                    ImGui::SameLine();
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.60f,0.08f,0.12f,1.0f));
                    if (ImGui::SmallButton("Swap") && g_buildPend == 0) {
                        g_replaceBuild      = r.build;
                        g_replaceTargetType = r.type;
                        g_catSearch[0]      = '\0';
                        g_showCatalog       = true;   // panneau affiche EN HAUT (frame suivante)
                        if (!g_catalogLoaded) g_buildWant = true;   // force le chargement du catalogue
                    }
                    ImGui::PopStyleColor();
                }
            }
            ImGui::TableNextColumn();
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.50f,0.13f,0.13f,1.0f));
            if (ImGui::SmallButton(TR(bp_delete)) && g_buildPend == 0) {
                snprintf(g_buildRmGuid, sizeof(g_buildRmGuid), "%s", r.guid.c_str());
                g_buildRmColl = r.coll;
                g_buildRmIsGrad = r.isGrad;
                g_buildPend = 4;
            }
            ImGui::PopStyleColor();
            ImGui::PopID();
        }
        ImGui::EndTable();
    }

    if (g_buildFurnCount == 0 && g_buildGradCount == 0) ImGui::TextColored(GREY, "%s", TR(build_none));
    if (g_buildPend) { ImGui::TextColored(ORANGE, "%s", TR(bp_processing)); }
    if (g_buildStatusId != nullptr) ImGui::TextColored(GREEN, "%s", g_buildStatusId);

    // ── BLUEPRINT : recuperer / vider les materiaux deposes (inverse de Fill Up) ──
    ImGui::Spacing(); ImGui::Separator();
    ImGui::TextColored(GOLD, "%s", TR(bp_sup_t));
    if (g_supplyN > 0) { ImGui::SameLine(); ImGui::TextDisabled("(%d)", g_supplyN); }
    ImGui::TextColored(GREY, "%s", TR(bp_sup_d));
    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.16f,0.55f,0.30f,1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.20f,0.68f,0.38f,1.0f));
    if (ImGui::Button(TR(bp_sup_get), ImVec2(-1.0f, 38 * sc)) && g_buildPend == 0) g_buildPend = 10;
    ImGui::PopStyleColor(2);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.60f,0.30f,0.10f,1.0f));
    if (ImGui::Button(TR(bp_sup_empty), ImVec2(-1.0f, 32 * sc)) && g_buildPend == 0) g_buildPend = 11;
    ImGui::PopStyleColor();

    // aide "Swap"
    ImGui::TextColored(GREY, "%s", TR(build_swap1));
    ImGui::TextColored(GREY, "%s", TR(build_swap2));

    BuildConfirmPopup();
    ImGui::PopID();
}
