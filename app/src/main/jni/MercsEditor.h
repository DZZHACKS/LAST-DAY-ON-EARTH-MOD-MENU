#pragma once
// =====================================================================
//  MercsEditor.h — page "Mercenaires" du Game Manager (ZUKE BR).
//
//  Tout est lu A PARTIR DU JOUEUR (avant : scan du tas, avec des doublons
//  et des objets perimes) :
//    Player.<NewMercenaries>         -> Mercenaries (client) : GetMercenary,
//        GetMercenaryToken, GetMercenaryContractById, get_Transports,
//        CheckMercenaryLevelUpAvailable
//    Player.<BattlerModelController> -> _battlerMissionCollection (BattlerModel) :
//        Get(missionId), get_LastStartedMission, GetTimerInfo
//  Les ids viennent des descriptions statiques du jeu : 13 mercenaires,
//  13 contrats, 5 jetons, 3 vehicules, 120 missions (3 chapitres x 40).
//  Les reponses "Either" du jeu sont deballees (Right<_, T>.AsRight).
//
//  Actions :
//    SERVEUR (MercenariesSender, comme les boutons du jeu ; le serveur
//    verifie et refuse si les conditions ne sont pas remplies) :
//      appliquer des jetons, utiliser un contrat, ameliorer un vehicule,
//      recuperer les recompenses regulieres, terminer la mission en cours.
//    LOCAL (ecriture memoire ; le serveur peut annuler a la resync) :
//      grade / XP d'un mercenaire, nombre de jetons, grade d'un vehicule.
//  Lecture et actions sur le THREAD DU JEU (MercsGameTick, page visible =
//  g_ActiveCtrl == CTRL_MERCS). Le rendu ne lit qu'un snapshot.
//  Inclure APRES ExpeditionEditor.h (EXReadProp* / EXWriteProp*),
//  ValueEditor.h (VESetResource), ItemIcons.h, Brand/ZukeBRItems.h ;
//  AVANT Brand/ZukeBRMenu.h.
// =====================================================================

#include <vector>
#include <string>
#include <mutex>
#include <atomic>
#include <unordered_map>
#include <cstring>

static const char* MX_USR  = "Assets.Core.Models.Users";
static const char* MX_NMC  = "Assets.Core.Models.NewMercenaries";
static const char* MX_NSMD = "Models.Model.Mercenaries.Mercenary.Description";
static const char* MX_NSCD = "Models.Model.Mercenaries.MercenaryContract";
static const char* MX_NSTD = "Models.Model.Mercenaries.Token";
static const char* MX_NSVD = "Models.Model.Battler.Transport";
static const char* MX_NSMS = "Models.Model.Battler.Missions";

// Noms des descriptions statiques (champs "public static" du dump).
static const char* const MX_MERCS[] = { "MacheteMan", "DeagleMan", "CrossbowWoman", "DeagleAndShieldMan", "BoltActionRifleMan",
                                        "ScarTurretMan", "GolfclubWoman", "NailgunMan", "SawbladeMan", "BattleAxeMan",
                                        "MpFiveWoman", "MinigunWoman", "DroneMasterWoman" };
static const char* const MX_TOKENS[] = { "Universal", "DaredevilToken", "ScienceToken", "ToughToken", "AgilityToken" };
static const char* const MX_VANS[]   = { "StartMinivan", "Truck", "Bus" };
enum { MX_NMERC = 13, MX_NTOK = 5, MX_NVAN = 3, MX_NCHAP = 3, MX_PERCHAP = 40 };
enum { MX_FR_UNIVERSAL = 0, MX_FR_DAREDEVIL, MX_FR_SCIENCE, MX_FR_TOUGH, MX_FR_AGILITY, MX_NFR };

struct MxMerc {
    std::string id, contractId, name;
    bool owned = false, canLevel = false;
    int grade = 0, maxGrade = 0, level = 0, maxLevel = 0;
    long long xp = 0, contracts = 0;
    unsigned fr = 0;            // bit i = faction i
};
struct MxToken { std::string id; int kind = 0; long long amount = 0; int xpEach = 0; unsigned fr = 0; };
struct MxSlot  { std::string merc; int type = 0, buff = 0; };
struct MxVan   { std::string id; int kind = 0; bool owned = false, current = false; int grade = 0, maxGrade = 0; float gs = 0.0f; std::vector<MxSlot> slots; };
struct MxMission { std::string id; int chap = 0, num = 0; bool done = false, claimed = false; };
struct MxSnap {
    bool player = false;
    std::vector<MxMerc> mercs;
    std::vector<MxToken> tokens;
    std::vector<MxVan> vans;
    std::vector<MxMission> missions;
    std::string lastMission;
    bool timerReady = false;
    double timerLeft = -1.0;
};

static std::mutex        mx_mtx;
static MxSnap            g_mx, g_mxBack;
static std::atomic<bool> g_mxReady{ false };
static bool              mx_init = false;
static std::atomic<bool> mx_want{ false };

// Demande rendu -> jeu (une a la fois). Cible designee par son ID (relue dans
// le jeu : jamais un pointeur perime).
enum { MXQ_NONE = 0, MXQ_APPLY_TOKENS, MXQ_USE_CONTRACT, MXQ_UPGRADE_VAN, MXQ_CLAIM_REGULAR, MXQ_COMPLETE_MISSION,
       MXQ_SET_GRADE, MXQ_SET_XP_MAX, MXQ_SET_TOKENS, MXQ_SET_VAN_GRADE };
struct MxReq { int kind = MXQ_NONE; std::string a, b; long long n = 0; };
static std::mutex        mx_reqMtx;
static MxReq             mx_req;
static std::atomic<bool> mx_hasReq{ false };
static std::atomic<bool> mx_working{ false };
static const char*       mx_statusId = nullptr;
static bool              mx_statusOk = false;
static std::atomic<int>  mx_statusSeq{ 0 };
static int               mx_statusSeen = 0;

// ─────────────────────────────────────────────────────────────────────
//  Thread du jeu
// ─────────────────────────────────────────────────────────────────────
static inline bool MxPtr(void* p) { return p && (uintptr_t)p > 0x10000 && ((uintptr_t)p & 0x7) == 0; }
static const char* MxClassName(void* o) {
    if (!MxPtr(o)) return "";
    void* k = *(void**)o;
    if (!MxPtr(k)) return "";
    const char* n = *(const char**)((char*)k + 0x10);
    return n ? n : "";
}

// Offset d'un champ par la classe REELLE de l'objet (parents compris), en cache.
static size_t MxOff(void* obj, const char* name) {
    if (!MxPtr(obj)) return (size_t)-1;
    static std::unordered_map<std::string, size_t> cache;
    char key[192];
    snprintf(key, sizeof(key), "%p|%s", *(void**)obj, name);
    auto it = cache.find(key);
    if (it != cache.end()) return it->second;
    const size_t o = Il2CppGetFieldOffsetFromObject(obj, name);
    cache[key] = o;
    return o;
}
static void* MxObj(void* obj, const char* name) {
    const size_t o = MxOff(obj, name);
    if (o == (size_t)-1 || o < 0x10 || o > 0x1000) return nullptr;
    void* v = *(void**)((char*)obj + o);
    return MxPtr(v) ? v : nullptr;
}
template <class T> static T MxVal(void* obj, const char* name, T def) {
    const size_t o = MxOff(obj, name);
    if (o == (size_t)-1 || o < 0x10 || o > 0x1000) return def;
    return *(T*)((char*)obj + o);
}

