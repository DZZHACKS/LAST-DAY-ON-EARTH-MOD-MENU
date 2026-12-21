// =====================================================================
//  SpawnController.h — Spawn de N'IMPORTE QUELLE entite (zombies / animaux /
//  NPC), y compris hors de la zone courante (ex: cerf a ta base).
//
//  Dump LastDay-v1.49.5 (Client.dll) : spawn 100% CLIENT-SIDE.
//
//  SOURCE (liste GLOBALE, pas le roster de la location) :
//    References (Client.Models.References)
//        <Avatars>k__BackingField @0x1E0 = Descriptions<AvatarDescription>
//              = Dictionary<string, AvatarDescription> = TOUS les avatarId du jeu.
//    -> on enumere les CLES du dict (id -> desc) : cerf, loup, ours, zombies, NPC...
//
//  SPAWN (place dans la location OU ON EST, base incluse) :
//    BattleController (Assets.Core.Game.Battle) : get_Location() -> LocationModel,
//        get_Character() -> joueur (IEntity).
//    LocationModel (Assets.Core.Models.Users) : get_Characters() -> Characters.
//    Characters (Assets.Core.Models.Characters) :
//        AddAvatar(string avatarId, Vector3 pos, IEntity location, IEntity player,
//                  float rot, string luid) -> CharacterModel
//              = resout l'id dans References.Avatars + genere + place, en 1 appel.
//
//  Tout passe par Il2CppInvokeSafeRet (il2cpp_runtime_invoke) : les exceptions
//  managees sont capturees -> AUCUN crash meme si l'id n'est pas spawnable ou si
//  le serveur/jeu rejette.
//
//  LIMITE (serveur-autoritaire, comme le reste de LDOE) : l'entite est reelle
//  cote client (elle marche, attaque/fuit, est tuable) mais le serveur ne l'a pas
//  creee -> le loot/recompense de sa mort n'est en general PAS credite serveur.
//  Utile pour combat/test et pour les evenements de CHASSE (tuer l'animal spawne
//  peut valider les etapes cote client).
//
//  A INCLURE APRES Radar.h (reutilise V3, g_radPlayer/g_radPlayerPos,
//  RadarFindPlayer) + InboxAddItem.h (IBReadStr/IBContainsCI).
// =====================================================================
#pragma once

#include <vector>
#include <string>
#include <cmath>
#include <mutex>
#include <algorithm>
#include <cstring>
#include <cstdio>
#include "AutoUpdate/Il2CppLiveness.h"

// ── etat partage (UI <-> thread du jeu) ──
struct SpawnAvatarRow { std::string id; };
static std::mutex                  g_spMtx;
static std::vector<SpawnAvatarRow> g_spList, g_spBack;     // liste GLOBALE (tous les avatars)
static std::vector<std::string>    g_spRoster, g_spRosterBack;   // ids spawnables ICI (roster location)
static volatile bool               g_spReady    = false;
static volatile bool               g_spScanWant = false;   // demande de scan (lister les avatars)
static volatile bool               g_spDoWant   = false;   // demande de spawn
static char                        g_spSelId[96] = "";     // id de l'avatar selectionne (a spawner)
static int                         g_spCount     = 1;      // combien en spawner (1..20)
static float                       g_spRadius    = 4.0f;   // rayon d'apparition autour du joueur
static char                        g_spSearch[64] = "";
static bool                        g_spHereOnly  = false;  // filtre : n'afficher que le roster de la location
static bool                        g_spInit      = false;  // 1er Draw du controller
static const char*                 g_spStatus    = nullptr;
static volatile int                g_spStatusSeq = 0;
static int                         g_spStatusSeen = 0;
static volatile int                g_spSpawned   = 0;       // nb effectivement spawnes au dernier clic
static char                        g_spErrBuf[192] = "";    // message d'echec dynamique (avec nom d'exception)
// ── EVENTS de location : lister (LocationDescription.get_Events) + declencher
//    (GameEventsManager.TriggerEvent(string)). ──
static std::vector<std::string>    g_spEvList, g_spEvBack;
static volatile bool               g_spEvReady = false, g_spEvScanWant = false, g_spEvTrigWant = false;
static char                        g_spEvTrigId[96] = "";     // event id a declencher
static char                        g_spEvSearch[64] = "";
static void*                       g_mi_trigEvent = nullptr; // MethodInfo TriggerEvent(string)
#define SP_STATUS(id) do { g_spStatus = (id); g_spStatusSeq++; } while (0)

