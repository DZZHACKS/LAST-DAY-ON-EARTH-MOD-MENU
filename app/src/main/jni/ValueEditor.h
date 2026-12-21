// =====================================================================
//  ValueEditor.h — Editer des valeurs du jeu, classees par categorie.
//
//  Recherche AGNOSTIQUE A L'IMAGE : Il2CppFindImageOfClass(ns, cls) decouvre
//  la bonne DLL (ex. Kefir.Ldoe.Common.LdoeClient.dll) -> plus jamais de nom
//  de DLL code en dur.
//
//  CATEGORIE "Battle Pass" :
//    BattlePassModel (LdoeClient.Models.BattlePass) = modele client heap.
//      _battlePassLevel @0x28 -> BattlePassLevelModel
//    On LIT via les GETTERS du jeu (fiables, peu importe le layout interne) :
//      BattlePassLevelModel.get_TotalPoints / get_CurrentLevel / get_MaxLevel
//      BattlePassModel.get_IsPremiumUnlocked
//    On EDITE le niveau via le champ cache BattlePassLevelModel._currentLevel
//      @0x30 (int brut) -> ecriture directe, crash-safe.
//
//  NB serveur : ces valeurs (passe/season) sont validees serveur ; une
//  edition locale change l'AFFICHAGE mais peut etre re-synchronisee.
//
//  Tous les offsets/images/methodes resolus en AUTO (repli = valeur connue).
//  Heap-walk + appels a la demande, sur le thread du jeu.
//
//  Inclure APRES Languages.h, Globals.h, Toast.h, InboxAddItem.h (IBNumericField).
// =====================================================================
#pragma once

#include <vector>
#include <string>
#include <utility>
#include <unordered_map>
#include <unordered_set>
#include <mutex>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "AutoUpdate/Il2CppLiveness.h"

static const char* VE_NSBPM = "LdoeClient.Models.BattlePass";   // BattlePassModel / BattlePassLevelModel
static const char* VE_NSEC  = "Assets.Core.Game.Dialogs.EventCalendar.Core.Models";        // EventCalendarModel
static const char* VE_NSECI = "Assets.Core.Game.Dialogs.EventCalendar.Core.Models.Items";  // EventCalendarItemModel
static const char* VE_NSUSR = "Assets.Core.Models.Users";        // Player
static const char* VE_NSCHR = "Assets.Core.Models.Characters";   // CharacterModel

// offsets de champs : 100% auto (VEResolve), valeurs = repli
static size_t ve_off_level    = 0;   // BattlePassModel._battlePassLevel
static size_t ve_off_curlevel = 0;   // BattlePassLevelModel._currentLevel (int brut, editable)
static size_t ve_off_events   = 0;   // EventCalendarModel._events (Dictionary<string,item>)
static size_t ve_off_evactive = 0;   // EventCalendarItemModel._isActive  (bool)
static size_t ve_off_evunlock = 0;   // EventCalendarItemModel._isUnlocked (bool)
static size_t ve_off_playerres = 0;  // Player.<Resources>  (IResourceCollection)
static size_t ve_off_playerchr = 0;  // Player.<Character>  (CharacterModel)
static size_t ve_off_charstats = 0; // CharacterModel.<Stats> (IResourceCollection)
static size_t ve_off_rescoll_d = 0;  // ResourceCollection._data (Dictionary<string,IResource>)

static bool          ve_init = false, ve_resolved = false;
static volatile bool ve_want = false;

// snapshot (jeu -> rendu)
static volatile bool g_veFound   = false;
static volatile int  g_vePoints  = 0;
static volatile int  g_veLevel   = 0;
static volatile int  g_veMax     = 0;
static volatile bool g_vePremium = false;
static void*         g_veLevelModel = nullptr;
static volatile int  g_veDbgM = 0;                   // nb BattlePassModel trouves
static char          g_veImg[80] = "?";              // image decouverte

// requete (rendu -> jeu) : 0=rien 1=set level 2=toggle event
static volatile int  ve_pend     = 0;
static volatile int  ve_setLevel = 0;

// ── Events (jeu -> rendu) ──
struct EvRow { std::string id; void* model; bool active; bool unlocked; };
static std::mutex         ve_evMtx;
static std::vector<EvRow> g_evRows, g_evBack;
static volatile bool      g_evReady = false;
static volatile int       g_evDbg = 0;            // nb EventCalendarModel trouves
static void* volatile     g_evTarget = nullptr;   // event a basculer
static volatile int       g_evField  = 0;         // 0=active 1=unlock
static volatile bool      g_evVal    = false;

// ── Resources (jeu -> rendu) : Player.Resources + Character.Stats ──
struct ResRow { std::string id; void* res; double amount; int grp; };  // grp:0=res 1=stat
static std::mutex          ve_resMtx;
static std::vector<ResRow> g_resRows, g_resBack;
static volatile bool       g_resReady = false;
static volatile int        g_resDbg = 0;           // nb Player trouves
static std::vector<void*>  ve_applyList;            // ressources a editer (multi)
static volatile double     ve_resVal    = 0.0;

// ── Vues des ressources (nom / icone / description du JEU) ──
//  References.ServerResourceViewDescriptions / ResourceViewDescriptions /
//  StatsViewDescriptions : Descriptions<ResourceViewDescription> (id -> vue).
struct ResView { std::string icon, iconSmall, name, desc; };
static std::unordered_map<std::string, ResView> g_resViews, g_resViewsBack;   // sous ve_resMtx
static size_t ve_off_refs_rv = 0, ve_off_refs_srv = 0, ve_off_refs_stv = 0;
static size_t ve_off_rv_icon = 0, ve_off_rv_iconS = 0, ve_off_rv_name = 0, ve_off_rv_desc = 0, ve_off_rv_tip = 0;

// statut + toast
static const char*          ve_statusId  = nullptr;
static volatile int ve_statusSeq = 0;
static int          ve_statusSeen = 0;

// getters du jeu (instance, methodInfo)
static int  (*fn_total)(void*, void*) = nullptr; static void* mi_total = nullptr;  // get_TotalPoints
static int  (*fn_level)(void*, void*) = nullptr; static void* mi_level = nullptr;  // get_CurrentLevel
static int  (*fn_max)(void*, void*)   = nullptr; static void* mi_max   = nullptr;  // get_MaxLevel
static bool (*fn_prem)(void*, void*)  = nullptr; static void* mi_prem  = nullptr;  // get_IsPremiumUnlocked

// ── Decouverte d'image (cache) : plus jamais de DLL codee en dur ──
static std::unordered_map<std::string, const char*> ve_imgCache;
static const char* VEImg(const char* ns, const char* cls) {
    std::string key = std::string(ns) + "|" + cls;
    auto it = ve_imgCache.find(key);
    if (it != ve_imgCache.end()) return it->second;
    const char* img = Il2CppFindImageOfClass(ns, cls);   // ptr stable il2cpp, ou nullptr
    ve_imgCache[key] = img;
    return img;
}
static size_t VEFieldOff(const char* ns, const char* cls, const char* field, size_t fb) {
    const char* img = VEImg(ns, cls);
    if (!img) return fb;
    size_t o = Il2CppGetFieldOffset(img, ns, cls, field);
    return (o == (size_t)-1 || o < 0x10 || o > 0x400) ? fb : o;
}
// Variante sans plafond 0x400 : les champs de References sont loin (0x448...).
static size_t VEFieldOffAny(const char* ns, const char* cls, const char* field, size_t fb) {
    const char* img = VEImg(ns, cls);
    if (!img) return fb;
    size_t o = Il2CppGetFieldOffset(img, ns, cls, field);
    return (o == (size_t)-1 || o < 0x10 || o > 0x2000) ? fb : o;
}
static void* VEMethodFn(const char* ns, const char* cls, const char* name, int argc) {
    const char* img = VEImg(ns, cls);
    return img ? Il2CppGetMethodOffset(img, ns, cls, name, argc) : nullptr;
}
static void* VEMethodMi(const char* ns, const char* cls, const char* name, int argc) {
    const char* img = VEImg(ns, cls);
    return img ? Il2CppGetMethod(img, ns, cls, name, argc) : nullptr;
}
static std::vector<void*> VEFind(const char* ns, const char* cls) {
    const char* img = VEImg(ns, cls);
    if (!img) return std::vector<void*>();
    return Il2CppFindObjects(img, ns, cls);
}