// Getter 0 argument via runtime_invoke (exception = pas de crash), valeur deboxee.
static void* MxCall(void* obj, const char* m, bool* ok) {
    *ok = false;
    if (!MxPtr(obj)) return nullptr;
    return Il2CppInvokeSafeRet(obj, m, 0, nullptr, ok);
}
static bool MxBool(void* obj, const char* m) {
    bool ok = false; void* r = MxCall(obj, m, &ok);
    return ok && MxPtr(r) && *(bool*)((char*)r + 0x10);
}
static long long MxLong(void* obj, const char* m) {
    bool ok = false; void* r = MxCall(obj, m, &ok);
    return (ok && MxPtr(r)) ? *(long long*)((char*)r + 0x10) : 0;
}
static int MxInt(void* obj, const char* m) {
    bool ok = false; void* r = MxCall(obj, m, &ok);
    return (ok && MxPtr(r)) ? *(int*)((char*)r + 0x10) : 0;
}
static float MxFloat(void* obj, const char* m) {
    bool ok = false; void* r = MxCall(obj, m, &ok);
    return (ok && MxPtr(r)) ? *(float*)((char*)r + 0x10) : 0.0f;
}

// Either<IValue, T> du jeu -> T si "Right", sinon nullptr (erreur / absent).
static void* MxRight(void* either) {
    if (strncmp(MxClassName(either), "Right", 5) != 0) return nullptr;
    return MxObj(either, "<AsRight>k__BackingField");
}
static void* MxGetBy(void* obj, const char* method, const std::string& id) {
    if (!MxPtr(obj) || id.empty()) return nullptr;
    void* p[1] = { (void*)Il2CppString::Create(id.c_str()) };
    bool ok = false;
    void* e = Il2CppInvokeSafeRet(obj, method, 1, p, &ok);
    return ok ? MxRight(e) : nullptr;
}

// Id d'une description statique ("MacheteMan" -> son Id serveur).
static std::string MxStaticId(const char* ns, const char* cls, const char* field) {
    const char* img = Il2CppFindImageOfClass(ns, cls);
    if (!img) return "";
    void* d = nullptr;
    Il2CppGetStaticFieldValue(img, ns, cls, field, &d);
    if (!MxPtr(d)) return "";
    return IcnReadStr(Il2CppCallPtrGetter(d, "get_Id"));
}
static void* MxStaticObj(const char* ns, const char* cls, const char* field) {
    const char* img = Il2CppFindImageOfClass(ns, cls);
    if (!img) return nullptr;
    void* d = nullptr;
    Il2CppGetStaticFieldValue(img, ns, cls, field, &d);
    return MxPtr(d) ? d : nullptr;
}

// IEnumerable<Fraction> (tableau ou List) -> masque de bits.
static unsigned MxFractions(void* en) {
    if (!MxPtr(en)) return 0;
    const char* cn = MxClassName(en);
    void* arr = nullptr; int n = 0;
    if (strstr(cn, "[]")) { arr = en; n = *(int*)((char*)en + 0x18); }
    else if (strncmp(cn, "List", 4) == 0) { arr = MxObj(en, "_items"); n = MxVal<int>(en, "_size", 0); }
    if (!MxPtr(arr) || n < 0 || n > 16) return 0;
    const int len = *(int*)((char*)arr + 0x18);
    if (n > len) n = len;
    unsigned m = 0;
    for (int i = 0; i < n; i++) {
        const int f = *(int*)((char*)arr + 0x20 + i * 4);
        if (f >= 0 && f < MX_NFR) m |= 1u << f;
    }
    return m;
}
static int MxArrLen(void* arr) {
    if (!MxPtr(arr)) return 0;
    const int n = *(int*)((char*)arr + 0x18);
    return (n > 0 && n < 1000) ? n : 0;
}
static std::string MxStrProp(void* prop) { return MxPtr(prop) ? IcnReadStr(MxObj(prop, "_value")) : std::string(); }
// BoolProperty._value ; champ introuvable -> def (on n'affiche pas "verrouille" a tort).
static bool MxPropBool(void* prop, bool def) {
    const size_t o = MxOff(prop, "_value");
    if (o == (size_t)-1 || o < 0x10 || o > 0x100) return def;
    return *(bool*)((char*)prop + o);
}

// Ids des descriptions (lus une fois, quand le jeu les a initialisees).
struct MxIds {
    bool ok = false;
    std::string merc[MX_NMERC], contract[MX_NMERC], token[MX_NTOK], van[MX_NVAN];
    void* mercDesc[MX_NMERC] = {};
    std::vector<MxMission> missions;
};
static MxIds g_mxIds;
static void MxLoadIds() {
    if (g_mxIds.ok) return;                                  // sinon : nouvel essai au prochain MxBuild (~3 s)
    MxIds ids;
    int found = 0;
    for (int i = 0; i < MX_NMERC; i++) {
        ids.mercDesc[i] = MxStaticObj(MX_NSMD, "MercenaryDescription", MX_MERCS[i]);
        ids.merc[i] = ids.mercDesc[i] ? IcnReadStr(Il2CppCallPtrGetter(ids.mercDesc[i], "get_Id")) : std::string();
        const std::string cf = std::string(MX_MERCS[i]) + "Contract";
        ids.contract[i] = MxStaticId(MX_NSCD, "MercenaryContractDescription", cf.c_str());
        if (!ids.merc[i].empty()) found++;
    }
    for (int i = 0; i < MX_NTOK; i++) ids.token[i] = MxStaticId(MX_NSTD, "MercenaryTokenDescription", MX_TOKENS[i]);
    for (int i = 0; i < MX_NVAN; i++) ids.van[i] = MxStaticId(MX_NSVD, "BattlerTransportDescription", MX_VANS[i]);
    for (int c = 1; c <= MX_NCHAP; c++)
        for (int n = 1; n <= MX_PERCHAP; n++) {
            char f[24]; snprintf(f, sizeof(f), "Mission_%d_%d", c, n);
            MxMission m; m.chap = c; m.num = n;
            m.id = MxStaticId(MX_NSMS, "BattlerMissionDescription", f);
            if (!m.id.empty()) ids.missions.push_back(m);
        }
    if (found == 0) return;
    ids.ok = true;
    g_mxIds = ids;
}

// Joueur : en cache (re-verifie), sinon recherche dans le tas — au plus une
// fois toutes les 2 s (la page relit toutes les ~3 s).
static void* g_mxPlayer = nullptr;
static void* MxPlayer() {
    if (g_mxPlayer && strcmp(MxClassName(g_mxPlayer), "Player") == 0 && MxObj(g_mxPlayer, "<NewMercenaries>k__BackingField"))
        return g_mxPlayer;
    g_mxPlayer = nullptr;
    static long long s_last = -100000;
    const long long now = CamNowMs();
    if (now - s_last < 2000) return nullptr;
    s_last = now;
    const char* img = Il2CppFindImageOfClass(MX_USR, "Player");
    if (!img) img = "Client.dll";
    for (void* p : Il2CppFindObjects(img, MX_USR, "Player"))
        if (strcmp(MxClassName(p), "Player") == 0 && MxObj(p, "<NewMercenaries>k__BackingField")) { g_mxPlayer = p; break; }
    return g_mxPlayer;
}