// SOURCE GLOBALE : References.Avatars = Descriptions<AvatarDescription> = Dictionary<string,
// AvatarDescription> (id -> desc) contenant TOUS les avatars du jeu (cerfs, loups, ours,
// zombies, NPC...). On enumere ses CLES = tous les avatarId spawnables, independamment de
// la location courante. Champ <Avatars>k__BackingField @0x1E0 (auto-resolu).
static size_t g_off_refAvatars     = 0x1E0;   // References.<Avatars> (repli dump, auto-resolu)
static size_t g_off_refAvatarsView = 0xF8;    // References.<AvatarsView> (vues chargees ; diagnostic)
static size_t g_off_locAvatars     = 0x40;    // LocationDescription._avatars (repli dump, auto-resolu)
static bool   g_spOffInit          = false;
static char   g_spDbg[160]         = "";      // ligne de diagnostic (BC/loc/desc/roster/global/view)
static void SpawnResolveOff() {
    if (g_spOffInit) return; g_spOffInit = true;
    size_t o = Il2CppGetFieldOffset("Client.dll", "Client.Models.References", "References", "<Avatars>k__BackingField");
    if (o && o <= 0x4000u) g_off_refAvatars = o;
    size_t ov = Il2CppGetFieldOffset("Client.dll", "Client.Models.References", "References", "<AvatarsView>k__BackingField");
    if (ov && ov <= 0x4000u) g_off_refAvatarsView = ov;
    size_t o2 = Il2CppGetFieldOffset("Client.dll", "Assets.Core.Models.Location", "LocationDescription", "_avatars");
    if (o2 && o2 <= 0x1000u) g_off_locAvatars = o2;
    // GameEventsManager.TriggerEvent a 2 surcharges argc 1 (string / IGameEventData) ->
    // on resout la BONNE (string) par type d'arg pour un invoke sans ambiguite.
    { char* a[1] = { (char*)"System.String" };
      g_mi_trigEvent = Il2CppGetMethodTyped("Client.dll", "Assets.Core.Manager", "GameEventsManager", "TriggerEvent", a, 1); }
}
// Enumere les CLES d'un Dictionary<string,V> il2cpp -> vector de string.
static void SpDictKeys(void* dict, std::vector<std::string>& out) {
    if (!dict || (uintptr_t)dict < 0x10000) return;
    void* entries = *(void**)((char*)dict + 0x18);
    int   count   = *(int*)((char*)dict + 0x20);
    if (!entries || (uintptr_t)entries < 0x10000 || count <= 0 || count > 20000) return;
    char* d = (char*)entries + 0x20;
    for (int i = 0; i < count; i++) {
        char* e = d + (size_t)i * 0x18;
        if (*(int*)(e + 0x0) < 0) continue;          // slot libre
        void* key = *(void**)(e + 0x8);
        if (!key) continue;
        std::string id = IBReadStr(key);
        if (!id.empty()) out.push_back(id);
    }
}
// Nombre d'entrees d'un Dictionary<string,V> il2cpp (count @0x20), 0 si invalide.
static int SpDictCount(void* dict) {
    if (!dict || (uintptr_t)dict < 0x10000) return 0;
    int c = *(int*)((char*)dict + 0x20);
    return (c > 0 && c < 200000) ? c : 0;
}

// References DU JEU via GameManager.get_References() (le meme que GenerateAvatar utilise).
// Repli : heap-scan direct de References (instance au plus gros dict Avatars).
static void* SpawnFindReferences() {
    SpawnResolveOff();
    std::vector<void*> gms = Il2CppFindObjects("Client.dll", "Assets.Core.Manager", "GameManager");
    for (void* gm : gms) {
        if (!gm || (uintptr_t)gm < 0x10000) continue;
        bool ok = false;
        void* refs = Il2CppInvokeSafeRet(gm, "get_References", 0, nullptr, &ok);
        if (ok && refs && (uintptr_t)refs >= 0x10000) {
            void* dict = *(void**)((char*)refs + g_off_refAvatars);
            if (dict && (uintptr_t)dict >= 0x10000) return refs;
        }
    }
    std::vector<void*> rs = Il2CppFindObjects("Client.dll", "Client.Models.References", "References");
    void* best = nullptr; int bestCount = 0;
    for (void* r : rs) {
        if (!r || (uintptr_t)r < 0x10000) continue;
        void* dict = *(void**)((char*)r + g_off_refAvatars);
        if (!dict || (uintptr_t)dict < 0x10000) continue;
        int count = *(int*)((char*)dict + 0x20);
        if (count > bestCount && count < 200000) { bestCount = count; best = r; }
    }
    return best;
}