static void VEResolve() {
    if (ve_resolved) return;
    ve_resolved = true;
    ve_off_level    = VEFieldOff(VE_NSBPM, "BattlePassModel",      "_battlePassLevel", 0x28);
    ve_off_curlevel = VEFieldOff(VE_NSBPM, "BattlePassLevelModel", "_currentLevel",    0x30);
    fn_total = (int(*)(void*,void*)) VEMethodFn(VE_NSBPM, "BattlePassLevelModel", "get_TotalPoints",  0);
    mi_total =                       VEMethodMi(VE_NSBPM, "BattlePassLevelModel", "get_TotalPoints",  0);
    fn_level = (int(*)(void*,void*)) VEMethodFn(VE_NSBPM, "BattlePassLevelModel", "get_CurrentLevel", 0);
    mi_level =                       VEMethodMi(VE_NSBPM, "BattlePassLevelModel", "get_CurrentLevel", 0);
    fn_max   = (int(*)(void*,void*)) VEMethodFn(VE_NSBPM, "BattlePassLevelModel", "get_MaxLevel",     0);
    mi_max   =                       VEMethodMi(VE_NSBPM, "BattlePassLevelModel", "get_MaxLevel",     0);
    fn_prem  = (bool(*)(void*,void*))VEMethodFn(VE_NSBPM, "BattlePassModel",      "get_IsPremiumUnlocked", 0);
    mi_prem  =                       VEMethodMi(VE_NSBPM, "BattlePassModel",      "get_IsPremiumUnlocked", 0);
    ve_off_events   = VEFieldOff(VE_NSEC,  "EventCalendarModel",     "_events",      0x20);
    ve_off_evactive = VEFieldOff(VE_NSECI, "EventCalendarItemModel", "_isActive",    0x29);
    ve_off_evunlock = VEFieldOff(VE_NSECI, "EventCalendarItemModel", "_isUnlocked",  0x2A);
    ve_off_playerres = VEFieldOff(VE_NSUSR, "Player",         "<Resources>k__BackingField", 0x78);
    ve_off_playerchr = VEFieldOff(VE_NSUSR, "Player",         "<Character>k__BackingField",  0x60);
    ve_off_charstats = VEFieldOff(VE_NSCHR, "CharacterModel", "<Stats>k__BackingField",     0x178);
    ve_off_rescoll_d = VEFieldOff("Assets.Core.Models.Resources", "ResourceCollection", "_data", 0x10);
    // Vues des ressources (nom, icone, description)
    const char* NSR = "Client.Models.References";
    ve_off_refs_rv  = VEFieldOffAny(NSR, "References", "<ResourceViewDescriptions>k__BackingField",       0x448);
    ve_off_refs_srv = VEFieldOffAny(NSR, "References", "<ServerResourceViewDescriptions>k__BackingField", 0x4D8);
    ve_off_refs_stv = VEFieldOffAny(NSR, "References", "<StatsViewDescriptions>k__BackingField",          0x618);
    const char* NSV = "Assets.Core.Game.Shop.ResourceViewDescriptions";
    ve_off_rv_icon  = VEFieldOff(NSV, "ResourceViewDescription", "<Icon>k__BackingField",               0x18);
    ve_off_rv_iconS = VEFieldOff(NSV, "ResourceViewDescription", "<IconSmall>k__BackingField",          0x20);
    ve_off_rv_name  = VEFieldOff(NSV, "ResourceViewDescription", "<Name>k__BackingField",               0x30);
    ve_off_rv_desc  = VEFieldOff(NSV, "ResourceViewDescription", "<Description>k__BackingField",        0x38);
    ve_off_rv_tip   = VEFieldOff(NSV, "ResourceViewDescription", "<TooltipDescription>k__BackingField", 0x58);
}

// Lit un Dictionary<string, X> (layout mscorlib) -> (cle, valeur ptr).
static void VEDictEntries(void* coll, size_t dictOff, std::vector<std::pair<std::string,void*>>& out) {
    out.clear();
    if (!coll || (uintptr_t)coll < 0x10000) return;
    void* dict = *(void**)((char*)coll + dictOff);
    if (!dict || (uintptr_t)dict < 0x10000) return;
    void* entries = *(void**)((char*)dict + 0x18);     // _entries
    int   count   = *(int*)((char*)dict + 0x20);       // _count
    if (!entries || (uintptr_t)entries < 0x10000 || count < 0 || count > 20000) return;
    char* data = (char*)entries + 0x20;                // donnees du tableau il2cpp
    for (int i = 0; i < count; i++) {
        char* e = data + (size_t)i * 0x18;             // Entry<ref,ref> = 0x18
        if (*(int*)(e + 0x0) < 0) continue;            // slot libere
        void* key = *(void**)(e + 0x8);
        void* val = *(void**)(e + 0x10);
        if (!key) continue;
        out.push_back(std::make_pair(IBReadStr(key), val));
    }
}

// Liste les events (EventCalendarModel le plus rempli -> _events).
static void VEFindEvents() {
    std::vector<EvRow> rows;
    std::vector<void*> ms = VEFind(VE_NSEC, "EventCalendarModel");
    g_evDbg = (int)ms.size();
    void* best = nullptr; int bestN = -1;
    for (void* m : ms) {
        if (!m || (uintptr_t)m < 0x10000) continue;
        std::vector<std::pair<std::string,void*>> es;
        VEDictEntries(m, ve_off_events, es);
        if ((int)es.size() > bestN) { bestN = (int)es.size(); best = m; }
    }
    if (best) {
        std::vector<std::pair<std::string,void*>> es;
        VEDictEntries(best, ve_off_events, es);
        for (auto& p : es) {
            if (!p.second || (uintptr_t)p.second < 0x10000 || p.first.empty()) continue;
            EvRow r; r.id = p.first; r.model = p.second;
            r.active   = *(bool*)((char*)p.second + ve_off_evactive);
            r.unlocked = *(bool*)((char*)p.second + ve_off_evunlock);
            rows.push_back(r);
        }
    }
    std::lock_guard<std::mutex> lk(ve_evMtx);
    g_evBack.swap(rows);
    g_evReady = true;
}

// Enumere une IResourceCollection (ResourceCollection._data) -> lignes id/amount.
static void VECollectResources(void* coll, int grp, std::vector<ResRow>& out) {
    if (!coll || (uintptr_t)coll < 0x10000) return;
    std::vector<std::pair<std::string,void*>> es;
    VEDictEntries(coll, ve_off_rescoll_d, es);       // _data @ 0x10
    for (auto& p : es) {
        if (!p.second || (uintptr_t)p.second < 0x10000 || p.first.empty()) continue;
        ResRow r; r.id = p.first; r.res = p.second; r.grp = grp;
        r.amount = Il2CppCallDoubleGetter(p.second, "GetAmount");   // methode officielle
        out.push_back(r);
    }
}