static void MxBuild() {
    MxSnap s;
    MxLoadIds();
    void* pl = MxPlayer();
    void* mc = pl ? MxObj(pl, "<NewMercenaries>k__BackingField") : nullptr;
    if (mc && g_mxIds.ok) {
        s.player = true;
        // Mercenaires
        for (int i = 0; i < MX_NMERC; i++) {
            MxMerc r;
            r.id = g_mxIds.merc[i];
            r.contractId = g_mxIds.contract[i];
            r.name = MX_MERCS[i];
            void* d = g_mxIds.mercDesc[i];
            r.maxGrade = MxArrLen(MxObj(d, "<Grades>k__BackingField"));
            r.fr = MxFractions(MxObj(d, "<Fractions>k__BackingField"));
            void* m = MxGetBy(mc, "GetMercenary", r.id);
            if (m) {
                r.owned = MxPropBool(MxObj(m, "_existFlag"), true);
                r.grade = EXReadPropInt(MxObj(m, "<Grade>k__BackingField"));
                void* xr = MxObj(m, "<ExperienceResource>k__BackingField");
                if (xr) {
                    r.xp = MxLong(xr, "get_Amount");
                    r.level = MxInt(xr, "get_CurrentLevel");
                    r.maxLevel = MxInt(xr, "get_MaximumLevel");
                }
                if (r.owned) {
                    void* p[1] = { (void*)Il2CppString::Create(r.id.c_str()) };
                    bool ok = false;
                    void* b = Il2CppInvokeSafeRet(mc, "CheckMercenaryLevelUpAvailable", 1, p, &ok);
                    r.canLevel = ok && MxPtr(b) && *(bool*)((char*)b + 0x10);
                }
            }
            void* ct = MxGetBy(mc, "GetMercenaryContractById", r.contractId);
            if (ct) r.contracts = EXReadPropLong(MxObj(ct, "_amount"));
            s.mercs.push_back(r);
        }
        // Jetons
        for (int i = 0; i < MX_NTOK; i++) {
            MxToken t;
            t.id = g_mxIds.token[i];
            t.kind = i;
            void* tk = MxGetBy(mc, "GetMercenaryToken", t.id);
            if (tk) {
                t.amount = EXReadPropLong(MxObj(tk, "_amount"));
                void* d = MxObj(tk, "<Description>k__BackingField");
                t.fr = MxFractions(MxObj(d, "<Fractions>k__BackingField"));
                t.xpEach = MxVal<int>(d, "<ExperienceAmount>k__BackingField", 0);
            }
            if (!t.id.empty()) s.tokens.push_back(t);
        }
        // Vehicules (van)
        bool okc = false;
        void* coll = MxCall(mc, "get_Transports", &okc);
        const std::string cur = MxStrProp(MxObj(coll, "_current"));
        for (int i = 0; i < MX_NVAN; i++) {
            MxVan v;
            v.id = g_mxIds.van[i];
            v.kind = i;
            v.current = !cur.empty() && cur == v.id;
            void* t = okc ? MxGetBy(coll, "Get", v.id) : nullptr;
            if (t) {
                v.owned = MxPropBool(MxObj(t, "_existFlag"), true);
                v.grade = EXReadPropInt(MxObj(t, "<Grade>k__BackingField"));
                v.maxGrade = MxArrLen(MxObj(MxObj(t, "<Description>k__BackingField"), "<Grades>k__BackingField"));
                v.gs = MxFloat(t, "get_GearScore");
                void* dict = MxObj(t, "_slots");                     // Dictionary<string, IBattlerTransportSlot>
                void* entries = dict ? *(void**)((char*)dict + 0x18) : nullptr;
                int cnt = dict ? *(int*)((char*)dict + 0x20) : 0;
                if (MxPtr(entries) && cnt > 0 && cnt < 32) {
                    for (int k = 0; k < cnt; k++) {
                        char* e = (char*)entries + 0x20 + (size_t)k * 0x18;
                        if (*(int*)e < 0) continue;
                        void* sl = *(void**)(e + 0x10);
                        if (!MxPtr(sl)) continue;
                        MxSlot so;
                        so.merc = IcnReadStr(Il2CppCallPtrGetter(sl, "get_MercenaryId"));
                        void* sd = MxObj(sl, "<Description>k__BackingField");
                        so.type = MxVal<int>(sd, "<Type>k__BackingField", 0);
                        so.buff = MxVal<int>(sd, "<Buff>k__BackingField", 0);
                        v.slots.push_back(so);
                    }
                }
            }
            if (!v.id.empty()) s.vans.push_back(v);
        }
        // Missions
        void* bc = MxObj(pl, "<BattlerModelController>k__BackingField");
        void* bm = bc ? MxObj(bc, "_battlerMissionCollection") : nullptr;
        if (bm) {
            s.lastMission = IcnReadStr(Il2CppCallPtrGetter(bm, "get_LastStartedMission"));
            bool ok = false;
            void* ti = MxCall(bm, "GetTimerInfo", &ok);                 // ValueTuple<bool, double> boxe
            if (ok && MxPtr(ti)) { s.timerReady = *(bool*)((char*)ti + 0x10); s.timerLeft = *(double*)((char*)ti + 0x18); }
            for (const MxMission& d : g_mxIds.missions) {
                MxMission m = d;
                void* ms = MxGetBy(bm, "Get", m.id);
                if (ms) { m.done = MxBool(ms, "get_IsOnceCompleted"); m.claimed = MxBool(ms, "get_IsRewardClaimed"); }
                s.missions.push_back(m);
            }
        }
    }
    std::lock_guard<std::mutex> lk(mx_mtx);
    g_mxBack = s;
    g_mxReady = true;
}

// ── Actions ──
static void* MxSenderMethod(const char* name, char** args, int argc) {
    static std::unordered_map<std::string, void*> cache;
    auto it = cache.find(name);
    if (it != cache.end()) return it->second;
    const char* img = Il2CppFindImageOfClass(MX_NMC, "MercenariesSender");
    void* mi = img ? Il2CppGetMethodTyped(img, MX_NMC, "MercenariesSender", name, args, argc) : nullptr;
    cache[name] = mi;
    return mi;
}
// Appel statique MercenariesSender.<name>(player, ...) : la requete part au
// serveur (reponse asynchrone). ok = l'appel n'a pas leve d'exception.
static bool MxSend(const char* name, char** types, int argc, void** params) {
    void* mi = MxSenderMethod(name, types, argc);
    if (!mi) return false;
    bool ok = false;
    Il2CppInvokeSafeMi(nullptr, mi, params, &ok);
    return ok;
}

#define MX_STATUS(id, ok) do { mx_statusId = (id); mx_statusOk = (ok); mx_statusSeq++; } while (0)

static void MxApply(const MxReq& q) {
    void* pl = MxPlayer();
    void* mc = pl ? MxObj(pl, "<NewMercenaries>k__BackingField") : nullptr;
    if (!mc) { MX_STATUS(TR(mx_fail), false); return; }
    static char tPl[] = "Assets.Core.Models.Users.Player", tStr[] = "System.String", tInt[] = "System.Int32";
    bool ok = false, server = true;
    switch (q.kind) {
        case MXQ_APPLY_TOKENS: {
            char* ty[4] = { tPl, tStr, tInt, tStr };
            int n = (int)q.n;
            void* p[4] = { pl, (void*)Il2CppString::Create(q.a.c_str()), &n, (void*)Il2CppString::Create(q.b.c_str()) };
            ok = MxSend("ApplyTokens", ty, 4, p);
            break;
        }
        case MXQ_USE_CONTRACT: {
            char* ty[2] = { tPl, tStr };
            void* p[2] = { pl, (void*)Il2CppString::Create(q.a.c_str()) };
            ok = MxSend("UseContract", ty, 2, p);
            break;
        }
        case MXQ_UPGRADE_VAN: {
            char* ty[2] = { tPl, tStr };
            void* p[2] = { pl, (void*)Il2CppString::Create(q.a.c_str()) };
            ok = MxSend("UpgradeTransport", ty, 2, p);
            break;
        }
        case MXQ_CLAIM_REGULAR: {
            char* ty[1] = { tPl };
            void* p[1] = { pl };
            ok = MxSend("ClaimRegularRewards", ty, 1, p);
            break;
        }
        case MXQ_COMPLETE_MISSION: {
            char* ty[2] = { tPl, tStr };
            void* p[2] = { pl, (void*)Il2CppString::Create(q.a.c_str()) };
            ok = MxSend("CompleteBattlerMission", ty, 2, p);
            break;
        }
        case MXQ_SET_GRADE:                                       // LOCAL
        case MXQ_SET_XP_MAX: {
            server = false;
            void* m = MxGetBy(mc, "GetMercenary", q.a);
            if (m && q.kind == MXQ_SET_GRADE) ok = EXWritePropInt(MxObj(m, "<Grade>k__BackingField"), (int)q.n);
            if (m && q.kind == MXQ_SET_XP_MAX) ok = VESetResource(MxObj(m, "<ExperienceResource>k__BackingField"), 1e9, nullptr);
            break;
        }
        case MXQ_SET_TOKENS: {                                    // LOCAL
            server = false;
            void* tk = MxGetBy(mc, "GetMercenaryToken", q.a);
            ok = tk && EXWritePropLong(MxObj(tk, "_amount"), q.n);
            break;
        }
        case MXQ_SET_VAN_GRADE: {                                 // LOCAL
            server = false;
            bool okc = false;
            void* coll = MxCall(mc, "get_Transports", &okc);
            void* t = okc ? MxGetBy(coll, "Get", q.a) : nullptr;
            ok = t && EXWritePropInt(MxObj(t, "<Grade>k__BackingField"), (int)q.n);
            break;
        }
        default: break;
    }
    if (!ok)          MX_STATUS(TR(mx_fail), false);
    else if (server)  MX_STATUS(TR(mx_sent), true);
    else              MX_STATUS(TR(mx_local_done), true);
}