// ── Trouve le BattleController actif (celui dont get_Location() != null) ──
static void* SpawnFindBattleController() {
    std::vector<void*> bcs = Il2CppFindObjects("Client.dll", "Assets.Core.Game.Battle", "BattleController");
    for (void* bc : bcs) {
        if (!bc || (uintptr_t)bc < 0x10000) continue;
        bool ok = false;
        void* loc = Il2CppInvokeSafeRet(bc, "get_Location", 0, nullptr, &ok);
        if (ok && loc && (uintptr_t)loc >= 0x10000) return bc;
    }
    return nullptr;
}

// ── SCAN (thread du jeu, a la demande) : enumere TOUS les avatarId du jeu ──
//    depuis References.Avatars (Dictionary<string,AvatarDescription>). Layout dict
//    il2cpp : entries @0x18, count @0x20, entree = {hash@0x0,next@0x4,key@0x8,val@0x10}
//    (stride 0x18). Cle = string (avatarId). Independant de la location.
static void SpawnScanBuild() {
    std::vector<SpawnAvatarRow> rows;
    void* refs = SpawnFindReferences();
    if (refs) {
        void* dict = *(void**)((char*)refs + g_off_refAvatars);
        if (dict && (uintptr_t)dict >= 0x10000) {
            void* entries = *(void**)((char*)dict + 0x18);
            int   count   = *(int*)((char*)dict + 0x20);
            if (entries && (uintptr_t)entries >= 0x10000 && count > 0 && count < 200000) {
                char* d = (char*)entries + 0x20;
                for (int i = 0; i < count; i++) {
                    char* e = d + (size_t)i * 0x18;
                    if (*(int*)(e + 0x0) < 0) continue;      // slot libre
                    void* key = *(void**)(e + 0x8);
                    if (!key) continue;
                    std::string id = IBReadStr(key);
                    if (!id.empty()) rows.push_back({ id });
                }
            }
        }
    }
    std::sort(rows.begin(), rows.end(), [](const SpawnAvatarRow& a, const SpawnAvatarRow& b){ return a.id < b.id; });

    // ROSTER de la location courante = ids spawnables ICI de facon FIABLE (Generate).
    // On pousse get_Id ET get_Type (l'id d'avatar peut etre dans Type, pas Id).
    std::vector<std::string> roster;
    int  dbBc = 0, dbLoc = 0, dbDesc = 0, dbView = 0, dbAvList = -1;
    {
        SpawnResolveOff();
        void* bc = SpawnFindBattleController();  dbBc = bc ? 1 : 0;
        bool ok = false;
        void* loc = bc ? Il2CppInvokeSafeRet(bc, "get_Location", 0, nullptr, &ok) : nullptr;  dbLoc = loc ? 1 : 0;
        void* desc = loc ? Il2CppInvokeSafeRet(loc, "get_Description", 0, nullptr, &ok) : nullptr;  dbDesc = desc ? 1 : 0;
        if (desc) {
            void* av = *(void**)((char*)desc + g_off_locAvatars);
            if (av && (uintptr_t)av >= 0x10000) {
                auto lst = (Il2CppList<void*>*)av;
                int n = (lst && lst->items) ? lst->size : 0; dbAvList = n; if (n < 0 || n > 512) n = 0;
                for (int i = 0; i < n; i++) {
                    void* dd = (*lst)[i];
                    if (!dd || (uintptr_t)dd < 0x10000) continue;
                    std::string id = IBReadStr(Il2CppCallPtrGetter(dd, "get_Id"));
                    if (!id.empty()) roster.push_back(id);
                    std::string ty = IBReadStr(Il2CppCallPtrGetter(dd, "get_Type"));
                    if (!ty.empty() && ty != id) roster.push_back(ty);
                }
            }
        }
        // diagnostic AvatarsView (vues chargees) : si << global, c'est le gate d'AddAvatar
        void* refs2 = SpawnFindReferences();
        if (refs2) dbView = SpDictCount(*(void**)((char*)refs2 + g_off_refAvatarsView));
    }
    snprintf(g_spDbg, sizeof(g_spDbg), "BC:%d Loc:%d Desc:%d avList:%d roster:%d global:%d view:%d",
             dbBc, dbLoc, dbDesc, dbAvList, (int)roster.size(), (int)rows.size(), dbView);

    std::lock_guard<std::mutex> lk(g_spMtx);
    g_spBack.swap(rows);
    g_spRosterBack.swap(roster);
    g_spReady = true;
}