// Texte d'une vue : terme de localisation -> texte traduit (I2) ; un texte deja
// lisible (avec espaces) est garde ; un terme sans traduction est ignore.
static std::string VEViewText(void* s) {
    if (!s || (uintptr_t)s < 0x10000) return "";
    const std::string raw = IcnReadStrU8(s);
    if (raw.empty()) return "";
    const std::string tr = IcnTranslateTerm(raw);
    if (!tr.empty()) return tr;
    return raw.find(' ') != std::string::npos ? IcnStripRichText(raw) : std::string();
}
// Remplit les vues des ids demandes (une fois par id : un id absent des 3
// dictionnaires est memorise vide, pas de nouvelle recherche). Thread du jeu.
static void VELoadResViews(const std::unordered_set<std::string>& want, std::unordered_map<std::string, ResView>& cache) {
    void* refs = nullptr;
    const char* img = VEImg("Client.Models.References", "References");
    if (img) Il2CppGetStaticFieldValue(img, "Client.Models.References", "References", "_referenceInstance", &refs);
    if (refs && (uintptr_t)refs > 0x10000) {
        const size_t offs[3] = { ve_off_refs_srv, ve_off_refs_rv, ve_off_refs_stv };   // serveur d'abord (monnaies d'event)
        for (size_t off : offs) {
            std::vector<std::pair<std::string, void*>> es;
            VEDictEntries(refs, off, es);
            for (auto& p : es) {
                if (!want.count(p.first) || cache.count(p.first)) continue;
                if (!p.second || (uintptr_t)p.second < 0x10000) continue;
                ResView v;
                void* ic = *(void**)((char*)p.second + ve_off_rv_icon);
                void* is = *(void**)((char*)p.second + ve_off_rv_iconS);
                if (ic && (uintptr_t)ic > 0x10000) v.icon = IcnReadStr(ic);
                if (is && (uintptr_t)is > 0x10000) v.iconSmall = IcnReadStr(is);
                v.name = VEViewText(*(void**)((char*)p.second + ve_off_rv_name));
                v.desc = VEViewText(*(void**)((char*)p.second + ve_off_rv_desc));
                if (v.desc.empty()) v.desc = VEViewText(*(void**)((char*)p.second + ve_off_rv_tip));
                cache[p.first] = v;
            }
        }
    }
    for (const std::string& id : want) if (!cache.count(id)) cache[id] = ResView();
}

// Player.Resources (coins/xp/currencies) + Character.Stats (hp/stamina...).
static void VEFindResources() {
    std::vector<ResRow> rows;
    std::vector<void*> players = VEFind(VE_NSUSR, "Player");
    g_resDbg = (int)players.size();
    void* best = nullptr; int bestN = -1;
    for (void* pl : players) {
        if (!pl || (uintptr_t)pl < 0x10000) continue;
        void* coll = *(void**)((char*)pl + ve_off_playerres);
        std::vector<std::pair<std::string,void*>> es;
        VEDictEntries(coll, ve_off_rescoll_d, es);
        if ((int)es.size() > bestN) { bestN = (int)es.size(); best = pl; }
    }
    if (best) {
        VECollectResources(*(void**)((char*)best + ve_off_playerres), 0, rows);   // resources joueur
        void* chr = *(void**)((char*)best + ve_off_playerchr);                     // -> CharacterModel
        if (chr && (uintptr_t)chr > 0x10000)
            VECollectResources(*(void**)((char*)chr + ve_off_charstats), 1, rows); // stats perso
    }
    // Vues (nom / icone / description) : cache du thread du jeu, relu si la langue change.
    static std::unordered_map<std::string, ResView> s_views;
    static int s_lang = -1;
    if (s_lang != selectedLanguage) { s_lang = selectedLanguage; s_views.clear(); }
    std::unordered_set<std::string> want;
    for (const ResRow& r : rows) if (!s_views.count(r.id)) want.insert(r.id);
    if (!want.empty()) VELoadResViews(want, s_views);
    std::unordered_map<std::string, ResView> views;
    for (const ResRow& r : rows) { auto it = s_views.find(r.id); if (it != s_views.end()) views[r.id] = it->second; }

    std::lock_guard<std::mutex> lk(ve_resMtx);
    g_resBack.swap(rows);
    g_resViewsBack.swap(views);
    g_resReady = true;
}

// Lit le battle pass via les getters du jeu (fiable).
static bool VEReadModel(void* model) {
    if (!model || (uintptr_t)model < 0x10000) return false;
    void* lvl = *(void**)((char*)model + ve_off_level);
    if (!lvl || (uintptr_t)lvl < 0x10000) return false;
    g_veLevelModel = lvl;
    g_vePoints = (fn_total && mi_total) ? fn_total(lvl, mi_total) : 0;
    g_veLevel  = (fn_level && mi_level) ? fn_level(lvl, mi_level) : 0;
    g_veMax    = (fn_max   && mi_max)   ? fn_max(lvl, mi_max)     : 0;
    g_vePremium= (fn_prem  && mi_prem)  ? fn_prem(model, mi_prem) : false;
    g_veFound  = true;
    return true;
}
static void VEFindBP() {
    g_veFound = false; g_veLevelModel = nullptr;
    const char* imgM = VEImg(VE_NSBPM, "BattlePassModel");
    snprintf(g_veImg, sizeof(g_veImg), "%s", imgM ? imgM : "(none)");
    std::vector<void*> ms = VEFind(VE_NSBPM, "BattlePassModel");
    g_veDbgM = (int)ms.size();
    // Plusieurs BattlePassModel peuvent exister (templates vides -> level 0). On choisit
    // celui qui a le plus grand MaxLevel (= le battle pass REEL actif) au lieu du 1er venu,
    // sinon le level s'affichait a 0/faux.
    void* best = nullptr; long bestScore = -1;
    for (void* m : ms) {
        if (!m || (uintptr_t)m < 0x10000) continue;
        void* lvl = *(void**)((char*)m + ve_off_level);
        if (!lvl || (uintptr_t)lvl < 0x10000) continue;
        int mx = (fn_max   && mi_max)   ? fn_max(lvl, mi_max)     : 0;
        int cl = (fn_level && mi_level) ? fn_level(lvl, mi_level) : 0;
        int tp = (fn_total && mi_total) ? fn_total(lvl, mi_total) : 0;
        long score = (long)mx * 1000000 + (long)cl * 1000 + tp;   // MaxLevel prioritaire
        if (score > bestScore) { bestScore = score; best = m; }
    }
    if (best) VEReadModel(best);
}

// Ecrit une ressource de facon MAXIMALE :
//  1) champ direct _amount.(LongProperty)._value  -> effet client immediat
//  2) methode officielle SetAmount(double)        -> declenche les events (UI jeu)
// Puis VERIFIE via GetAmount : si ca n'a pas pris -> valeur verrouillee serveur.
static bool VESetResource(void* res, double val, bool* reverted) {
    if (reverted) *reverted = false;
    if (!res || (uintptr_t)res < 0x10000) return false;
    bool wrote = false;
    // 1) champ direct (offsets resolus via la classe REELLE -> generiques OK)
    size_t offA = Il2CppGetFieldOffsetFromObject(res, "_amount");
    if (offA != (size_t)-1 && offA < 0x400) {
        void* prop = *(void**)((char*)res + offA);        // LongProperty*
        if (prop && (uintptr_t)prop > 0x10000) {
            size_t offV = Il2CppGetFieldOffsetFromObject(prop, "_value");
            if (offV != (size_t)-1 && offV < 0x100) {
                *(long long*)((char*)prop + offV) = (long long)val;
                wrote = true;
            }
        }
    }
    // 2) methode officielle (fire les change events)
    if (Il2CppInvokeSafeDoubleArg(res, "SetAmount", val)) wrote = true;
    // verification
    if (wrote && reverted) {
        double now = Il2CppCallDoubleGetter(res, "GetAmount");
        if (now < val - 1.0 || now > val + 1.0) *reverted = true;   // le serveur a corrige
    }
    return wrote;
}