void MercsGameTick() {
    if (!mx_init) return;
    static int s_poll = 0, s_after = 0;
    if (mx_hasReq.load()) {
        MxReq q;
        { std::lock_guard<std::mutex> lk(mx_reqMtx); q = mx_req; mx_hasReq = false; }
        mx_working = true;
        MxApply(q);
        mx_working = false;
        mx_want = true;
        s_after = 120;                                            // reponse du serveur : relire dans ~2 s
    }
    if (s_after > 0 && --s_after == 0) mx_want = true;
    if (mx_want.exchange(false) || (++s_poll % 180) == 0) MxBuild();   // ~3 s
}

// ─────────────────────────────────────────────────────────────────────
//  UI (thread de rendu, snapshot uniquement)
// ─────────────────────────────────────────────────────────────────────
enum { MX_TAB_MERCS = 0, MX_TAB_VAN, MX_TAB_MISSIONS, MX_TAB_TOKENS };
static int  mx_tab = MX_TAB_MERCS;
static int  mx_selMerc = 0, mx_selVan = 0, mx_selToken = -1;
static char mx_qty[12] = "1";

static bool MxBusy() { return mx_hasReq.load() || mx_working.load(); }
static void MxRequest(int kind, const std::string& a, const std::string& b = std::string(), long long n = 0) {
    if (MxBusy()) return;
    std::lock_guard<std::mutex> lk(mx_reqMtx);
    mx_req.kind = kind; mx_req.a = a; mx_req.b = b; mx_req.n = n;
    mx_hasReq = true;
}

// "BoltActionRifleMan" -> "Bolt Action Rifle Man"
static std::string MxPretty(const char* s) {
    std::string o;
    for (const char* p = s; *p; p++) {
        if (*p == '_') { o += ' '; continue; }
        if (p != s && *p >= 'A' && *p <= 'Z' && p[-1] >= 'a' && p[-1] <= 'z') o += ' ';
        o += *p;
    }
    return o;
}
static const char* MxFrIcon(int f) {
    switch (f) {
        case MX_FR_DAREDEVIL: return ICON_FA_SKULL;
        case MX_FR_SCIENCE:   return ICON_FA_FLASK;
        case MX_FR_TOUGH:     return ICON_FA_SHIELD_HALVED;
        case MX_FR_AGILITY:   return ICON_FA_PERSON_RUNNING;
        default:              return ICON_FA_STAR;
    }
}
static const char* MxFrName(int f) {
    switch (f) {
        case MX_FR_DAREDEVIL: return TR(mx_fr_daredevil);
        case MX_FR_SCIENCE:   return TR(mx_fr_science);
        case MX_FR_TOUGH:     return TR(mx_fr_tough);
        case MX_FR_AGILITY:   return TR(mx_fr_agility);
        default:              return TR(mx_fr_universal);
    }
}
static ImU32 MxFrColor(int f) {
    switch (f) {
        case MX_FR_DAREDEVIL: return IM_COL32(255, 92, 70, 255);
        case MX_FR_SCIENCE:   return IM_COL32(80, 200, 255, 255);
        case MX_FR_TOUGH:     return IM_COL32(255, 176, 60, 255);
        case MX_FR_AGILITY:   return IM_COL32(110, 230, 120, 255);
        default:              return IM_COL32(240, 220, 120, 255);
    }
}
static int MxFirstFr(unsigned m) { for (int i = 1; i < MX_NFR; i++) if (m & (1u << i)) return i; return MX_FR_UNIVERSAL; }
static std::string MxFrList(unsigned m) {
    std::string o;
    for (int i = 0; i < MX_NFR; i++) if (m & (1u << i)) { if (!o.empty()) o += " · "; o += MxFrName(i); }
    return o.empty() ? std::string(TR(mx_fr_universal)) : o;
}
static const char* MxTokenName(int kind) { return kind == 0 ? TR(mx_tok_universal) : MxFrName(kind); }
static const char* MxVanName(int k) { return k == 0 ? TR(mx_van_minivan) : (k == 1 ? TR(mx_van_truck) : TR(mx_van_bus)); }
static const char* MxVanIcon(int k) { return k == 0 ? ICON_FA_VAN_SHUTTLE : (k == 1 ? ICON_FA_TRUCK : ICON_FA_BUS); }
static std::string MxMercName(const MxSnap& s, const std::string& id) {
    for (const MxMerc& m : s.mercs) if (m.id == id) return MxPretty(m.name.c_str());
    return id.empty() ? std::string("-") : id;
}

// Barre de progression arrondie (fraction 0..1).
static void MxBar(float frac, ImU32 col, float h) {
    using namespace ZukeBR;
    const ImVec2 a = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    ImGui::Dummy(ImVec2(w, h));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(a, ImVec2(a.x + w, a.y + h), IM_COL32(40, 20, 26, 240), h * 0.5f);
    frac = ImClamp(frac, 0.0f, 1.0f);
    if (frac > 0.0f) dl->AddRectFilled(a, ImVec2(a.x + w * frac, a.y + h), col, h * 0.5f);
    dl->AddRect(a, ImVec2(a.x + w, a.y + h), IM_COL32(110, 18, 26, 200), h * 0.5f, 0, 1.0f);
}

// Carte de statistique : grande icone + valeur + libelle.
static void MxStat(const char* id, const char* icon, const char* value, const char* label, float w) {
    using namespace ZukeBR;
    const float s = S();
    const float h = 66.0f * s;
    ImGui::InvisibleButton(id, ImVec2(w, h));
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(a, b, IM_COL32(20, 9, 13, 226), 12.0f * s);
    dl->AddRect(a, b, IM_COL32(110, 18, 26, 200), 12.0f * s, 0, 1.0f);
    ImFont* f = ImGui::GetFont();
    const float fs = ImGui::GetFontSize();
    const float is = fs * 1.45f;
    const ImVec2 isz = f->CalcTextSizeA(is, FLT_MAX, 0.0f, icon);
    dl->AddText(f, is, ImVec2(a.x + 14.0f * s, (a.y + b.y - isz.y) * 0.5f), kRedLight, icon);
    const float tx = a.x + 24.0f * s + ImMax(isz.x, is);
    TextAt(dl, ImVec2(tx, a.y + 9.0f * s), kText, value, b.x - 8.0f * s, 1.25f);
    TextAt(dl, ImVec2(tx, a.y + 13.0f * s + fs * 1.25f), kMuted, label, b.x - 8.0f * s, 0.82f);
}