// ── SPAWN (thread du jeu, a la demande) : cree g_spCount fois l'avatar choisi
//    (n'importe quel id GLOBAL) dans la LOCATION COURANTE, autour du joueur, via
//    Characters.AddAvatar(avatarId, pos, location, player, rot, luid). AddAvatar
//    resout l'id dans References.Avatars et gere generation + placement en un appel.
//    Marche partout ou il y a une location active (base incluse), meme si l'entite
//    n'appartient pas a la zone -> tu peux spawn un cerf a ta base.
static void SpawnDoBuild() {
    g_spSpawned = 0;
    if (!g_spSelId[0]) { SP_STATUS(TR(sp_nosel)); return; }

    void* bc = SpawnFindBattleController();
    if (!bc) { SP_STATUS(TR(sp_nobattle)); return; }         // pas de location -> impossible de placer
    bool ok = false;
    void* loc    = Il2CppInvokeSafeRet(bc, "get_Location",  0, nullptr, &ok);
    if (!ok || !loc) { SP_STATUS(TR(sp_nobattle)); return; }
    void* lcc    = Il2CppInvokeSafeRet(bc, "get_LocationCharactersController", 0, nullptr, &ok);
    void* player = Il2CppInvokeSafeRet(bc, "get_Character", 0, nullptr, &ok);   // joueur (IEntity)
    void* chars  = Il2CppInvokeSafeRet(loc, "get_Characters", 0, nullptr, &ok); // Characters (AddAvatar)

    // position d'apparition = autour du joueur
    RadarFindPlayer();                                       // -> g_radPlayer / g_radPlayerPos
    V3 spb; spb.x = spb.y = spb.z = 0.0f;
    if (g_radPlayerKnown) spb = g_radPlayerPos;
    if (!player) player = g_radPlayer;                       // repli : entite joueur trouvee par le radar

    // ROSTER de la location : si l'entite choisie y est chargee, on la spawn via
    // Generate + SpawnCharacter (chemin FIABLE du jeu, pas de KeyNotFound).
    void* rosterDesc = nullptr;
    {
        SpawnResolveOff();
        void* desc = Il2CppInvokeSafeRet(loc, "get_Description", 0, nullptr, &ok);
        if (ok && desc) {
            void* av = *(void**)((char*)desc + g_off_locAvatars);   // LocationDescription._avatars (List)
            if (av && (uintptr_t)av >= 0x10000) {
                auto lst = (Il2CppList<void*>*)av;
                int n = (lst && lst->items) ? lst->size : 0; if (n < 0 || n > 512) n = 0;
                for (int i = 0; i < n; i++) {
                    void* d = (*lst)[i];
                    if (!d || (uintptr_t)d < 0x10000) continue;
                    if (IBReadStr(Il2CppCallPtrGetter(d, "get_Id"))   == g_spSelId ||
                        IBReadStr(Il2CppCallPtrGetter(d, "get_Type")) == g_spSelId) { rosterDesc = d; break; }
                }
            }
        }
    }

    void* avatarStr = (void*)Il2CppString::Create(g_spSelId);
    void* luidStr   = (void*)Il2CppString::Create("");

    int want = g_spCount; if (want < 1) want = 1; if (want > 20) want = 20;
    float R = g_spRadius; if (R < 1.0f) R = 1.0f; if (R > 30.0f) R = 30.0f;
    V3   rotVec = {0,0,0};
    unsigned char savePos = 0;
    int done = 0;
    g_LastInvokeExc[0] = '\0';                               // reset diagnostic

    for (int i = 0; i < want; i++) {
        float ang = (want > 1) ? (6.28318f * (float)i / (float)want) : 0.0f;
        V3    pos = { spb.x + cosf(ang) * R, spb.y, spb.z + sinf(ang) * R };
        float rot = 0.0f;

        // 1) FIABLE : avatar present dans le roster de la location -> Generate + SpawnCharacter
        if (rosterDesc && lcc) {
            void* gp[3] = { loc, &pos, &rot }; bool o1 = false;
            void* cm = Il2CppInvokeSafeRet(rosterDesc, "Generate", 3, gp, &o1);
            if (o1 && cm && (uintptr_t)cm >= 0x10000) {
                void* sp[4] = { cm, &pos, &rotVec, &savePos }; bool o2 = false;
                Il2CppInvokeSafeRet(lcc, "SpawnCharacter", 4, sp, &o2);
                if (o2) { done++; continue; }
            }
        }
        // 2) GLOBAL : AddAvatar (marche seulement si l'avatar est chargeable dans cette location)
        if (chars && (uintptr_t)chars >= 0x10000 && avatarStr) {
            void* ap[6] = { avatarStr, &pos, loc, player, &rot, luidStr }; bool o3 = false;
            void* cm = Il2CppInvokeSafeRet(chars, "AddAvatar", 6, ap, &o3);
            if (o3 && cm && (uintptr_t)cm >= 0x10000) done++;
        }
    }
    g_spSpawned = done;
    if (done > 0) { SP_STATUS(TR(sp_done)); }
    else {
        // echec : "not loaded here" si KeyNotFound (assets absents de la zone) sinon le nom d'exception
        bool notHere = (strstr(g_LastInvokeExc, "KeyNotFound") != nullptr);
        if (notHere) SP_STATUS(TR(sp_nothere));
        else {
            snprintf(g_spErrBuf, sizeof(g_spErrBuf), "%s: %s", TR(sp_fail),
                     g_LastInvokeExc[0] ? g_LastInvokeExc : "?");
            SP_STATUS(g_spErrBuf);
        }
    }
}