static void VEApply() {
    bool ok = true; bool reverted = false;
    if (ve_pend == 1) {
        if (!g_veLevelModel || (uintptr_t)g_veLevelModel < 0x10000) { VEFindBP(); if (!g_veLevelModel) return; }
        *(int*)((char*)g_veLevelModel + ve_off_curlevel) = ve_setLevel;
    } else if (ve_pend == 2) {
        if (g_evTarget && (uintptr_t)g_evTarget > 0x10000)
            *(bool*)((char*)g_evTarget + (g_evField ? ve_off_evunlock : ve_off_evactive)) = g_evVal;
    } else if (ve_pend == 3) {   // set MULTIPLE ressources (double ecriture + verif)
        int okc = 0;
        for (void* res : ve_applyList) {
            bool rv = false;
            if (VESetResource(res, ve_resVal, &rv)) okc++;
            if (rv) reverted = true;
        }
        ok = (okc > 0);
    }
    ve_statusId = !ok ? TR(ve_failed) : (reverted ? TR(ve_server) : TR(ve_done));
    ve_statusSeq++;
}

// ── TICK game-thread (heap-walk a la demande) ──
static void VETick() {
    VEResolve();
    if (ve_pend) { VEApply(); ve_pend = 0; ve_want = true; return; }   // 0 APRES VEApply
    if (ve_want) { ve_want = false; VEFindBP(); VEFindEvents(); VEFindResources(); }
}
void ValueEditorGameTick() { if (!ve_init) return; VETick(); }

// Recherche de sous-chaine insensible a la casse (hay contient needle ?).
static bool VEContainsCI(const std::string& hay, const char* needle) {
    if (!needle || !needle[0]) return true;
    size_t nlen = strlen(needle);
    if (nlen > hay.size()) return false;
    for (size_t i = 0; i + nlen <= hay.size(); i++) {
        size_t j = 0;
        for (; j < nlen; j++) {
            char a = hay[i + j], b = needle[j];
            if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
            if (b >= 'A' && b <= 'Z') b = (char)(b + 32);
            if (a != b) break;
        }
        if (j == nlen) return true;
    }
    return false;
}