// Ligne de mercenaire : pastille de faction + nom + factions + grade + niveau.
static bool MxMercRowW(const MxMerc& m, bool sel) {
    using namespace ZukeBR;
    const float s = S();
    const float h = 58.0f * s;
    const float w = ImMax(ImGui::GetContentRegionAvail().x, 120.0f * s);
    const bool clicked = ImGui::InvisibleButton("##mxrow", ImVec2(w, h));
    const bool hover = ImGui::IsItemHovered();
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(a, b, sel ? IM_COL32(80, 11, 19, 238) : hover ? IM_COL32(40, 12, 19, 236) : IM_COL32(18, 8, 12, 222), 8.0f * s);
    dl->AddRect(a, b, sel ? kRedLight : IM_COL32(70, 16, 22, 170), 8.0f * s, 0, sel ? 1.6f : 1.0f);
    const int fr = MxFirstFr(m.fr);
    const ImU32 fc = m.owned ? MxFrColor(fr) : IM_COL32(120, 110, 115, 255);
    const float r = 17.0f * s;
    const ImVec2 c(a.x + 12.0f * s + r, (a.y + b.y) * 0.5f);
    dl->AddCircleFilled(c, r, IM_COL32(30, 12, 16, 245), 24);
    dl->AddCircle(c, r, fc, 24, 1.6f);
    ImFont* f = ImGui::GetFont();
    const float fs = ImGui::GetFontSize();
    const char* ic = m.owned ? MxFrIcon(fr) : ICON_FA_LOCK;
    const ImVec2 isz = f->CalcTextSizeA(fs * 1.05f, FLT_MAX, 0.0f, ic);
    dl->AddText(f, fs * 1.05f, ImVec2(c.x - isz.x * 0.5f, c.y - isz.y * 0.5f), fc, ic);
    // grade a droite
    char g[24];
    snprintf(g, sizeof(g), ICON_FA_STAR " %d/%d", m.grade, m.maxGrade);
    const ImVec2 gs = ImGui::CalcTextSize(g);
    const float gx = b.x - gs.x - 12.0f * s;
    dl->AddText(ImVec2(gx, a.y + 8.0f * s), m.owned ? IM_COL32(255, 200, 80, 255) : kMuted, g);
    char lv[32];
    if (m.owned) snprintf(lv, sizeof(lv), "%s %d", TR(mx_lvl), m.level);
    else         snprintf(lv, sizeof(lv), ICON_FA_FILE_CONTRACT " %lld", m.contracts);
    const ImVec2 ls = ImGui::CalcTextSize(lv);
    dl->AddText(ImVec2(b.x - ls.x - 12.0f * s, a.y + 12.0f * s + fs), kMuted, lv);
    // nom + factions
    const float tx = c.x + r + 12.0f * s;
    const std::string nm = MxPretty(m.name.c_str());
    TextAt(dl, ImVec2(tx, a.y + 8.0f * s), m.owned ? kText : kMuted, nm.c_str(), gx - 8.0f * s);
    const std::string fl = m.owned ? MxFrList(m.fr) : std::string(TR(mx_locked));
    TextAt(dl, ImVec2(tx, a.y + 12.0f * s + fs), m.owned ? fc : kMuted, fl.c_str(), b.x - ls.x - 20.0f * s, 0.85f);
    if (m.canLevel) dl->AddCircleFilled(ImVec2(b.x - 6.0f * s, a.y + 6.0f * s), 4.0f * s, IM_COL32(80, 230, 110, 255), 12);
    return clicked;
}

// ── Onglet Mercenaires : liste | fiche ──
static void MxMercDetail(const MxSnap& s, const MxMerc* m, float h) {
    using namespace ZukeBR;
    const float sc = S();
    const bool busy = MxBusy();
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::BeginChild("##mx_det", ImVec2(0.0f, h), false);
    ImGui::PopStyleColor();
    BeginBox("##mx_detbox", 1);
    if (!m) { Note(TR(mx_pick)); EndBox(); ImGui::EndChild(); return; }
    const int fr = MxFirstFr(m->fr);
    const ImU32 fc = MxFrColor(fr);
    {   // en-tete : grand badge de faction + nom + factions
        const float big = 62.0f * sc;
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(p, ImVec2(p.x + big, p.y + big), IM_COL32(30, 10, 14, 240), 14.0f * sc);
        dl->AddRect(p, ImVec2(p.x + big, p.y + big), m->owned ? fc : IM_COL32(120, 110, 115, 255), 14.0f * sc, 0, 1.8f);
        ImFont* f = ImGui::GetFont();
        const char* ic = m->owned ? MxFrIcon(fr) : ICON_FA_LOCK;
        const float is = big * 0.48f;
        const ImVec2 isz = f->CalcTextSizeA(is, FLT_MAX, 0.0f, ic);
        dl->AddText(f, is, ImVec2(p.x + (big - isz.x) * 0.5f, p.y + (big - isz.y) * 0.5f), m->owned ? fc : kMuted, ic);
        ImGui::Dummy(ImVec2(big, big));
        ImGui::SameLine(0.0f, 14.0f * sc);
        ImGui::BeginGroup();
        ImGui::SetWindowFontScale(1.25f);
        ImGui::TextColored(ColText(), "%s", MxPretty(m->name.c_str()).c_str());
        ImGui::SetWindowFontScale(1.0f);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(fc), "%s", MxFrList(m->fr).c_str());
        if (!m->owned)        Badge(TR(mx_locked));
        else if (m->canLevel) Badge(TR(mx_can_level), true);
        ImGui::EndGroup();
    }
    RowSeparator();
    // grade + niveau
    ImGui::TextColored(ColText(), ICON_FA_STAR "  %s", TR(mx_grade));
    {
        char g[24]; snprintf(g, sizeof(g), "%d / %d", m->grade, m->maxGrade);
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(g).x));
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.3f, 1.0f), "%s", g);
    }
    MxBar(m->maxGrade > 0 ? (float)m->grade / (float)m->maxGrade : 0.0f, IM_COL32(255, 176, 60, 255), 9.0f * sc);
    ImGui::TextColored(ColText(), ICON_FA_CHART_LINE "  %s", TR(mx_lvl));
    {
        char l[48]; snprintf(l, sizeof(l), "%d / %d  ·  %lld XP", m->level, m->maxLevel, m->xp);
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(l).x));
        ImGui::TextColored(ColText(), "%s", l);
    }
    MxBar(m->maxLevel > 0 ? (float)m->level / (float)m->maxLevel : 0.0f, kRed, 9.0f * sc);
    {
        char c[48]; snprintf(c, sizeof(c), ICON_FA_FILE_CONTRACT "  %s : %lld", TR(mx_contracts), m->contracts);
        ImGui::TextColored(ColMuted(), "%s", c);
    }
    RowSeparator();

    // ── Actions serveur ──
    ImGui::TextColored(ColTitle(), ICON_FA_PAPER_PLANE "  %s", TR(mx_server_actions));
    if (!m->owned) {
        char b[96]; snprintf(b, sizeof(b), ICON_FA_USER_PLUS "  %s###mx_recruit", TR(mx_recruit));
        if (Btn(b, ImVec2(-1.0f, 44.0f * sc), BTN_PRIMARY, !busy && m->contracts > 0))
            MxRequest(MXQ_USE_CONTRACT, m->contractId);
        if (m->contracts <= 0) Note(TR(mx_no_contract));
    } else {
        // jetons compatibles (faction commune ou universel) avec stock > 0
        std::vector<const MxToken*> ok;
        for (const MxToken& t : s.tokens)
            if (t.amount > 0 && (t.kind == 0 || (t.fr & m->fr) || t.fr == 0)) ok.push_back(&t);
        if (ok.empty()) {
            Note(TR(mx_no_tokens));
        } else {
            bool selOk = false;
            for (const MxToken* t : ok) if (t->kind == mx_selToken) selOk = true;
            if (!selOk) mx_selToken = ok[0]->kind;
            const float w = ImGui::GetContentRegionAvail().x;
            const float sp = ImGui::GetStyle().ItemSpacing.x;
            const float cw = floorf((w - sp) * 0.5f);
            int col = 0;
            for (const MxToken* t : ok) {
                char id[24]; snprintf(id, sizeof(id), "##mx_tk%d", t->kind);
                char sub[64]; snprintf(sub, sizeof(sub), "x%lld  ·  +%d XP", t->amount, t->xpEach);
                if (col++ % 2) ImGui::SameLine(0.0f, sp);
                if (RadioCard(id, MxTokenName(t->kind), sub, mx_selToken == t->kind, cw)) mx_selToken = t->kind;
            }
            const MxToken* st = nullptr;
            for (const MxToken* t : ok) if (t->kind == mx_selToken) st = t;
            const int hi = st ? (int)ImMin(st->amount, (long long)999999) : 1;
            if (atoi(mx_qty) < 1) snprintf(mx_qty, sizeof(mx_qty), "1");
            if (atoi(mx_qty) > hi) snprintf(mx_qty, sizeof(mx_qty), "%d", hi);
            QtyStepper("mx_qty", mx_qty, sizeof(mx_qty), 1, hi, true);
            char b[96]; snprintf(b, sizeof(b), ICON_FA_ANGLES_UP "  %s###mx_apply", TR(mx_apply_tokens));
            if (Btn(b, ImVec2(-1.0f, 44.0f * sc), BTN_PRIMARY, !busy && st))
                MxRequest(MXQ_APPLY_TOKENS, st->id, m->id, atoi(mx_qty));
        }
    }
    Note(TR(mx_server_note));
    RowSeparator();

    // ── Local ──
    ImGui::TextColored(ColWarn(), ICON_FA_WRENCH "  %s", TR(mx_local_actions));
    {
        const float w = ImGui::GetContentRegionAvail().x;
        const float sp = ImGui::GetStyle().ItemSpacing.x;
        const float bw = floorf((w - 3.0f * sp) / 4.0f);
        const float bh = ImGui::GetFrameHeight() + 8.0f * sc;
        if (Btn(ICON_FA_MINUS "###mx_gm", ImVec2(bw, bh), BTN_SECONDARY, !busy && m->owned && m->grade > 0))
            MxRequest(MXQ_SET_GRADE, m->id, std::string(), m->grade - 1);
        ImGui::SameLine(0.0f, sp);
        if (Btn(ICON_FA_PLUS "###mx_gp", ImVec2(bw, bh), BTN_SECONDARY, !busy && m->owned && m->grade < m->maxGrade))
            MxRequest(MXQ_SET_GRADE, m->id, std::string(), m->grade + 1);
        ImGui::SameLine(0.0f, sp);
        char gm[48]; snprintf(gm, sizeof(gm), ICON_FA_STAR " MAX###mx_gx");
        if (Btn(gm, ImVec2(bw, bh), BTN_SECONDARY, !busy && m->owned && m->maxGrade > 0))
            MxRequest(MXQ_SET_GRADE, m->id, std::string(), m->maxGrade);
        ImGui::SameLine(0.0f, sp);
        if (Btn("XP MAX###mx_xp", ImVec2(w - 3.0f * (bw + sp), bh), BTN_SECONDARY, !busy && m->owned))
            MxRequest(MXQ_SET_XP_MAX, m->id);
    }
    Note(TR(mx_local_note));
    if (busy) ImGui::TextColored(ColWarn(), "%s", TR(bp_processing));
    EndBox();
    ImGui::EndChild();
}