// ── EVENTS : liste les events de la LOCATION COURANTE (LocationDescription.get_Events) ──
static void SpawnEventsScan() {
    SpawnResolveOff();
    std::vector<std::string> rows;
    // Source AUTORITAIRE : LocationModel courante (GameManager.LocationsManager.Current)
    // -> marche en base / settlement / location (BattleController.get_Location etait null
    //    hors combat, d'ou l'ancienne liste vide). get_Description -> get_Events = TOUS les
    //    events possibles de CETTE location (auto-detectes).
    bool ok = false;
    void* loc  = RadarCurLocationModel();
    void* desc = loc ? Il2CppInvokeSafeRet(loc, "get_Description", 0, nullptr, &ok) : nullptr;
    void* dict = desc? Il2CppInvokeSafeRet(desc,"get_Events",     0, nullptr, &ok) : nullptr;
    if (dict) SpDictKeys(dict, rows);
    std::sort(rows.begin(), rows.end());
    std::lock_guard<std::mutex> lk(g_spMtx);
    g_spEvBack.swap(rows);
    g_spEvReady = true;
}
// ── TRIGGER : GameEventsManager.TriggerEvent(string) sur l'event choisi ──
static void SpawnEventTrigger() {
    if (!g_spEvTrigId[0]) { SP_STATUS(TR(sp_nosel)); return; }
    if (!g_mi_trigEvent) { SP_STATUS(TR(sp_fail)); return; }
    std::vector<void*> ms = Il2CppFindObjects("Client.dll", "Assets.Core.Manager", "GameEventsManager");
    void* mgr = nullptr;
    for (void* m : ms) if (m && (uintptr_t)m >= 0x10000) { mgr = m; break; }
    if (!mgr) { SP_STATUS(TR(sp_nobattle)); return; }
    void* str = (void*)Il2CppString::Create(g_spEvTrigId);
    void* params[1] = { str };
    bool ok = false;
    Il2CppInvokeSafeMi(mgr, g_mi_trigEvent, params, &ok);
    if (ok) SP_STATUS(TR(sp_done));
    else {
        snprintf(g_spErrBuf, sizeof(g_spErrBuf), "%s: %s", TR(sp_fail), g_LastInvokeExc[0] ? g_LastInvokeExc : "?");
        SP_STATUS(g_spErrBuf);
    }
}