// ─────────────────────────────────────────────────────────────────────
//  UI — "Value Editor"
// ─────────────────────────────────────────────────────────────────────
void DrawValueEditor() {
    ImGui::PushID("ldoe_ve");
    if (!ve_init) { ve_init = true; ve_want = true; }
    if (ve_statusSeq != ve_statusSeen) {
        ve_statusSeen = ve_statusSeq;
        if (ve_statusId != nullptr) ShowToast(ve_statusId, true);
    }
    if (g_evReady) { std::lock_guard<std::mutex> lk(ve_evMtx); g_evRows = g_evBack; g_evReady = false; }
    if (g_resReady) { std::lock_guard<std::mutex> lk(ve_resMtx); g_resRows = g_resBack; g_resReady = false; }

    const ImVec4 ORANGE(1.0f,0.80f,0.30f,1.0f), GREY(0.6f,0.6f,0.6f,1.0f),
                 GOLD(1.0f,0.80f,0.35f,1.0f), GREEN(0.45f,1.0f,0.55f,1.0f);
    float sc = g_MenuScale;

    ImGui::TextColored(ORANGE, "%s", TR(ve_title));
    ImGui::SameLine();
    if (ImGui::SmallButton(ICON_FA_DOWNLOAD "###veref")) ve_want = true;
    ImGui::Separator();

    // ═══ Categorie : Battle Pass ═══
    ImGui::TextColored(GOLD, "%s", TR(ve_bp));
    ImGui::TextDisabled("img=%s  models=%d", g_veImg, g_veDbgM);   // diagnostic
    if (!g_veFound) {
        ImGui::TextColored(GREY, "%s", TR(ve_notfound));
    } else {
        ImGui::TextUnformatted(TR(ve_points)); ImGui::SameLine(); ImGui::TextColored(GOLD, "%d", g_vePoints);
        ImGui::TextUnformatted(TR(ve_premium)); ImGui::SameLine();
        ImGui::TextColored(g_vePremium ? GREEN : GREY, "%s", g_vePremium ? "ON" : "OFF");

        ImGui::TextUnformatted(TR(ve_level)); ImGui::SameLine();
        ImGui::TextColored(GOLD, "%d / %d", g_veLevel, g_veMax);
        static char buf[16] = "";
        IBNumericField("velvl", buf, sizeof(buf), 140 * sc);
        ImGui::SameLine();
        char lvlBtn[40]; snprintf(lvlBtn, sizeof(lvlBtn), "%s###velvlset", TR(ve_set));
        if (ImGui::Button(lvlBtn, ImVec2(90 * sc, 0)) && buf[0] && ve_pend == 0) {
            ve_setLevel = atoi(buf);
            ve_pend = 1;
        }
    }
    if (ve_pend) ImGui::TextColored(ORANGE, "%s", TR(bp_processing));

    // ═══ Categorie : Resources / Stats [S] — 2 vues + MULTI-SELECTION ═══
    ImGui::Separator();
    static int  ve_view = 0;                    // 0 = Resources, 1 = Stats [S]
    static char resFilter[32] = "";
    static char resEditBuf[24] = "";            // valeur a appliquer (clavier)
    static std::unordered_set<void*> ve_sel;    // ressources cochees (multi)

    int nRes = 0, nStat = 0;
    for (const ResRow& r : g_resRows) { if (r.grp == 1) nStat++; else nRes++; }

    // onglets : Resources | Stats [S]
    char tR[32], tS[32];
    snprintf(tR, sizeof(tR), "%s Resources (%d)###vtr", ve_view == 0 ? ">" : " ", nRes);
    snprintf(tS, sizeof(tS), "%s Stats [S] (%d)###vts", ve_view == 1 ? ">" : " ", nStat);
    // etats figes AVANT de dessiner -> Push/Pop toujours symetriques
    // (les boutons changent ve_view ; ne jamais tester ve_view pour le Pop).
    bool wasR = (ve_view == 0), wasS = (ve_view == 1);
    if (wasR) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.60f,0.08f,0.12f,1.0f));
    if (ImGui::Button(tR, ImVec2(160*sc,0))) { ve_view = 0; ve_sel.clear(); }
    if (wasR) ImGui::PopStyleColor();
    ImGui::SameLine();
    if (wasS) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.60f,0.08f,0.12f,1.0f));
    if (ImGui::Button(tS, ImVec2(160*sc,0))) { ve_view = 1; ve_sel.clear(); }
    if (wasS) ImGui::PopStyleColor();
    ImGui::TextDisabled("players=%d", g_resDbg);
    if (ve_view == 0) ImGui::TextColored(ImVec4(0.9f,0.6f,0.3f,1.0f), "%s", TR(ve_srvnote));

    // filtre (id + valeur, insensible a la casse)
    ImGui::SetNextItemWidth(160 * sc);
    ImGui::InputText("##vefilter", resFilter, sizeof(resFilter), ImGuiInputTextFlags_ReadOnly);
    if (ImGui::IsItemClicked()) ActivateKeyboard(resFilter, sizeof(resFilter));
    ImGui::SameLine(); ImGui::TextDisabled("%s (id+value)", TR(ve_filter));
    if (resFilter[0]) { ImGui::SameLine(); if (ImGui::SmallButton("X##veclr")) resFilter[0] = '\0'; }

    if (g_resRows.empty()) {
        ImGui::TextColored(GREY, "%s", TR(ve_notfound));
    } else {
        // barre de selection : compteur + tout/rien (sur les lignes AFFICHEES)
        std::vector<void*> visible;
        ImGui::TextColored(GOLD, "%s: %d", TR(ve_sel), (int)ve_sel.size());
        ImGui::SameLine(); bool doAll = ImGui::SmallButton(TR(ve_selall));
        ImGui::SameLine(); if (ImGui::SmallButton(TR(ve_selnone))) ve_sel.clear();

        static ImGuiTableFlags rtf = ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY;
        int shown = 0;
        if (ImGui::BeginTable("VeRes", 2, rtf, ImVec2(0, 240 * sc))) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("ID",     ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Value",  ImGuiTableColumnFlags_WidthFixed, 130 * sc);
            ImGui::TableHeadersRow();
            for (int i = 0; i < (int)g_resRows.size(); i++) {
                const ResRow& r = g_resRows[i];
                if (r.grp != ve_view) continue;           // vue courante uniquement
                char valstr[32]; snprintf(valstr, sizeof(valstr), "%.0f", r.amount);
                if (resFilter[0] && !VEContainsCI(r.id, resFilter) && !VEContainsCI(valstr, resFilter)) continue;
                shown++; visible.push_back(r.res);
                bool sel = ve_sel.count(r.res) > 0;
                ImGui::PushID(i);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                char lbl[110];
                snprintf(lbl, sizeof(lbl), "%s %s", sel ? "[x]" : "[  ]", r.id.c_str());
                if (ImGui::Selectable(lbl, sel, ImGuiSelectableFlags_SpanAllColumns)) {
                    if (sel) ve_sel.erase(r.res); else ve_sel.insert(r.res);
                    snprintf(resEditBuf, sizeof(resEditBuf), "%.0f", r.amount);  // pre-remplit
                }
                ImGui::TableNextColumn();
                ImGui::TextColored(GOLD, "%s", valstr);
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        if (doAll) for (void* p : visible) ve_sel.insert(p);
        if (resFilter[0]) ImGui::TextDisabled("%d / %d", shown, ve_view == 1 ? nStat : nRes);

        // application MULTI : valeur -> toutes les lignes cochees
        ImGui::Separator();
        IBNumericField("veresedit", resEditBuf, sizeof(resEditBuf), 130 * sc);
        ImGui::SameLine();
        char aLbl[56]; snprintf(aLbl, sizeof(aLbl), "%s (%d)###veresset", TR(ve_set), (int)ve_sel.size());
        if (ImGui::Button(aLbl, ImVec2(130 * sc, 0)) && resEditBuf[0] && !ve_sel.empty() && ve_pend == 0) {
            ve_applyList.assign(ve_sel.begin(), ve_sel.end());
            ve_resVal = atof(resEditBuf); ve_pend = 3;
        }
        ImGui::SameLine();
        if (ImGui::Button("MAX###veresmax", ImVec2(70 * sc, 0)) && !ve_sel.empty() && ve_pend == 0) {
            ve_applyList.assign(ve_sel.begin(), ve_sel.end());
            ve_resVal = 1e9; ve_pend = 3;
            snprintf(resEditBuf, sizeof(resEditBuf), "%.0f", ve_resVal);
        }
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.55f,0.20f,0.20f,1.0f));
        if (ImGui::Button("RESET###veresrst", ImVec2(70 * sc, 0)) && !ve_sel.empty() && ve_pend == 0) {
            ve_applyList.assign(ve_sel.begin(), ve_sel.end());
            ve_resVal = 0.0; ve_pend = 3;
            snprintf(resEditBuf, sizeof(resEditBuf), "0");
        }
        ImGui::PopStyleColor();
    }

    // ═══ Categorie : Events ═══
    ImGui::Separator();
    ImGui::TextColored(GOLD, "%s", TR(ve_events));
    ImGui::SameLine(); ImGui::TextColored(GOLD, "(%d)", (int)g_evRows.size());
    ImGui::TextDisabled("calendar=%d", g_evDbg);   // diagnostic
    if (g_evRows.empty()) {
        ImGui::TextColored(GREY, "%s", TR(ve_ev_none));
    } else {
        static ImGuiTableFlags etf = ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY;
        if (ImGui::BeginTable("VeEvents", 4, etf, ImVec2(0, 240 * sc))) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("#",                       ImGuiTableColumnFlags_WidthFixed, 36 * sc);
            ImGui::TableSetupColumn("Event",                  ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn(TR(ve_ev_active), ImGuiTableColumnFlags_WidthFixed, 70 * sc);
            ImGui::TableSetupColumn(TR(ve_ev_unlock), ImGuiTableColumnFlags_WidthFixed, 90 * sc);
            ImGui::TableHeadersRow();
            for (int i = 0; i < (int)g_evRows.size(); i++) {
                const EvRow& r = g_evRows[i];
                ImGui::PushID(i);
                ImGui::TableNextRow();
                ImGui::TableNextColumn(); ImGui::Text("%d", i + 1);
                ImGui::TableNextColumn(); ImGui::TextUnformatted(r.id.c_str());
                ImGui::TableNextColumn();
                bool a = r.active;
                if (ImGui::Checkbox("##act", &a) && ve_pend == 0) { g_evTarget = r.model; g_evField = 0; g_evVal = a; ve_pend = 2; }
                ImGui::TableNextColumn();
                bool u = r.unlocked;
                if (ImGui::Checkbox("##unl", &u) && ve_pend == 0) { g_evTarget = r.model; g_evField = 1; g_evVal = u; ve_pend = 2; }
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
    }

    ImGui::Separator();
    ImGui::TextDisabled("%s", TR(ve_soon));
    ImGui::PopID();
}

// ─────────────────────────────────────────────────────────────────────
//  UI — "Pontos de Evento" : augmenter les points d'evenements saisonniers
//  (Hunter / Community / Fair...) UN PAR UN.
//
//  Les points d'event sont des RESSOURCES du joueur (Player.Resources) : on
//  reutilise le scan et l'ecriture du Value Editor (thread du jeu via
//  ValueEditorGameTick, ecriture _amount + SetAmount puis verification
//  GetAmount). Les ids viennent des donnees du serveur (pas du dump) : la page
//  filtre par mots-cles (event/season/point/hunt/fair/commun...) et permet de
//  tout afficher. SERVEUR-AUTORITAIRE : une correction serveur est detectee et
//  signalee (toast "ve_server").
// ─────────────────────────────────────────────────────────────────────
static bool VEIsEventPointId(const std::string& id) {
    static const char* const keys[] = { "event", "season", "point", "hunt", "fair",
                                        "commun", "score", "rating", "token" };
    for (const char* k : keys) if (VEContainsCI(id, k)) return true;
    return false;
}

// Reputation / factions (ids du serveur : mots-cles).
static bool VEIsRepId(const std::string& id) {
    static const char* const keys[] = { "reput", "faction", "standing", "relation" };
    for (const char* k : keys) if (VEContainsCI(id, k)) return true;
    return false;
}
// 0 = pontos do jogador, 1 = pontos de evento, 2 = reputacao.
static int VECategory(const std::string& id) {
    if (VEIsRepId(id)) return 2;
    if (VEIsEventPointId(id)) return 1;
    return 0;
}

// ─────────────────────────────────────────────────────────────────────
//  UI — page "Pontos de Evento" (maquette ZUKE BR)
//    cartes : Pontos do jogador / Pontos de evento / Reputacao
//    gauche : ressources de la categorie (recherche, cases, valeur)
//    centre : edition (atual -> novo, +1..+10K, Definir, Maximo, Zerar)
//    droite : informations (icone, nom, description DU JEU, id, valeur)
//  Ecriture inchangee : thread du jeu (ve_pend = 3), verification serveur.
// ─────────────────────────────────────────────────────────────────────
static const double VE_MAX_AMOUNT = 999999.0;
static int         ev_cat = 1;                    // categorie affichee (evenement par defaut)
static char        ev_search[48] = "";
static std::string ev_focus;                      // ressource ouverte (id)
static std::unordered_set<std::string> ev_checked;
static char        ev_newBuf[24] = "0";
static std::string ev_newFor;                     // id qui a pre-rempli ev_newBuf
static double      ev_resetArm = -10.0;           // "Zerar" : 2e appui dans les 3 s

static const ResView* VEView(const std::string& id) {
    auto it = g_resViews.find(id);
    return it == g_resViews.end() ? nullptr : &it->second;
}
// "event_points_hunter" -> "Event Points Hunter" (repli sans nom du jeu).
static std::string VEPrettyId(std::string s) {
    for (char& c : s) if (c == '_' || c == '-' || c == '.') c = ' ';
    bool up = true;
    for (char& c : s) { if (up && c >= 'a' && c <= 'z') c = (char)(c - 32); up = (c == ' '); }
    return s;
}
static std::string VEResName(const std::string& id) {
    const ResView* v = VEView(id);
    return (v && !v->name.empty()) ? v->name : VEPrettyId(id);
}
static const char* VECatIcon(int c) { return c == 2 ? ICON_FA_STAR : (c == 1 ? ICON_FA_TROPHY : ICON_FA_COINS); }
static const char* VECatName(int c) { return c == 2 ? TR(ev_cat_rep) : (c == 1 ? TR(ev_cat_event) : TR(ev_cat_player)); }
static const ResRow* VEFindRow(const std::string& id) {
    for (const ResRow& r : g_resRows) if (r.grp == 0 && r.id == id) return &r;
    return nullptr;
}

// Icone de la ressource : sprite DU JEU (vue), sinon le glyphe de sa categorie.
static void VEResIcon(ImDrawList* dl, const std::string& id, ImVec2 a, float sz, bool big) {
    using namespace ZukeBR;
    const ResView* v = VEView(id);
    std::string spr;
    if (v) spr = big ? (v->icon.empty() ? v->iconSmall : v->icon) : (v->iconSmall.empty() ? v->icon : v->iconSmall);
    int st = ICN_FAILED;
    ImTextureID t = (ImTextureID)0;
    if (!spr.empty()) t = IcnSpriteTexture(spr, false, &st);
    if (t) { dl->AddImage(t, a, ImVec2(a.x + sz, a.y + sz)); return; }
    if (!spr.empty() && st != ICN_FAILED) { IcnPlaceholderAt(dl, a, ImVec2(sz, sz), false); return; }
    const char* g = VECatIcon(VECategory(id));
    const float gs = sz * 0.62f;
    const ImVec2 gz = ImGui::GetFont()->CalcTextSizeA(gs, FLT_MAX, 0.0f, g);
    dl->AddText(ImGui::GetFont(), gs, ImVec2(a.x + (sz - gz.x) * 0.5f, a.y + (sz - gz.y) * 0.5f), kRedLight, g);
}

// Ligne de la liste : [case] [icone] nom ........ [valeur].
// Retour : 1 = ligne touchee (ouvrir), 2 = case touchee.
static int VEResRow(const ResRow& r, bool checked, bool focused, float h) {
    using namespace ZukeBR;
    const float s = S();
    ImGuiWindow* win = ImGui::GetCurrentWindow();
    const ImVec2 a = win->DC.CursorPos;
    const float w = ImMax(ImGui::GetContentRegionAvail().x, 60.0f * s);
    const float chkW = 44.0f * s;
    const bool cClick = ImGui::InvisibleButton("##c", ImVec2(chkW, h));
    const bool cHover = ImGui::IsItemHovered();
    ImGui::SameLine(0.0f, 0.0f);
    const bool rClick = ImGui::InvisibleButton("##r", ImVec2(w - chkW, h));
    const bool rHover = ImGui::IsItemHovered();
    const ImVec2 b(a.x + w, a.y + h);
    ImDrawList* dl = win->DrawList;
    const float rr = 10.0f * s;
    if (focused) dl->AddRectFilled(ImVec2(a.x - 2.0f, a.y - 2.0f), ImVec2(b.x + 2.0f, b.y + 2.0f), IM_COL32(255, 20, 35, 42), rr + 2.0f);
    dl->AddRectFilled(a, b, (checked || focused) ? IM_COL32(88, 11, 19, 238) : (rHover || cHover) ? IM_COL32(46, 13, 21, 236) : IM_COL32(19, 9, 13, 218), rr);
    dl->AddRect(a, b, (checked || focused) ? kRedLight : IM_COL32(86, 16, 22, 175), rr, 0, (checked || focused) ? 1.6f : 1.0f);
    const float cs = 24.0f * s;
    CheckVisual(dl, ImVec2(a.x + (chkW - cs) * 0.5f + 2.0f * s, a.y + (h - cs) * 0.5f), cs, checked, false, cHover);
    const float ih = h - 14.0f * s;
    VEResIcon(dl, r.id, ImVec2(a.x + chkW + 2.0f * s, a.y + 7.0f * s), ih, false);
    char v[32]; snprintf(v, sizeof(v), "%.0f", r.amount);
    const ImVec2 vs = ImGui::CalcTextSize(v);
    const float pw = ImMax(vs.x + 22.0f * s, 64.0f * s), ph = vs.y + 10.0f * s;
    const ImVec2 p0(b.x - 8.0f * s - pw, a.y + (h - ph) * 0.5f);
    dl->AddRectFilled(p0, ImVec2(p0.x + pw, p0.y + ph), IM_COL32(32, 12, 18, 240), 8.0f * s);
    dl->AddRect(p0, ImVec2(p0.x + pw, p0.y + ph), IM_COL32(110, 18, 26, 200), 8.0f * s, 0, 1.0f);
    dl->AddText(ImVec2(p0.x + (pw - vs.x) * 0.5f, p0.y + 5.0f * s), kText, v);
    const std::string nm = VEResName(r.id);
    TextAt(dl, ImVec2(a.x + chkW + ih + 14.0f * s, a.y + (h - ImGui::GetFontSize()) * 0.5f), kText, nm.c_str(), p0.x - 8.0f * s);
    if (cClick) return 2;
    if (rClick) return 1;
    return 0;
}

// En-tete de panneau : icone rouge + titre ; bouton a icone optionnel a droite.
static bool VEPaneTitle(const char* icon, const char* title, const char* sub, const char* actionIcon = nullptr) {
    using namespace ZukeBR;
    const float s = S();
    bool hit = false;
    ImGui::SetWindowFontScale(1.12f);
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kRed), "%s", icon);
    ImGui::SameLine(0.0f, 10.0f * s);
    ImGui::TextColored(ColText(), "%s", title);
    ImGui::SetWindowFontScale(1.0f);
    if (actionIcon) {
        const float bw = ImGui::GetFrameHeight() + 6.0f * s;
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - bw));
        hit = IconBtn(actionIcon);
    }
    if (sub && sub[0]) Note(sub);
    return hit;
}