static void MxMercsTab(const MxSnap& s, float h) {
    using namespace ZukeBR;
    const float sc = S();
    const ImVec2 av = ImGui::GetContentRegionAvail();
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    const bool wide = av.x >= 720.0f * sc;
    const float lw = wide ? floorf((av.x - sp) * 0.52f) : av.x;
    if (mx_selMerc < 0 || mx_selMerc >= (int)s.mercs.size()) mx_selMerc = 0;
    BeginColumn(lw);
    BeginList("##mx_list", ImVec2(0.0f, wide ? h : 380.0f * sc));
    // recrutes d'abord
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < (int)s.mercs.size(); i++) {
            const MxMerc& m = s.mercs[i];
            if (m.owned != (pass == 0)) continue;
            ImGui::PushID(i);
            if (MxMercRowW(m, i == mx_selMerc)) mx_selMerc = i;
            ImGui::PopID();
        }
    if (s.mercs.empty()) Note(TR(mx_none));
    EndList();
    EndColumn();
    if (wide) ImGui::SameLine(0.0f, sp);
    BeginColumn(wide ? av.x - lw - sp : av.x);
    MxMercDetail(s, s.mercs.empty() ? nullptr : &s.mercs[mx_selMerc], wide ? h : 640.0f * sc);
    EndColumn();
}

// ── Onglet Van ──
static const char* MxSlotIcon(int t) {
    switch (t) { case 1: return ICON_FA_BOX; case 2: return ICON_FA_TOWER_OBSERVATION; case 3: return ICON_FA_ANGLES_UP; default: return ICON_FA_USER; }
}
static const char* MxSlotName(int t) {
    switch (t) { case 1: return TR(mx_slot_loader); case 2: return TR(mx_slot_tower); case 3: return TR(mx_slot_buff); default: return TR(mx_slot_common); }
}
static const char* MxBuffName(int b) {
    switch (b) { case 1: return TR(mx_buff_hp); case 2: return TR(mx_buff_armor); case 3: return TR(mx_buff_dmg); default: return ""; }
}

static void MxVanTab(const MxSnap& s) {
    using namespace ZukeBR;
    const float sc = S();
    const bool busy = MxBusy();
    if (s.vans.empty()) { Note(TR(mx_none)); return; }
    if (mx_selVan < 0 || mx_selVan >= (int)s.vans.size()) mx_selVan = 0;
    // cartes des vehicules
    {
        const float w = ImGui::GetContentRegionAvail().x;
        const float sp = ImGui::GetStyle().ItemSpacing.x;
        const int n = (int)s.vans.size();
        const float cw = floorf((w - (float)(n - 1) * sp) / (float)n);
        for (int i = 0; i < n; i++) {
            const MxVan& v = s.vans[i];
            if (i) ImGui::SameLine(0.0f, sp);
            char id[24]; snprintf(id, sizeof(id), "##mx_van%d", i);
            char sub[64];
            if (!v.owned)       snprintf(sub, sizeof(sub), ICON_FA_LOCK " %s", TR(mx_locked));
            else if (v.current) snprintf(sub, sizeof(sub), ICON_FA_CIRCLE_CHECK " %s · %s %d", TR(mx_current), TR(mx_grade), v.grade);
            else                snprintf(sub, sizeof(sub), "%s %d", TR(mx_grade), v.grade);
            if (ModeCard(id, MxVanIcon(v.kind), MxVanName(v.kind), sub, ImVec2(cw, 70.0f * sc), i == mx_selVan)) mx_selVan = i;
        }
    }
    ImGui::Spacing();
    const MxVan& v = s.vans[mx_selVan];
    BeginBox("##mx_vanbox", 1);
    PaneTitle(MxVanIcon(v.kind), MxVanName(v.kind), -1, 1.15f);
    if (!v.owned) {
        Note(TR(mx_van_locked));
    } else {
        ImGui::TextColored(ColText(), ICON_FA_STAR "  %s", TR(mx_grade));
        char g[48]; snprintf(g, sizeof(g), "%d / %d  ·  GS %.0f", v.grade, v.maxGrade, (double)v.gs);
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(g).x));
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.3f, 1.0f), "%s", g);
        MxBar(v.maxGrade > 0 ? (float)v.grade / (float)v.maxGrade : 0.0f, IM_COL32(255, 176, 60, 255), 9.0f * sc);
        ImGui::Spacing();
        ImGui::TextColored(ColText(), ICON_FA_USERS "  %s (%d)", TR(mx_slots), (int)v.slots.size());
        for (size_t k = 0; k < v.slots.size(); k++) {
            const MxSlot& sl = v.slots[k];
            const std::string who = sl.merc.empty() ? std::string(TR(mx_empty)) : MxMercName(s, sl.merc);
            const char* bf = MxBuffName(sl.buff);
            if (bf[0]) ImGui::TextColored(ColMuted(), "%s  %-10s  %s  (%s)", MxSlotIcon(sl.type), MxSlotName(sl.type), who.c_str(), bf);
            else       ImGui::TextColored(sl.merc.empty() ? ColMuted() : ColText(), "%s  %-10s  %s", MxSlotIcon(sl.type), MxSlotName(sl.type), who.c_str());
        }
        RowSeparator();
        char b[96]; snprintf(b, sizeof(b), ICON_FA_ARROW_UP "  %s###mx_vup", TR(mx_upgrade_van));
        if (Btn(b, ImVec2(-1.0f, 44.0f * sc), BTN_PRIMARY, !busy && v.grade < v.maxGrade))
            MxRequest(MXQ_UPGRADE_VAN, v.id);
        Note(TR(mx_server_note));
        char lb[96]; snprintf(lb, sizeof(lb), ICON_FA_WRENCH "  %s###mx_vmax", TR(mx_van_max_local));
        if (Btn(lb, ImVec2(-1.0f, 40.0f * sc), BTN_SECONDARY, !busy && v.maxGrade > 0))
            MxRequest(MXQ_SET_VAN_GRADE, v.id, std::string(), v.maxGrade);
        Note(TR(mx_local_note));
    }
    EndBox();
}