// ── Tick dedie (game thread), gate par g_ActiveCtrl == CTRL_SPAWN ──
void SpawnGameTick() {
    if (!g_spInit) return;
    if (g_spScanWant) { g_spScanWant = false; SpawnScanBuild(); }
    if (g_spDoWant)   { g_spDoWant   = false; SpawnDoBuild();   }
    if (g_spEvScanWant) { g_spEvScanWant = false; SpawnEventsScan(); }
    if (g_spEvTrigWant) { g_spEvTrigWant = false; SpawnEventTrigger(); }
    SpawnNpcTick();   // gestion NPC (kill/friendly/TP) — section integree a Spawn (def. Radar.h)
}

// ─────────────────────────────────────────────────────────────────────
//  UI
// ─────────────────────────────────────────────────────────────────────
void DrawSpawn() {
    ImGui::PushID("ldoe_spawn");
    if (!g_spInit) { g_spInit = true; g_spScanWant = true; g_npcScanWant = true; g_spEvScanWant = true; }   // 1er affichage -> scan auto (avatars + NPC + events)
    if (g_spEvReady) { std::lock_guard<std::mutex> lk(g_spMtx); g_spEvList = g_spEvBack; g_spEvReady = false; }

    if (g_spReady) { std::lock_guard<std::mutex> lk(g_spMtx); g_spList = g_spBack; g_spRoster = g_spRosterBack; g_spReady = false; }
    if (g_spStatusSeq != g_spStatusSeen) {
        g_spStatusSeen = g_spStatusSeq;
        if (g_spStatus) ShowToast(g_spStatus, g_spStatus == TR(sp_done));
    }

    const ImVec4 ORANGE(1.0f,0.80f,0.30f,1.0f), GREY(0.6f,0.6f,0.6f,1.0f), GREEN(0.45f,1.0f,0.55f,1.0f);
    float sc = g_MenuScale;
    auto isHere = [](const std::string& id){ for (auto& r : g_spRoster) if (r == id) return true; return false; };

    ImGui::TextColored(ORANGE, ICON_FA_SKULL "  %s", TR(sp_title));
    ImGui::SameLine();
    if (ImGui::SmallButton(ICON_FA_ROTATE "###spref")) g_spScanWant = true;
    ImGui::TextWrapped("%s", TR(sp_desc));
    ImGui::Separator();

    // barre de recherche + filtre "spawnables ici"
    ImGui::SetNextItemWidth(220 * sc);
    ImGui::InputTextWithHint("##spsearch", TR(sp_search), g_spSearch, sizeof(g_spSearch));
    if (ImGui::IsItemClicked()) ActivateKeyboard(g_spSearch, sizeof(g_spSearch));
    ImGui::SameLine();
    ImGui::Checkbox(TR(sp_hereonly), &g_spHereOnly);
    ImGui::TextColored(GREEN, ICON_FA_CIRCLE_CHECK " %s : %d", TR(sp_here), (int)g_spRoster.size());
    ImGui::SameLine(); ImGui::TextDisabled("| %s : %d", TR(sp_available), (int)g_spList.size());
    ImGui::TextColored(ImVec4(0.55f,0.75f,1.0f,1.0f), ICON_FA_CIRCLE_INFO " %s", g_spDbg);   // diagnostic

    static ImGuiTableFlags tf = ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY;
    if (ImGui::BeginTable("SpTable", 2, tf, ImVec2(0, 210 * sc))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn(TR(sp_col_entity), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn(TR(sp_col_pick),   ImGuiTableColumnFlags_WidthFixed, 90 * sc);
        ImGui::TableHeadersRow();
        for (int i = 0; i < (int)g_spList.size(); i++) {
            const std::string& id = g_spList[i].id;
            if (g_spSearch[0] && !IBContainsCI(id, g_spSearch)) continue;
            bool here = isHere(id);
            if (g_spHereOnly && !here) continue;
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            bool sel = (strcmp(g_spSelId, id.c_str()) == 0);
            if (here) { ImGui::TextColored(GREEN, ICON_FA_CIRCLE_CHECK); ImGui::SameLine(); }
            if (sel)       ImGui::TextColored(GREEN, "%s", id.c_str());
            else if (here) ImGui::TextColored(ImVec4(0.75f,1.0f,0.80f,1.0f), "%s", id.c_str());
            else           ImGui::TextUnformatted(id.c_str());
            ImGui::TableSetColumnIndex(1);
            ImGui::PushID(i);
            if (ImGui::SmallButton(sel ? ICON_FA_CIRCLE_CHECK "###pk" : TR(sp_select)))
                snprintf(g_spSelId, sizeof(g_spSelId), "%s", id.c_str());
            ImGui::PopID();
        }
        ImGui::EndTable();
    }

    if (g_spList.empty())
        ImGui::TextColored(GREY, "%s", TR(sp_noenemies));

    ImGui::Separator();
    ImGui::TextColored(ORANGE, "%s", TR(sp_selected)); ImGui::SameLine();
    ImGui::TextColored(g_spSelId[0] ? GREEN : GREY, "%s", g_spSelId[0] ? g_spSelId : "-");

    ImGui::SetNextItemWidth(160 * sc);
    ImGui::SliderInt(TR(sp_count), &g_spCount, 1, 20);
    ImGui::SetNextItemWidth(160 * sc);
    ImGui::SliderFloat(TR(sp_radius), &g_spRadius, 1.0f, 30.0f, "%.0f m");

    // bouton SPAWN
    bool canSpawn = g_spSelId[0] && !g_spDoWant;
    if (!canSpawn) ImGui::BeginDisabled();
    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.75f,0.20f,0.20f,1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.90f,0.28f,0.28f,1.0f));
    char spBtn[96]; snprintf(spBtn, sizeof(spBtn), ICON_FA_SKULL "  %s", TR(sp_spawn));
    if (ImGui::Button(spBtn, ImVec2(-1.0f, 40 * sc))) g_spDoWant = true;
    ImGui::PopStyleColor(2);
    if (!canSpawn) ImGui::EndDisabled();

    if (g_spSpawned > 0)
        ImGui::TextColored(GREEN, "%s : %d", TR(sp_lastspawn), g_spSpawned);

    ImGui::Spacing();
    ImGui::TextColored(GREY, ICON_FA_CIRCLE_INFO "  %s", TR(sp_note));

    // ─────────── EVENTS de la location ───────────
    ImGui::Spacing();
    ImGui::Separator();
    if (ImGui::CollapsingHeader(TR(sp_events))) {
        ImGui::SameLine();
        if (ImGui::SmallButton(ICON_FA_ARROWS_ROTATE "##evrf")) g_spEvScanWant = true;

        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##evsearch", TR(sp_search), g_spEvSearch, sizeof(g_spEvSearch));
        if (ImGui::IsItemClicked()) ActivateKeyboard(g_spEvSearch, sizeof(g_spEvSearch));

        ImGui::BeginChild("##evlist", ImVec2(0, 150 * sc), true);
        int shown = 0;
        for (const std::string& id : g_spEvList) {
            if (g_spEvSearch[0] && !IBContainsCI(id, g_spEvSearch)) continue;
            bool sel = (strcmp(id.c_str(), g_spEvTrigId) == 0);
            if (ImGui::Selectable(id.c_str(), sel))
                snprintf(g_spEvTrigId, sizeof(g_spEvTrigId), "%s", id.c_str());
            shown++;
        }
        if (shown == 0) ImGui::TextColored(GREY, "%s", TR(sp_noevents));
        ImGui::EndChild();

        // saisie manuelle d'un event id (au cas ou il n'est pas liste)
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##evid", TR(sp_evid), g_spEvTrigId, sizeof(g_spEvTrigId));
        if (ImGui::IsItemClicked()) ActivateKeyboard(g_spEvTrigId, sizeof(g_spEvTrigId));

        ImGui::TextColored(ORANGE, "%s", TR(sp_selected)); ImGui::SameLine();
        ImGui::TextColored(g_spEvTrigId[0] ? GREEN : GREY, "%s", g_spEvTrigId[0] ? g_spEvTrigId : "-");

        bool canTrig = g_spEvTrigId[0] && !g_spEvTrigWant;
        if (!canTrig) ImGui::BeginDisabled();
        ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.20f,0.55f,0.75f,1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.28f,0.68f,0.90f,1.0f));
        char evBtn[96]; snprintf(evBtn, sizeof(evBtn), ICON_FA_BOLT "  %s", TR(sp_trigger));
        if (ImGui::Button(evBtn, ImVec2(-1.0f, 36 * sc))) g_spEvTrigWant = true;
        ImGui::PopStyleColor(2);
        if (!canTrig) ImGui::EndDisabled();

        ImGui::TextColored(GREY, ICON_FA_CIRCLE_INFO "  %s", TR(sp_evnote));
    }

    DrawSpawnNpc();   // section NPC : kill / friendly / TP (def. Radar.h, tick via SpawnGameTick)

    ImGui::PopID();
}