// Cibles d'une edition : les cases cochees, sinon la ressource ouverte.
static void VETargets(std::vector<void*>& out) {
    out.clear();
    if (!ev_checked.empty()) { for (const ResRow& r : g_resRows) if (r.grp == 0 && ev_checked.count(r.id)) out.push_back(r.res); }
    else if (const ResRow* f = VEFindRow(ev_focus)) out.push_back(f->res);
}
static void VEApplyValue(double val) {
    if (ve_pend != 0) return;
    VETargets(ve_applyList);
    if (ve_applyList.empty()) return;
    ve_resVal = val;
    ve_pend = 3;                                   // execute par le tick du jeu (ecriture + verification)
}

// ── Colonne 1 : points disponibles ──
static void VEListPanel(const std::vector<int>& vis, float sc) {
    using namespace ZukeBR;
    BeginBox("##ev_list");
    if (VEPaneTitle(ICON_FA_LAYER_GROUP, TR(ev_avail), TR(ev_avail_sub), ICON_FA_ARROWS_ROTATE "###evref") && ve_pend == 0) ve_want = true;
    Search("###evsearch", ev_search, sizeof(ev_search), -1.0f, TR(ev_search_ph));
    {
        ImGui::SetWindowFontScale(0.88f);
        ImGui::TextColored(ColMuted(), "      %s", TR(ev_col_res));
        const float cw = ImGui::CalcTextSize(TR(ev_col_cur)).x + 18.0f * sc;
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - cw));
        ImGui::TextColored(ColMuted(), "%s", TR(ev_col_cur));
        ImGui::SetWindowFontScale(1.0f);
    }
    // La liste est le coeur de l'ecran : elle utilise toute la hauteur encore
    // disponible au lieu d'etre bloquee a une petite zone de 330 px.
    const float listH = ImMax(260.0f * sc, ImGui::GetContentRegionAvail().y - 44.0f * sc);
    BeginList("##ev_rows", ImVec2(0.0f, listH));
    {
        const float rh = 46.0f * sc;
        ImGuiListClipper clip;
        clip.Begin((int)vis.size());
        while (clip.Step())
            for (int n = clip.DisplayStart; n < clip.DisplayEnd; n++) {
                const ResRow& r = g_resRows[vis[n]];
                ImGui::PushID(r.id.c_str());
                const bool chk = ev_checked.count(r.id) != 0;
                const int hit = VEResRow(r, chk, r.id == ev_focus, rh);
                if (hit == 2) { if (chk) ev_checked.erase(r.id); else ev_checked.insert(r.id); }
                else if (hit == 1) ev_focus = r.id;
                ImGui::PopID();
            }
        if (vis.empty()) Note(TR(ev_none));
    }
    EndList();
    if (!ev_checked.empty()) {
        char b[48]; snprintf(b, sizeof(b), "%s %d", TR(it_selected), (int)ev_checked.size());
        Badge(b, true);
        ImGui::SameLine();
        char u[64]; snprintf(u, sizeof(u), "%s###evunchk", TR(bp_uncheck_all));
        if (Btn(u)) ev_checked.clear();
    }
    EndBox();
}