// ── Onglet Missions ──
static void MxMissionsTab(const MxSnap& s) {
    using namespace ZukeBR;
    const float sc = S();
    const bool busy = MxBusy();
    int lastChap = 0, lastNum = 0;
    for (const MxMission& m : s.missions) if (m.id == s.lastMission) { lastChap = m.chap; lastNum = m.num; }

    BeginBox("##mx_misbox", 1);
    PaneTitle(ICON_FA_FLAG, TR(mx_missions), -1, 1.15f);
    {
        char cur[96];
        if (lastChap > 0) snprintf(cur, sizeof(cur), "%s : %s %d · %s %d", TR(mx_current), TR(mx_chapter), lastChap, TR(mx_mission), lastNum);
        else              snprintf(cur, sizeof(cur), "%s : -", TR(mx_current));
        ImGui::TextColored(ColText(), ICON_FA_FLAG_CHECKERED "  %s", cur);
        char tm[96];
        if (s.timerReady) snprintf(tm, sizeof(tm), "%s", TR(mx_reward_ready));
        else if (s.timerLeft > 0.0 && s.timerLeft < 7.0 * 86400.0) {
            char d[32]; FmtLeftShort(s.timerLeft, d, sizeof(d));
            snprintf(tm, sizeof(tm), "%s %s", TR(mx_reward_in), d);
        } else snprintf(tm, sizeof(tm), "%s", TR(mx_reward_unknown));
        ImGui::TextColored(s.timerReady ? ColGood() : ColMuted(), ICON_FA_GIFT "  %s", tm);
    }
    ImGui::Spacing();
    {
        const float w = ImGui::GetContentRegionAvail().x;
        const float sp = ImGui::GetStyle().ItemSpacing.x;
        const float bw = floorf((w - sp) * 0.5f);
        char b1[96]; snprintf(b1, sizeof(b1), ICON_FA_GIFT "  %s###mx_claim", TR(mx_claim_regular));
        if (Btn(b1, ImVec2(bw, 44.0f * sc), BTN_PRIMARY, !busy)) MxRequest(MXQ_CLAIM_REGULAR, std::string());
        ImGui::SameLine(0.0f, sp);
        char b2[96]; snprintf(b2, sizeof(b2), ICON_FA_FLAG_CHECKERED "  %s###mx_done", TR(mx_complete_mission));
        if (Btn(b2, ImVec2(w - bw - sp, 44.0f * sc), BTN_SECONDARY, !busy && !s.lastMission.empty()))
            MxRequest(MXQ_COMPLETE_MISSION, s.lastMission);
    }
    Note(TR(mx_server_note));
    EndBox();
    ImGui::Spacing();

    // Progression : 3 chapitres x 40 cases (terminee / recompense / en cours / a faire)
    for (int c = 1; c <= MX_NCHAP; c++) {
        int done = 0, total = 0;
        for (const MxMission& m : s.missions) if (m.chap == c) { total++; if (m.done) done++; }
        if (!total) continue;
        char id[24]; snprintf(id, sizeof(id), "##mx_chap%d", c);
        BeginBox(id);
        char t[64]; snprintf(t, sizeof(t), "%s %d", TR(mx_chapter), c);
        ImGui::TextColored(ColText(), ICON_FA_LAYER_GROUP "  %s", t);
        char pr[24]; snprintf(pr, sizeof(pr), "%d / %d", done, total);
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(pr).x));
        ImGui::TextColored(done == total ? ColGood() : ColText(), "%s", pr);
        // grille
        const float w = ImGui::GetContentRegionAvail().x;
        const float gap = 4.0f * sc;
        const int cols = w >= 20.0f * 28.0f * sc ? 20 : 10;
        const float cell = floorf((w - (float)(cols - 1) * gap) / (float)cols);
        const float ch = ImMin(cell, 26.0f * sc);
        const int rows = (total + cols - 1) / cols;
        const ImVec2 a = ImGui::GetCursorScreenPos();
        ImGui::Dummy(ImVec2(w, rows * ch + (rows - 1) * gap));
        ImDrawList* dl = ImGui::GetWindowDrawList();
        int k = 0;
        for (const MxMission& m : s.missions) {
            if (m.chap != c) continue;
            const int r = k / cols, cc = k % cols;
            k++;
            const ImVec2 p(a.x + cc * (cell + gap), a.y + r * (ch + gap));
            const bool cur = (m.id == s.lastMission);
            const ImU32 fill = m.claimed ? IM_COL32(40, 150, 70, 235) : m.done ? IM_COL32(150, 110, 30, 235)
                             : cur ? IM_COL32(150, 16, 26, 245) : IM_COL32(30, 14, 18, 230);
            dl->AddRectFilled(p, ImVec2(p.x + cell, p.y + ch), fill, 5.0f * sc);
            dl->AddRect(p, ImVec2(p.x + cell, p.y + ch), cur ? kRedLight : IM_COL32(90, 30, 36, 200), 5.0f * sc, 0, cur ? 1.8f : 1.0f);
            char nn[8]; snprintf(nn, sizeof(nn), "%d", m.num);
            const ImVec2 ns = ImGui::CalcTextSize(nn);
            if (ns.x < cell - 2.0f)
                dl->AddText(ImVec2(p.x + (cell - ns.x) * 0.5f, p.y + (ch - ns.y) * 0.5f), (m.done || cur) ? kText : kMuted, nn);
        }
        EndBox();
    }
    // legende
    ImGui::TextColored(ImVec4(0.16f, 0.59f, 0.27f, 1.0f), ICON_FA_CIRCLE);
    ImGui::SameLine(); ImGui::TextColored(ColMuted(), "%s", TR(mx_leg_claimed));
    ImGui::SameLine(0.0f, 16.0f * sc);
    ImGui::TextColored(ImVec4(0.59f, 0.43f, 0.12f, 1.0f), ICON_FA_CIRCLE);
    ImGui::SameLine(); ImGui::TextColored(ColMuted(), "%s", TR(mx_leg_done));
    ImGui::SameLine(0.0f, 16.0f * sc);
    ImGui::TextColored(ImVec4(0.59f, 0.06f, 0.10f, 1.0f), ICON_FA_CIRCLE);
    ImGui::SameLine(); ImGui::TextColored(ColMuted(), "%s", TR(mx_current));
}