// ── Colonne 2 : edition du point ──
static void VEEditPanel(float sc) {
    using namespace ZukeBR;
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    BeginBox("##ev_edit");
    VEPaneTitle(ICON_FA_PEN_TO_SQUARE, TR(ev_edit_title), TR(ev_edit_sub));
    const ResRow* f = VEFindRow(ev_focus);
    if (!f) { Note(TR(ev_pick)); EndBox(); return; }
    if (ev_newFor != f->id) { ev_newFor = f->id; snprintf(ev_newBuf, sizeof(ev_newBuf), "%.0f", f->amount); }
    const bool busy = ve_pend != 0;

    // carte du point choisi
    BeginBox("##ev_sel", 1, 10.0f);
    {
        const float ic = 44.0f * sc;
        VEResIcon(ImGui::GetWindowDrawList(), f->id, ImGui::GetCursorScreenPos(), ic, false);
        ImGui::Dummy(ImVec2(ic, ic));
        ImGui::SameLine(0.0f, 12.0f * sc);
        ImGui::BeginGroup();
        ImGui::SetWindowFontScale(1.1f);
        const std::string nm = Ellipsize(VEResName(f->id).c_str(), ImGui::GetContentRegionAvail().x);
        ImGui::TextColored(ColText(), "%s", nm.c_str());
        ImGui::SetWindowFontScale(1.0f);
        const ResView* v = VEView(f->id);
        const std::string d = Ellipsize((v && !v->desc.empty()) ? v->desc.c_str() : f->id.c_str(), ImGui::GetContentRegionAvail().x, 0.88f);
        ImGui::SetWindowFontScale(0.88f);
        ImGui::TextColored(ColMuted(), "%s", d.c_str());
        ImGui::SetWindowFontScale(1.0f);
        ImGui::EndGroup();
    }
    EndBox();
    ImGui::Spacing();

    // actuel -> nouveau
    BeginBox("##ev_amt", 0, 10.0f);
    {
        Label(TR(ev_cur));
        char cv[32]; snprintf(cv, sizeof(cv), "%.0f", f->amount);
        ImGui::SetWindowFontScale(1.5f);
        const float vw = ImGui::CalcTextSize(cv).x;
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - vw));
        ImGui::TextColored(ColText(), "%s", cv);
        ImGui::SetWindowFontScale(1.0f);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kRedLight), ICON_FA_ARROW_RIGHT "  %s", TR(ev_new));
        QtyStepper("##evnew", ev_newBuf, sizeof(ev_newBuf), 0, (int)VE_MAX_AMOUNT, false);
    }
    EndBox();

    // +1 .. +10K (ajoute au nouveau montant)
    {
        static const char* const lbl[5] = { "+1###q1", "+10###q2", "+100###q3", "+1K###q4", "+10K###q5" };
        static const double add[5] = { 1.0, 10.0, 100.0, 1000.0, 10000.0 };
        const float qw = floorf((ImGui::GetContentRegionAvail().x - 4.0f * sp) / 5.0f);
        for (int i = 0; i < 5; i++) {
            if (i) ImGui::SameLine(0.0f, sp);
            if (Btn(lbl[i], ImVec2(qw, 0.0f))) {
                const double nv = ImMin(VE_MAX_AMOUNT, atof(ev_newBuf) + add[i]);
                snprintf(ev_newBuf, sizeof(ev_newBuf), "%.0f", nv);
            }
        }
    }
    ImGui::Spacing();

    std::vector<void*> tg;
    VETargets(tg);
    const int nt = (int)tg.size();
    char b1[96]; snprintf(b1, sizeof(b1), ICON_FA_CHECK "  %s###evset", TR(ev_set));
    if (Btn(b1, ImVec2(-1.0f, 46.0f * sc), BTN_PRIMARY, !busy && nt > 0)) VEApplyValue(ImClamp(atof(ev_newBuf), 0.0, VE_MAX_AMOUNT));
    // Les deux actions secondaires restent ensemble sous Apply : on retrouve
    // la lecture simple "Apply / Max / Reset" de la maquette.
    const float half = (ImGui::GetContentRegionAvail().x - sp) * 0.5f;
    char b2[96]; snprintf(b2, sizeof(b2), ICON_FA_ARROW_UP "  %s###evmax", TR(ev_max));
    if (Btn(b2, ImVec2(half, 0.0f), BTN_SECONDARY, !busy && nt > 0)) {
        snprintf(ev_newBuf, sizeof(ev_newBuf), "%.0f", VE_MAX_AMOUNT);
        VEApplyValue(VE_MAX_AMOUNT);
    }
    ImGui::SameLine(0.0f, sp);
    const bool armed = (ImGui::GetTime() - ev_resetArm) < 3.0;   // 2e appui = confirmation
    char b3[96]; snprintf(b3, sizeof(b3), ICON_FA_ROTATE_LEFT "  %s###evreset", armed ? TR(ev_confirm) : TR(ev_reset));
    if (Btn(b3, ImVec2(-1.0f, 0.0f), armed ? BTN_DANGER : BTN_SECONDARY, !busy && nt > 0)) {
        if (armed) { ev_resetArm = -10.0; snprintf(ev_newBuf, sizeof(ev_newBuf), "0"); VEApplyValue(0.0); }
        else ev_resetArm = ImGui::GetTime();
    }
    if (nt > 1) { char ap[64]; snprintf(ap, sizeof(ap), TR(ev_applies), nt); Note(ap); }
    if (busy) ImGui::TextColored(ColWarn(), "%s", TR(bp_processing));
    EndBox();
}

// Ligne d'information : icone + libelle ........ valeur (alignee a droite).
static void VEInfoRow(const char* icon, const char* label, const char* value) {
    using namespace ZukeBR;
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ColMuted(), "%s  %s", icon, label);
    const std::string v = Ellipsize(value, ImGui::GetContentRegionAvail().x * 0.6f);
    const float vw = ImGui::CalcTextSize(v.c_str()).x;
    ImGui::SameLine(ImMax(ImGui::GetCursorPosX() + 8.0f, ImGui::GetContentRegionMax().x - vw));
    ImGui::TextColored(ColText(), "%s", v.c_str());
}

// ── Colonne 3 : informations ──
static void VEInfoPanel(float sc) {
    using namespace ZukeBR;
    BeginBox("##ev_info");
    VEPaneTitle(ICON_FA_CIRCLE_INFO, TR(ev_info), TR(ev_info_sub));
    const ResRow* f = VEFindRow(ev_focus);
    if (!f) { Note(TR(ev_pick)); EndBox(); return; }
    const int cat = VECategory(f->id);
    // grande vignette : fond rouge sombre + icone du jeu au centre
    {
        const float W = ImGui::GetContentRegionAvail().x;
        const float H = ImMin(150.0f * sc, W * 0.62f);
        const ImVec2 a = ImGui::GetCursorScreenPos();
        ImGui::Dummy(ImVec2(W, H));
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 b(a.x + W, a.y + H);
        dl->AddRectFilledMultiColor(a, b, IM_COL32(70, 8, 14, 245), IM_COL32(28, 6, 10, 245), IM_COL32(18, 5, 8, 245), IM_COL32(60, 8, 12, 245));
        dl->AddRect(a, b, kRedLight, 0.0f, 0, 1.4f);     // degrade = coins droits : bordure assortie
        const float ic = H * 0.62f;
        const ImVec2 c((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
        dl->AddCircleFilled(c, ic * 0.62f, IM_COL32(255, 20, 35, 40), 40);
        VEResIcon(dl, f->id, ImVec2(c.x - ic * 0.5f, c.y - ic * 0.5f), ic, true);
    }
    ImGui::SetWindowFontScale(1.25f);
    const std::string nm = Ellipsize(VEResName(f->id).c_str(), ImGui::GetContentRegionAvail().x);
    ImGui::TextColored(ColText(), "%s", nm.c_str());
    ImGui::SetWindowFontScale(1.0f);
    Badge(VECatName(cat), true);
    const ResView* v = VEView(f->id);
    if (v && !v->desc.empty()) { ImGui::Spacing(); Note(v->desc.c_str()); }
    RowSeparator();
    char cv[32]; snprintf(cv, sizeof(cv), "%.0f", f->amount);
    char mx[32]; snprintf(mx, sizeof(mx), "%.0f", VE_MAX_AMOUNT);
    VEInfoRow(ICON_FA_TAG,     TR(ev_type),     VECatName(cat));
    VEInfoRow(ICON_FA_HASHTAG, TR(ev_id),       f->id.c_str());
    VEInfoRow(ICON_FA_COINS,   TR(ev_cur),      cv);
    VEInfoRow(ICON_FA_INFINITY, TR(ev_max),     mx);
    VEInfoRow(ICON_FA_SERVER,  TR(ev_server),   TR(ev_server_val));
    ImGui::Spacing();
    Note(TR(ev_note));
    EndBox();
}

void DrawEventPoints() {
    using namespace ZukeBR;
    ImGui::PushID("ldoe_evpts");
    if (!ve_init) { ve_init = true; ve_want = true; }
    if (ve_statusSeq != ve_statusSeen) {
        ve_statusSeen = ve_statusSeq;
        if (ve_statusId != nullptr) ShowToast(ve_statusId, ve_statusId == TR(ve_done));
    }
    if (g_resReady) {
        std::lock_guard<std::mutex> lk(ve_resMtx);
        g_resRows = g_resBack; g_resViews = g_resViewsBack; g_resReady = false;
    }
    const float sc = g_MenuScale;
    const float sp = ImGui::GetStyle().ItemSpacing.x;

    // Ressources du joueur par categorie (+ ouverte / cochees qui n'existent plus -> oubliees).
    std::vector<int> byCat[3];
    std::unordered_set<std::string> live;
    for (int i = 0; i < (int)g_resRows.size(); i++) {
        const ResRow& r = g_resRows[i];
        if (r.grp != 0) continue;                                   // ressources joueur uniquement
        byCat[VECategory(r.id)].push_back(i);
        live.insert(r.id);
    }
    if (!g_resRows.empty()) {
        if (!ev_focus.empty() && !live.count(ev_focus)) ev_focus.clear();
        for (auto it = ev_checked.begin(); it != ev_checked.end(); ) { if (!live.count(*it)) it = ev_checked.erase(it); else ++it; }
    }

    // Cartes de categorie : les valeurs affichent le total reel de chaque
    // famille (et non le nombre technique de lignes), comme "Event points
    // (677)" dans la maquette.
    double catTotal[3] = { 0.0, 0.0, 0.0 };
    for (int c = 0; c < 3; ++c)
        for (int i : byCat[c]) catTotal[c] += g_resRows[i].amount;
    {
        const float W = ImGui::GetContentRegionAvail().x;
        const float cw = floorf((W - 2.0f * sp) / 3.0f), ch = 64.0f * sc;
        const char* subs[3]  = { TR(ev_cat_player_sub), TR(ev_cat_event_sub), TR(ev_cat_rep_sub) };
        const char* icons[3] = { ICON_FA_USER, ICON_FA_TROPHY, ICON_FA_STAR };
        for (int c = 0; c < 3; c++) {
            if (c) ImGui::SameLine(0.0f, sp);
            char t[96]; snprintf(t, sizeof(t), "%s (%.0f)", VECatName(c), catTotal[c]);
            char id[16]; snprintf(id, sizeof(id), "##evcat%d", c);
            if (ModeCard(id, icons[c], t, subs[c], ImVec2(c == 2 ? W - 2.0f * cw - 2.0f * sp : cw, ch), ev_cat == c) && ev_cat != c) {
                ev_cat = c; ev_checked.clear(); ev_focus.clear();   // le 1er point de la categorie s'ouvre
            }
        }
    }
    ImGui::Spacing();

    // Lignes visibles : categorie + recherche (id OU nom du jeu)
    std::vector<int> vis;
    for (int i : byCat[ev_cat]) {
        const ResRow& r = g_resRows[i];
        if (ev_search[0] && !VEContainsCI(r.id, ev_search) && !VEContainsCI(VEResName(r.id), ev_search)) continue;
        vis.push_back(i);
    }
    if (ev_focus.empty() && !vis.empty()) ev_focus = g_resRows[vis[0]].id;   // premier point ouvert d'office

    // Deux panneaux complementaires : catalogue large a gauche et edition
    // complete a droite. L'ancienne troisieme colonne comprimait la liste et
    // rendait les montants difficiles a lire sur tablette/téléphone.
    {
        const float W = ImGui::GetContentRegionAvail().x;
        const bool wide = W >= 760.0f * sc;
        const float w1 = wide ? floorf((W - sp) * 0.58f) : W;
        const float w2 = wide ? W - w1 - sp : W;
        BeginColumn(w1); VEListPanel(vis, sc); EndColumn();
        if (wide) ImGui::SameLine(0.0f, sp);
        BeginColumn(w2); VEEditPanel(sc); EndColumn();
    }
    ImGui::PopID();
}