// ── Onglet Jetons & contrats ──
static void MxTokensTab(const MxSnap& s) {
    using namespace ZukeBR;
    const float sc = S();
    const bool busy = MxBusy();
    const ImVec2 av = ImGui::GetContentRegionAvail();
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    const bool wide = av.x >= 720.0f * sc;
    const float lw = wide ? floorf((av.x - sp) * 0.5f) : av.x;

    BeginColumn(lw);
    BeginBox("##mx_tokbox");
    PaneTitle(ICON_FA_COINS, TR(mx_tokens), (int)s.tokens.size(), 1.1f);
    for (const MxToken& t : s.tokens) {
        ImGui::PushID(t.kind);
        const ImU32 fc = MxFrColor(t.kind);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(fc), "%s", MxFrIcon(t.kind));
        ImGui::SameLine();
        ImGui::TextColored(ColText(), "%s", MxTokenName(t.kind));
        ImGui::SameLine();
        ImGui::TextColored(ColMuted(), "(+%d XP)", t.xpEach);
        const float bw = 86.0f * sc;
        char am[32]; snprintf(am, sizeof(am), "x%lld", t.amount);
        const float aw = ImGui::CalcTextSize(am).x;
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX() + 8.0f * sc, ImGui::GetContentRegionMax().x - bw - aw - 16.0f * sc));
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.3f, 1.0f), "%s", am);
        ImGui::SameLine(ImGui::GetContentRegionMax().x - bw);
        if (Btn("MAX###mx_tmax", ImVec2(bw, 0.0f), BTN_SECONDARY, !busy)) MxRequest(MXQ_SET_TOKENS, t.id, std::string(), 99999);
        ImGui::PopID();
    }
    Note(TR(mx_local_note));
    EndBox();
    EndColumn();
    if (wide) ImGui::SameLine(0.0f, sp);
    BeginColumn(wide ? av.x - lw - sp : av.x);
    BeginBox("##mx_conbox");
    PaneTitle(ICON_FA_FILE_CONTRACT, TR(mx_contracts), -1, 1.1f);
    for (int i = 0; i < (int)s.mercs.size(); i++) {
        const MxMerc& m = s.mercs[i];
        ImGui::PushID(i);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(m.owned ? ColGood() : ColMuted(), "%s", m.owned ? ICON_FA_CIRCLE_CHECK : ICON_FA_LOCK);
        ImGui::SameLine();
        const float bw = 104.0f * sc;
        const std::string nm = Ellipsize(MxPretty(m.name.c_str()).c_str(), ImGui::GetContentRegionAvail().x - bw - 70.0f * sc);
        ImGui::TextColored(ColText(), "%s", nm.c_str());
        char am[32]; snprintf(am, sizeof(am), "x%lld", m.contracts);
        ImGui::SameLine(ImGui::GetContentRegionMax().x - bw - ImGui::CalcTextSize(am).x - 12.0f * sc);
        ImGui::TextColored(m.contracts > 0 ? ImVec4(1.0f, 0.78f, 0.3f, 1.0f) : ColMuted(), "%s", am);
        ImGui::SameLine(ImGui::GetContentRegionMax().x - bw);
        char ub[64]; snprintf(ub, sizeof(ub), "%s###mx_use", TR(mx_use));
        if (Btn(ub, ImVec2(bw, 0.0f), BTN_PRIMARY, !busy && m.contracts > 0)) MxRequest(MXQ_USE_CONTRACT, m.contractId);
        ImGui::PopID();
    }
    Note(TR(mx_server_note));
    EndBox();
    EndColumn();
}

void DrawMercsPage() {
    using namespace ZukeBR;
    ImGui::PushID("ldoe_mercs");
    if (!mx_init) { mx_init = true; mx_want = true; }
    if (g_mxReady.load()) { std::lock_guard<std::mutex> lk(mx_mtx); g_mx = g_mxBack; g_mxReady = false; }
    if (mx_statusSeq.load() != mx_statusSeen) {
        mx_statusSeen = mx_statusSeq.load();
        if (mx_statusId) ShowToast(mx_statusId, mx_statusOk);
    }
    const MxSnap& s = g_mx;
    const float sc = S();
    const float sp = ImGui::GetStyle().ItemSpacing.x;

    // ── En-tete ──
    {
        const float W = ImGui::GetContentRegionAvail().x;
        const float bw = ImGui::GetFrameHeight() + 6.0f * sc;
        ImGui::BeginGroup();
        ImGui::SetWindowFontScale(1.6f);
        ImGui::TextColored(ColText(), "%s", TR(mx_title1));
        ImGui::SameLine(0.0f, 10.0f * sc);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kRed), "%s", TR(mx_title2));
        ImGui::SetWindowFontScale(1.0f);
        ImGui::TextColored(ColMuted(), "%s", Ellipsize(TR(mx_sub), W - bw - 2.0f * sp).c_str());
        ImGui::EndGroup();
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - bw));
        if (IconBtn(ICON_FA_ARROWS_ROTATE "###mx_ref")) mx_want = true;
    }
    if (!s.player) {
        Note(TR(mx_wait));
        ImGui::PopID();
        return;
    }

    // ── Statistiques ──
    {
        int owned = 0, done = 0, canLvl = 0;
        long long tok = 0;
        for (const MxMerc& m : s.mercs) { if (m.owned) owned++; if (m.canLevel) canLvl++; }
        for (const MxMission& m : s.missions) if (m.done) done++;
        for (const MxToken& t : s.tokens) tok += t.amount;
        const MxVan* cv = nullptr;
        for (const MxVan& v : s.vans) if (v.current) cv = &v;
        const float W = ImGui::GetContentRegionAvail().x;
        const int cols = W >= 4.0f * 150.0f * sc ? 4 : 2;
        const float cw = floorf((W - (float)(cols - 1) * sp) / (float)cols);
        char v1[24], v2[32], v3[24], v4[24];
        snprintf(v1, sizeof(v1), "%d / %d", owned, (int)s.mercs.size());
        if (cv) snprintf(v2, sizeof(v2), "%s %d", MxVanName(cv->kind), cv->grade); else snprintf(v2, sizeof(v2), "-");
        snprintf(v3, sizeof(v3), "%d / %d", done, (int)s.missions.size());
        snprintf(v4, sizeof(v4), "%lld", tok);
        MxStat("##mx_s1", ICON_FA_USERS, v1, TR(mx_st_owned), cw);
        ImGui::SameLine(0.0f, sp);
        MxStat("##mx_s2", ICON_FA_TRUCK, v2, TR(mx_st_van), cw);
        if (cols == 4) ImGui::SameLine(0.0f, sp);
        MxStat("##mx_s3", ICON_FA_FLAG_CHECKERED, v3, TR(mx_st_missions), cw);
        ImGui::SameLine(0.0f, sp);
        MxStat("##mx_s4", ICON_FA_COINS, v4, TR(mx_st_tokens), cw);
        (void)canLvl;
    }

    // ── Onglets ──
    {
        static const int ids[4] = { MX_TAB_MERCS, MX_TAB_VAN, MX_TAB_MISSIONS, MX_TAB_TOKENS };
        static const char* const icons[4] = { ICON_FA_USERS, ICON_FA_TRUCK, ICON_FA_FLAG, ICON_FA_COINS };
        const char* const labels[4] = { TR(mx_tab_mercs), TR(mx_tab_van), TR(mx_tab_missions), TR(mx_tab_tokens) };
        PagePills(ids, icons, labels, 4, &mx_tab);
    }
    const float h = ImMax(ImGui::GetContentRegionAvail().y - 4.0f, 380.0f * sc);
    switch (mx_tab) {
        case MX_TAB_VAN:      MxVanTab(s);      break;
        case MX_TAB_MISSIONS: MxMissionsTab(s); break;
        case MX_TAB_TOKENS:   MxTokensTab(s);   break;
        default:              MxMercsTab(s, h); break;
    }
    ImGui::PopID();
}
