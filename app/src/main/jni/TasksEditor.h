#pragma once
// =====================================================================
//  TasksEditor.h — page "Tarefas" : Task Manager (maquette ZUKE BR).
//
//  Source : Player.<QuestsCollection>._activeQuests (Dictionary<string,IQuest>)
//  = TOUTES les quetes du joueur, terminees comprises. Le hook get_State de
//  QuestController.h (questPool) ne sert plus que de repli si la collection
//  n'est pas trouvee.
//  Lecture ET actions sur le THREAD DU JEU (TasksGameTick, appele par
//  new_GameManagerUpdate quand la page est affichee) ; le rendu ne lit qu'un
//  snapshot (avant : get_State / noms appeles depuis le thread de rendu).
//    Completer : QuestModel.ForceComplete()
//    Reset     : QuestsCollection.RestartQuest(id, toutes ses taches) -> la
//                quete repart a zero = "pas faite". Replis : QuestModel.Restart,
//                puis ITask.Reset() sur chaque tache.
//  Inclure APRES ItemIcons.h, InboxAddItem.h (IbResync), QuestController.h,
//  Brand/ZukeBRItems.h ; AVANT Brand/ZukeBRMenu.h.
// =====================================================================
#include <vector>
#include <string>
#include <mutex>
#include <atomic>
#include <algorithm>
#include <unordered_map>
#include <unordered_set>

static const char* TK_NS  = "Assets.Core.Models.QuestsNew";
static const char* TK_USR = "Assets.Core.Models.Users";

enum { TK_CAT_MAIN = 0, TK_CAT_SIDE, TK_CAT_EVENT, TK_CAT_DAILY, TK_CAT_SETTLE, TK_CAT_N, TK_ALL = 9 };
enum { TK_ST_EMPTY = 0, TK_ST_READY = 1, TK_ST_PROGRESS = 2, TK_ST_DONE = 3, TK_ST_FAILED = 4 };   // QuestNodeState
static const int TK_TASK_DONE = 4;                                                                     // TaskState.Completed

struct TkSub { std::string id; int state; };
struct TkRow {
    std::string id, name, desc;
    int state = 0, viewType = 0, cat = TK_CAT_MAIN, done = 0, total = 0;
    std::vector<TkSub> subs;
};

static std::mutex         tk_mtx;
static std::vector<TkRow> g_tkRows, g_tkBack;
static volatile bool      g_tkReady = false, tk_want = false;
static bool               tk_init = false, tk_resolved = false;
static size_t             tk_off_qcoll = 0, tk_off_active = 0;
static void*              g_tkPlayer = nullptr;

// requete rendu -> jeu : 1 = completer, 2 = reset (quete designee par son ID,
// relue dans le jeu : jamais un pointeur perime)
static volatile int       tk_pend = 0;
static char               tk_pendId[160] = "";
static std::atomic<bool>  tk_working{false};
static const char*        tk_statusId = nullptr;
static bool               tk_statusOk = false;
static volatile int       tk_statusSeq = 0;
static int                tk_statusSeen = 0;

// UI
static int         tk_filter = TK_ALL;
static char        tk_search[64] = "";
static std::string tk_sel;                    // quete ouverte (id)

// ─────────────────────────────────────────────────────────────────────
//  Thread du jeu
// ─────────────────────────────────────────────────────────────────────
static const char* TkClassName(void* o) {
    if (!o || (uintptr_t)o < 0x10000 || ((uintptr_t)o & 0x3)) return "";
    void* k = *(void**)o;
    if (!k || (uintptr_t)k < 0x10000) return "";
    const char* n = *(const char**)((char*)k + 0x10);
    return n ? n : "";
}
static bool TkIsDict(void* o) { return strstr(TkClassName(o), "Dictionary") != nullptr; }

// Dictionary<string, ref> -> (cle, valeur). Layout mscorlib (entries @0x18, count @0x20).
static void TkDictEntries(void* dict, std::vector<std::pair<std::string, void*>>& out) {
    out.clear();
    if (!TkIsDict(dict)) return;
    void* entries = *(void**)((char*)dict + 0x18);
    const int count = *(int*)((char*)dict + 0x20);
    if (!entries || (uintptr_t)entries < 0x10000 || count <= 0 || count > 5000) return;
    char* d = (char*)entries + 0x20;
    for (int i = 0; i < count; i++) {
        char* e = d + (size_t)i * 0x18;
        if (*(int*)(e + 0x0) < 0) continue;
        void* key = *(void**)(e + 0x8);
        void* val = *(void**)(e + 0x10);
        if (!key || !val) continue;
        const std::string k = IcnReadStr(key);
        if (!k.empty()) out.push_back(std::make_pair(k, val));
    }
}

static void TkResolve() {
    if (tk_resolved) return;
    tk_resolved = true;
    const char* img = Il2CppFindImageOfClass(TK_USR, "Player");
    if (!img) img = "Client.dll";
    size_t o = Il2CppGetFieldOffset(img, TK_USR, "Player", "<QuestsCollection>k__BackingField");
    tk_off_qcoll = (o == (size_t)-1 || o < 0x10 || o > 0x2000) ? 0x2D0 : o;
    const char* img2 = Il2CppFindImageOfClass(TK_NS, "QuestsCollection");
    if (!img2) img2 = "Client.dll";
    o = Il2CppGetFieldOffset(img2, TK_NS, "QuestsCollection", "_activeQuests");
    tk_off_active = (o == (size_t)-1 || o < 0x10 || o > 0x400) ? 0x70 : o;
}

static void* TkCollOf(void* pl) {
    if (strcmp(TkClassName(pl), "Player") != 0) return nullptr;
    void* c = *(void**)((char*)pl + tk_off_qcoll);
    return strcmp(TkClassName(c), "QuestsCollection") == 0 ? c : nullptr;
}
// QuestsCollection du joueur : joueur en cache (re-verifie), sinon recherche
// espacee dans le tas (celui qui a le plus de quetes).
static void* TkCollection() {
    if (g_tkPlayer) { void* c = TkCollOf(g_tkPlayer); if (c) return c; g_tkPlayer = nullptr; }
    static int s_try = 0;
    if ((s_try++ % 30) != 0) return nullptr;
    const char* img = Il2CppFindImageOfClass(TK_USR, "Player");
    if (!img) img = "Client.dll";
    std::vector<void*> ps = Il2CppFindObjects(img, TK_USR, "Player");
    void* best = nullptr; int bestN = -1;
    for (void* p : ps) {
        void* c = TkCollOf(p);
        if (!c) continue;
        void* d = *(void**)((char*)c + tk_off_active);
        const int n = TkIsDict(d) ? *(int*)((char*)d + 0x20) : -1;
        if (n > bestN) { bestN = n; best = p; }
    }
    g_tkPlayer = best;
    return best ? TkCollOf(best) : nullptr;
}

// Texte d'une description : terme de localisation -> texte traduit (I2) ; un
// texte deja lisible (avec espaces) est garde ; un terme sans traduction -> "".
static std::string TkText(void* s) {
    if (!s || (uintptr_t)s < 0x10000) return "";
    const std::string raw = IcnReadStrU8(s);
    if (raw.empty()) return "";
    const std::string tr = IcnTranslateTerm(raw);
    if (!tr.empty()) return tr;
    return raw.find(' ') != std::string::npos ? IcnStripRichText(raw) : std::string();
}
// "swamp_region_quest_7" -> "Swamp Region Quest 7"
static std::string TkPretty(std::string s) {
    for (char& c : s) if (c == '_' || c == '-' || c == '.') c = ' ';
    bool up = true;
    for (char& c : s) { if (up && c >= 'a' && c <= 'z') c = (char)(c - 32); up = (c == ' '); }
    return s;
}
static bool TkHas(const std::string& id, const char* const* keys) {
    std::string low = id;
    for (char& c : low) if (c >= 'A' && c <= 'Z') c += 32;
    for (int i = 0; keys[i]; i++) if (low.find(keys[i]) != std::string::npos) return true;
    return false;
}
// Categorie : ViewType du jeu (Main / Side / Daily) + mots-cles pour les
// quetes de colonie et d'evenement (QuestDescription n'a pas d'autre champ
// de categorie). "Settlement" = TOUT le systeme de colonie : colonie,
// colons, mercenaires, expeditions du van, bidonville, dortoir, recrues.
// On cherche dans l'id de la quete, les ids de ses taches, puis son nom /
// sa description traduits (les 6 langues du jeu).
static int TkCategory(const TkRow& r) {
    static const char* const settleId[] = { "settlement", "settler", "colony", "colonist", "slum", "dormitor",
                                            "mercen", "merc_", "_merc", "expedit", "barrack", "recruit", nullptr };
    static const char* const settleTx[] = { "settlement", "colony", "colonia", "colônia", "colonie", "koloni",
                                            "mercenar", "tentara bayaran", "expedi", "spedizion",
                                            "assentamento", "insediamento", "asentamiento", "pemukiman",
                                            "олони", "аёмник", "аемник", "оселен", "кспедиц", nullptr };
    static const char* const event[]  = { "event", "birthday", "halloween", "xmas", "christmas", "easter",
                                          "valentine", "anniversary", "season", "raiders", nullptr };
    if (r.viewType == 2) return TK_CAT_DAILY;
    bool settle = TkHas(r.id, settleId);
    for (size_t i = 0; !settle && i < r.subs.size(); i++) settle = TkHas(r.subs[i].id, settleId);
    if (!settle) settle = TkHas(r.name, settleTx) || TkHas(r.desc, settleTx);
    if (settle) return TK_CAT_SETTLE;
    if (TkHas(r.id, event)) return TK_CAT_EVENT;
    return r.viewType == 0 ? TK_CAT_MAIN : TK_CAT_SIDE;
}

// Textes traduits mis en cache (id -> nom, description), vides si la langue change.
struct TkTexts { std::string name, desc; };
static std::unordered_map<std::string, TkTexts> tk_textCache;
static int tk_textLang = -1;

static bool TkReadQuest(const std::string& id, void* q, TkRow& r) {
    if (!TkClassName(q)[0]) return false;
    r.id = id;
    r.state = Il2CppCallIntGetter(q, "get_State");
    void* desc = Il2CppCallPtrGetter(q, "get_Description");
    const bool hasDesc = TkClassName(desc)[0] != 0;
    r.viewType = hasDesc ? Il2CppCallIntGetter(desc, "get_ViewType") : 1;
    auto it = tk_textCache.find(id);
    if (it == tk_textCache.end()) {
        TkTexts tx;
        if (hasDesc) {
            tx.name = TkText(Il2CppCallPtrGetter(desc, "get_QuestName"));
            tx.desc = TkText(Il2CppCallPtrGetter(desc, "get_QuestDescriptionText"));
        }
        it = tk_textCache.emplace(id, tx).first;
    }
    r.name = it->second.name.empty() ? TkPretty(id) : it->second.name;
    r.desc = it->second.desc;
    std::vector<std::pair<std::string, void*>> ts;
    TkDictEntries(Il2CppCallPtrGetter(q, "get_Tasks"), ts);
    for (auto& p : ts) {
        TkSub s; s.id = p.first; s.state = Il2CppCallIntGetter(p.second, "get_State");
        if (s.state == TK_TASK_DONE) r.done++;
        r.subs.push_back(s);
    }
    r.total = (int)r.subs.size();
    if (r.total == 0) r.total = 1;                         // quete sans tache lisible : 0/1 ou 1/1
    if (r.state == TK_ST_DONE) r.done = r.total;
    r.cat = TkCategory(r);                                 // apres les taches et les textes
    return true;
}

static void TkBuild() {
    if (tk_textLang != selectedLanguage) { tk_textLang = selectedLanguage; tk_textCache.clear(); }
    std::vector<TkRow> rows;
    void* coll = TkCollection();
    if (coll) {
        std::vector<std::pair<std::string, void*>> es;
        TkDictEntries(*(void**)((char*)coll + tk_off_active), es);
        for (auto& p : es) { TkRow r; if (TkReadQuest(p.first, p.second, r)) rows.push_back(r); }
    } else if (poolMtx.try_lock()) {                        // repli : quetes vues par le hook get_State
        const std::vector<void*> pool = questPool;
        poolMtx.unlock();
        for (void* q : pool) {
            if (strcmp(TkClassName(q), "QuestModel") != 0) continue;
            const std::string id = IcnReadStr(Il2CppCallPtrGetter(q, "get_Id"));
            TkRow r;
            if (!id.empty() && TkReadQuest(id, q, r)) rows.push_back(r);
        }
    }
    // a faire d'abord, puis par nom
    std::sort(rows.begin(), rows.end(), [](const TkRow& a, const TkRow& b) {
        const bool ad = (a.state == TK_ST_DONE), bd = (b.state == TK_ST_DONE);
        if (ad != bd) return !ad;
        return a.name < b.name;
    });
    std::lock_guard<std::mutex> lk(tk_mtx);
    g_tkBack.swap(rows);
    g_tkReady = true;
}

static void* TkFindQuest(void* coll, const std::string& id) {
    if (coll) {
        std::vector<std::pair<std::string, void*>> es;
        TkDictEntries(*(void**)((char*)coll + tk_off_active), es);
        for (auto& p : es) if (p.first == id) return p.second;
        return nullptr;
    }
    if (!poolMtx.try_lock()) return nullptr;
    const std::vector<void*> pool = questPool;
    poolMtx.unlock();
    for (void* q : pool)
        if (strcmp(TkClassName(q), "QuestModel") == 0 && IcnReadStr(Il2CppCallPtrGetter(q, "get_Id")) == id) return q;
    return nullptr;
}

#define TK_STATUS(id, ok) do { tk_statusId = (id); tk_statusOk = (ok); tk_statusSeq++; } while (0)

static void TkApply() {
    const std::string id = tk_pendId;
    void* coll = TkCollection();
    void* q = TkFindQuest(coll, id);
    if (!q) { TK_STATUS(TR(tk_fail_msg), false); return; }
    if (tk_pend == 1) {                                     // COMPLETER
        const bool ok = Il2CppInvokeSafe0(q, "ForceComplete");
        const bool done = Il2CppCallIntGetter(q, "get_State") == TK_ST_DONE;
        IbResync();
        if (ok && done) TK_STATUS(TR(tk_done_msg), true);
        else            TK_STATUS(TR(tk_fail_msg), false);
        return;
    }
    // RESET : toutes les taches de la quete repartent de zero.
    std::vector<std::pair<std::string, void*>> ts;
    TkDictEntries(Il2CppCallPtrGetter(q, "get_Tasks"), ts);
    void* arr = Il2CppCreateArray("mscorlib.dll", "System", "String", ts.size());
    if (arr) {
        void** data = (void**)((char*)arr + 0x20);          // donnees d'un tableau il2cpp
        for (size_t i = 0; i < ts.size(); i++) data[i] = (void*)Il2CppString::Create(ts[i].first.c_str());
    }
    bool ok = false;
    if (coll && arr) {                                      // 1) voie officielle de la collection
        void* pr[2] = { (void*)Il2CppString::Create(id.c_str()), arr };
        bool inv = false;
        void* r = Il2CppInvokeSafeRet(coll, "RestartQuest", 2, pr, &inv);
        ok = inv && r && IcnUnboxBool(r);
    }
    if (!ok && arr) {                                       // 2) la quete elle-meme
        void* pr[1] = { arr };
        Il2CppInvokeSafeRet(q, "Restart", 1, pr, &ok);
    }
    if (!ok && !ts.empty()) {                               // 3) tache par tache
        ok = true;
        for (auto& t : ts) ok &= Il2CppInvokeSafe0(t.second, "Reset");
    }
    IbResync();
    if (ok) TK_STATUS(TR(tk_reset_msg), true);
    else    TK_STATUS(TR(tk_fail_msg), false);
}

static void TkTick() {
    TkResolve();
    if (tk_pend) {
        tk_working = true;
        TkApply();
        tk_pend = 0;
        tk_want = true;
    }
    static int s_poll = 0;
    if (tk_want || (++s_poll % 90) == 0) { tk_want = false; TkBuild(); }   // ~1,5 s : progression a jour
    tk_working = false;
}
void TasksGameTick() { if (!tk_init) return; TkTick(); }

// ─────────────────────────────────────────────────────────────────────
//  UI (thread de rendu, snapshot uniquement)
// ─────────────────────────────────────────────────────────────────────
static const ImU32 TK_ORANGE = IM_COL32(255, 140, 40, 255);

static const char* TkCatIcon(int c) {
    switch (c) {
        case TK_CAT_MAIN:   return ICON_FA_FLAG;
        case TK_CAT_SIDE:   return ICON_FA_COMPASS;
        case TK_CAT_EVENT:  return ICON_FA_CALENDAR_DAYS;
        case TK_CAT_DAILY:  return ICON_FA_CLOCK;
        default:            return ICON_FA_HOUSE;
    }
}
static const char* TkCatName(int c) {
    switch (c) {
        case TK_CAT_MAIN:   return TR(tk_main);
        case TK_CAT_SIDE:   return TR(tk_side);
        case TK_CAT_EVENT:  return TR(tk_event);
        case TK_CAT_DAILY:  return TR(tk_daily);
        default:            return TR(tk_settle);
    }
}
static ImU32 TkAccent(int c) { return c == TK_CAT_SETTLE ? TK_ORANGE : ZukeBR::kRedLight; }
static const char* TkStateName(int st) {
    switch (st) {
        case TK_ST_DONE:     return TR(tk_st_done);
        case TK_ST_FAILED:   return TR(tk_st_failed);
        case TK_ST_PROGRESS: return TR(tk_st_progress);
        default:             return TR(tk_st_ready);
    }
}
static bool TkBusy() { return tk_pend != 0 || tk_working.load(); }

// Pastille de type : icone + nom, couleur de la categorie.
static void TkTypePill(ImDrawList* dl, ImVec2 p, float w, float h, int cat) {
    using namespace ZukeBR;
    const float s = S();
    const ImU32 ac = TkAccent(cat);
    dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), cat == TK_CAT_SETTLE ? IM_COL32(60, 30, 8, 235) : IM_COL32(52, 9, 16, 235), 8.0f * s);
    dl->AddRect(p, ImVec2(p.x + w, p.y + h), WithAlpha(ac, 0.8f), 8.0f * s, 0, 1.0f);
    char t[64]; snprintf(t, sizeof(t), "%s  %s", TkCatIcon(cat), TkCatName(cat));
    const float fs = ImGui::GetFontSize();
    TextAt(dl, ImVec2(p.x + 10.0f * s, p.y + (h - fs * 0.88f) * 0.5f), ac, t, p.x + w - 6.0f * s, 0.88f);
}

// En-tete de section : bandeau degrade, icone, TITRE, sous-titre, "N tarefas".
static void TkSection(const char* icon, const char* title, const char* sub, int n, ImU32 ac) {
    using namespace ZukeBR;
    const float s = S();
    const float h = 60.0f * s;
    const ImVec2 a = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    ImGui::Dummy(ImVec2(w, h));
    const ImVec2 b(a.x + w, a.y + h);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 dark = (ac == TK_ORANGE) ? IM_COL32(90, 40, 8, 235) : IM_COL32(90, 10, 18, 235);
    dl->AddRectFilledMultiColor(a, b, dark, IM_COL32(20, 8, 12, 225), IM_COL32(20, 8, 12, 225), dark);
    dl->AddRect(a, b, WithAlpha(ac, 0.75f), 0.0f, 0, 1.2f);
    ImFont* f = ImGui::GetFont();
    const float fs = ImGui::GetFontSize();
    const float is = fs * 1.6f;
    const ImVec2 isz = f->CalcTextSizeA(is, FLT_MAX, 0.0f, icon);
    dl->AddText(f, is, ImVec2(a.x + 14.0f * s, (a.y + b.y - isz.y) * 0.5f), ac, icon);
    char badge[48]; snprintf(badge, sizeof(badge), TR(tk_n_tasks), n);
    const ImVec2 bs = ImGui::CalcTextSize(badge);
    const float bw = bs.x + 20.0f * s, bh = bs.y + 8.0f * s;
    const ImVec2 bp(b.x - 12.0f * s - bw, a.y + (h - bh) * 0.5f);
    dl->AddRectFilled(bp, ImVec2(bp.x + bw, bp.y + bh), IM_COL32(26, 10, 15, 240), 8.0f * s);
    dl->AddRect(bp, ImVec2(bp.x + bw, bp.y + bh), WithAlpha(ac, 0.7f), 8.0f * s, 0, 1.0f);
    dl->AddText(ImVec2(bp.x + 10.0f * s, bp.y + 4.0f * s), kText, badge);
    const float tx = a.x + 24.0f * s + ImMax(isz.x, is);
    TextAt(dl, ImVec2(tx, a.y + 8.0f * s), ac, title, bp.x - 8.0f * s, 1.22f);
    TextAt(dl, ImVec2(tx, a.y + 12.0f * s + fs * 1.22f), kMuted, sub, bp.x - 8.0f * s, 0.85f);
}

// Ligne de quete : [icone] titre / description ... [type] [x/y] [Completer|Reset]
// Deux zones tactiles cote a cote (ligne | bouton) : aucun chevauchement.
// Retour : 1 = ligne touchee (ouvrir la fiche), 2 = completer, 3 = reset.
static int TkRowWidget(const TkRow& r, bool sel, bool busy) {
    using namespace ZukeBR;
    const float s = S();
    const float h = 56.0f * s;
    const ImVec2 a = ImGui::GetCursorScreenPos();
    const float w = ImMax(ImGui::GetContentRegionAvail().x, 120.0f * s);
    const bool done = (r.state == TK_ST_DONE);
    char bl[96];
    if (done) snprintf(bl, sizeof(bl), ICON_FA_ROTATE_LEFT "  %s###tkrow_rs", TR(tk_reset));
    else      snprintf(bl, sizeof(bl), ICON_FA_BOLT "  %s###tkrow_cp", TR(cb_complete));
    const float btnW = ImMax(118.0f * s, ImGui::CalcTextSize(bl, ImGui::FindRenderedTextEnd(bl)).x + 30.0f * s);
    const float rowW = w - btnW - 10.0f * s;
    const bool rowClick = ImGui::InvisibleButton("##tkrow", ImVec2(rowW, h));
    const bool hover = ImGui::IsItemHovered();
    const ImU32 ac = TkAccent(r.cat);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 b(a.x + w, a.y + h);
    dl->AddRectFilled(a, b, sel ? (r.cat == TK_CAT_SETTLE ? IM_COL32(70, 32, 8, 238) : IM_COL32(80, 11, 19, 238))
                              : hover ? IM_COL32(40, 12, 19, 236) : IM_COL32(18, 8, 12, 222), 8.0f * s);
    dl->AddRect(a, b, sel ? ac : IM_COL32(70, 16, 22, 170), 8.0f * s, 0, sel ? 1.6f : 1.0f);
    // icone de categorie
    ImFont* f = ImGui::GetFont();
    const float fs = ImGui::GetFontSize();
    const float is = fs * 1.35f;
    const ImVec2 isz = f->CalcTextSizeA(is, FLT_MAX, 0.0f, TkCatIcon(r.cat));
    dl->AddText(f, is, ImVec2(a.x + 14.0f * s + (is - isz.x) * 0.5f, (a.y + b.y - isz.y) * 0.5f), done ? kMuted : ac, TkCatIcon(r.cat));
    // colonnes de droite (dans la zone ligne) : type, progression
    const bool showType = rowW >= 470.0f * s;
    const float progW = 58.0f * s, typeW = showType ? 124.0f * s : 0.0f;
    const float xEnd = a.x + rowW;
    char pr[24]; snprintf(pr, sizeof(pr), "%d/%d", r.done, r.total);
    const ImVec2 ps = ImGui::CalcTextSize(pr);
    dl->AddText(ImVec2(xEnd - progW + (progW - ps.x) * 0.5f, (a.y + b.y - ps.y) * 0.5f), done ? ImGui::ColorConvertFloat4ToU32(ColGood()) : kText, pr);
    if (showType) TkTypePill(dl, ImVec2(xEnd - progW - typeW - 4.0f * s, a.y + (h - 30.0f * s) * 0.5f), typeW, 30.0f * s, r.cat);
    // titre + description
    const float tx = a.x + 24.0f * s + is;
    const float maxX = xEnd - progW - typeW - 12.0f * s;
    TextAt(dl, ImVec2(tx, a.y + 7.0f * s), done ? kMuted : kText, r.name.c_str(), maxX);
    const char* d = !r.desc.empty() ? r.desc.c_str() : (done ? TR(tk_st_done) : r.id.c_str());
    TextAt(dl, ImVec2(tx, a.y + 10.0f * s + fs), kMuted, d, maxX, 0.85f);
    // bouton d'action
    ImGui::SameLine(0.0f, 10.0f * s);
    ImGui::SetCursorScreenPos(ImVec2(a.x + rowW + 10.0f * s, a.y + (h - (ImGui::GetFrameHeight() + 10.0f * s)) * 0.5f));
    const bool act = Btn(bl, ImVec2(btnW, ImGui::GetFrameHeight() + 10.0f * s), done ? BTN_SECONDARY : BTN_PRIMARY, !busy);
    ImGui::SetCursorScreenPos(ImVec2(a.x, b.y));
    ImGui::Dummy(ImVec2(w, 0.0f));
    if (act) return done ? 3 : 2;
    if (rowClick) return 1;
    return 0;
}

static void TkRequest(const TkRow& r, int kind) {
    if (TkBusy()) return;
    snprintf(tk_pendId, sizeof(tk_pendId), "%s", r.id.c_str());
    tk_pend = kind;
}

// ── Colonne gauche : sections + lignes ──
static void TkListPanel(const std::vector<const TkRow*>& vis, float h) {
    using namespace ZukeBR;
    const bool busy = TkBusy();
    BeginList("##tk_list", ImVec2(0.0f, h));
    struct Sec { const char* icon; const char* title; const char* sub; ImU32 ac; };
    const Sec secs[3] = {
        { ICON_FA_EARTH_AMERICAS, TR(tk_sec_world),  TR(tk_sec_world_sub),  kRedLight },
        { ICON_FA_CLOCK,          TR(tk_sec_daily),  TR(tk_sec_daily_sub),  kRedLight },
        { ICON_FA_HOUSE,          TR(tk_sec_settle), TR(tk_sec_settle_sub), TK_ORANGE },
    };
    int shown = 0;
    for (int si = 0; si < 3; si++) {
        std::vector<const TkRow*> rows;
        for (const TkRow* r : vis) {
            const int sec = (r->cat == TK_CAT_DAILY) ? 1 : (r->cat == TK_CAT_SETTLE ? 2 : 0);
            if (sec == si) rows.push_back(r);
        }
        if (rows.empty()) continue;
        if (shown++) ImGui::Spacing();
        TkSection(secs[si].icon, secs[si].title, secs[si].sub, (int)rows.size(), secs[si].ac);
        for (const TkRow* r : rows) {
            ImGui::PushID(r->id.c_str());
            const int hit = TkRowWidget(*r, r->id == tk_sel, busy);
            if (hit == 1) tk_sel = r->id;
            else if (hit == 2) { tk_sel = r->id; TkRequest(*r, 1); }
            else if (hit == 3) { tk_sel = r->id; TkRequest(*r, 2); }
            ImGui::PopID();
        }
    }
    if (!shown) Note(g_tkRows.empty() ? TR(tk_none) : TR(bp_none));
    EndList();
}

// ── Colonne droite : fiche de la quete ──
static void TkDetailPanel(const TkRow* r, float h) {
    using namespace ZukeBR;
    const float s = S();
    const bool busy = TkBusy();
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::BeginChild("##tk_detscroll", ImVec2(0.0f, h), false);
    ImGui::PopStyleColor();
    BeginBox("##tk_det", 1);
    if (!r) {
        Note(TR(tk_pick));
        EndBox();
        ImGui::EndChild();
        return;
    }
    const ImU32 ac = TkAccent(r->cat);
    const bool done = (r->state == TK_ST_DONE);
    // icone + titre + type
    {
        const float big = 58.0f * s;
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(p, ImVec2(p.x + big, p.y + big), IM_COL32(30, 10, 14, 240), 12.0f * s);
        dl->AddRect(p, ImVec2(p.x + big, p.y + big), ac, 12.0f * s, 0, 1.6f);
        ImFont* f = ImGui::GetFont();
        const float is = big * 0.5f;
        const ImVec2 isz = f->CalcTextSizeA(is, FLT_MAX, 0.0f, TkCatIcon(r->cat));
        dl->AddText(f, is, ImVec2(p.x + (big - isz.x) * 0.5f, p.y + (big - isz.y) * 0.5f), ac, TkCatIcon(r->cat));
        ImGui::Dummy(ImVec2(big, big));
        ImGui::SameLine(0.0f, 14.0f * s);
        ImGui::BeginGroup();
        ImGui::SetWindowFontScale(1.2f);
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextColored(ColText(), "%s", r->name.c_str());
        ImGui::PopTextWrapPos();
        ImGui::SetWindowFontScale(1.0f);
        const ImVec2 pp = ImGui::GetCursorScreenPos();
        ImGui::Dummy(ImVec2(150.0f * s, 28.0f * s));
        TkTypePill(dl, pp, 150.0f * s, 28.0f * s, r->cat);
        ImGui::EndGroup();
    }
    ImGui::Spacing();
    Note(!r->desc.empty() ? r->desc.c_str() : TR(tk_nodesc));
    RowSeparator();
    // progression
    {
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ColText(), "%s", TR(tk_progress));
        char pr[24]; snprintf(pr, sizeof(pr), "%d/%d", r->done, r->total);
        ImGui::SetWindowFontScale(1.25f);
        const float pw = ImGui::CalcTextSize(pr).x;
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - pw));
        ImGui::TextColored(done ? ColGood() : ColText(), "%s", pr);
        ImGui::SetWindowFontScale(1.0f);
        const ImVec2 a = ImGui::GetCursorScreenPos();
        const float w = ImGui::GetContentRegionAvail().x, bh = 10.0f * s;
        ImGui::Dummy(ImVec2(w, bh));
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(a, ImVec2(a.x + w, a.y + bh), IM_COL32(40, 20, 26, 240), bh * 0.5f);
        const float frac = r->total > 0 ? ImClamp((float)r->done / (float)r->total, 0.0f, 1.0f) : 0.0f;
        if (frac > 0.0f) dl->AddRectFilled(a, ImVec2(a.x + w * frac, a.y + bh), ac, bh * 0.5f);
        dl->AddRect(a, ImVec2(a.x + w, a.y + bh), IM_COL32(110, 18, 26, 200), bh * 0.5f, 0, 1.0f);
    }
    // etapes (taches de la quete)
    if (!r->subs.empty()) {
        ImGui::Spacing();
        ImGui::TextColored(ColText(), ICON_FA_LIST_CHECK "  %s", TR(tk_steps));
        for (const TkSub& t : r->subs) {
            const bool ok = (t.state == TK_TASK_DONE) || done;
            const std::string nm = Ellipsize(TkPretty(t.id).c_str(), ImGui::GetContentRegionAvail().x - 30.0f * s);
            ImGui::TextColored(ok ? ColGood() : ColMuted(), "%s  %s", ok ? ICON_FA_CIRCLE_CHECK : ICON_FA_CIRCLE, nm.c_str());
        }
    }
    RowSeparator();
    // type + etat
    {
        ImGui::TextColored(ColMuted(), "%s", TR(tk_type));
        ImGui::SameLine(ImGui::GetContentRegionAvail().x * 0.55f);
        ImGui::TextColored(ColMuted(), "%s", TR(tk_status));
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(ac), "%s  %s", TkCatIcon(r->cat), TkCatName(r->cat));
        ImGui::SameLine(ImGui::GetContentRegionAvail().x * 0.55f + ImGui::GetStyle().WindowPadding.x * 0.0f);
        ImGui::TextColored(done ? ColGood() : (r->state == TK_ST_FAILED ? ColBad() : ColText()), "%s", TkStateName(r->state));
    }
    ImGui::Spacing();
    {
        const char* info = r->cat == TK_CAT_MAIN ? TR(tk_info_main) : r->cat == TK_CAT_SIDE ? TR(tk_info_side) :
                           r->cat == TK_CAT_EVENT ? TR(tk_info_event) : r->cat == TK_CAT_DAILY ? TR(tk_info_daily) : TR(tk_info_settle);
        BeginBox("##tk_info", 0, 10.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, ColMuted());
        ImGui::TextWrapped(ICON_FA_CIRCLE_INFO "  %s", info);
        ImGui::PopStyleColor();
        EndBox();
    }
    ImGui::Spacing();
    char cl[96]; snprintf(cl, sizeof(cl), ICON_FA_BOLT "  %s###tkdet_cp", TR(tk_complete_task));
    if (Btn(cl, ImVec2(-1.0f, 46.0f * s), BTN_PRIMARY, !busy && !done)) TkRequest(*r, 1);
    char rl[96]; snprintf(rl, sizeof(rl), ICON_FA_ROTATE_LEFT "  %s###tkdet_rs", TR(tk_reset_task));
    if (Btn(rl, ImVec2(-1.0f, 42.0f * s), BTN_SECONDARY, !busy)) TkRequest(*r, 2);
    Note(TR(tk_reset_note));
    if (busy) ImGui::TextColored(ColWarn(), "%s", TR(bp_processing));
    EndBox();
    ImGui::EndChild();
}

void DrawTasksPage() {
    using namespace ZukeBR;
    ImGui::PushID("ldoe_tasks");
    if (!tk_init) { tk_init = true; tk_want = true; }
    if (g_tkReady) { std::lock_guard<std::mutex> lk(tk_mtx); g_tkRows = g_tkBack; g_tkReady = false; }
    if (tk_statusSeq != tk_statusSeen) {
        tk_statusSeen = tk_statusSeq;
        if (tk_statusId) ShowToast(tk_statusId, tk_statusOk);
    }
    const float s = S();
    const float sp = ImGui::GetStyle().ItemSpacing.x;

    int cnt[TK_CAT_N] = { 0, 0, 0, 0, 0 };
    for (const TkRow& r : g_tkRows) if (r.cat >= 0 && r.cat < TK_CAT_N) cnt[r.cat]++;

    // ── En-tete : "Task Manager" + sous-titre | recherche + rafraichir ──
    {
        const float W = ImGui::GetContentRegionAvail().x;
        const float bw = ImGui::GetFrameHeight() + 6.0f * s;
        const float searchW = ImMin(W * 0.40f, 440.0f * s);
        ImGui::BeginGroup();
        ImGui::SetWindowFontScale(1.6f);
        ImGui::TextColored(ColText(), "%s", TR(tk_title1));
        ImGui::SameLine(0.0f, 10.0f * s);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kRed), "%s", TR(tk_title2));
        ImGui::SetWindowFontScale(1.0f);
        ImGui::TextColored(ColMuted(), "%s", Ellipsize(TR(tk_sub), W - searchW - bw - 3.0f * sp).c_str());
        ImGui::EndGroup();
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - searchW - bw - sp));
        Search("###tksearch", tk_search, sizeof(tk_search), searchW, TR(tk_search_ph));
        ImGui::SameLine();
        if (IconBtn(ICON_FA_ARROWS_ROTATE "###tkref")) tk_want = true;
    }
    // ── Filtres : Tout + categories (avec compteurs) ──
    {
        static const int ids[6] = { TK_ALL, TK_CAT_MAIN, TK_CAT_SIDE, TK_CAT_EVENT, TK_CAT_DAILY, TK_CAT_SETTLE };
        static const char* const icons[6] = { ICON_FA_TABLE_CELLS_LARGE, ICON_FA_FLAG, ICON_FA_COMPASS,
                                              ICON_FA_CALENDAR_DAYS, ICON_FA_CLOCK, ICON_FA_HOUSE };
        char lb[6][64];
        snprintf(lb[0], sizeof(lb[0]), "%s (%d)", TR(tk_all), (int)g_tkRows.size());
        for (int i = 1; i < 6; i++) snprintf(lb[i], sizeof(lb[i]), "%s (%d)", TkCatName(ids[i]), cnt[ids[i]]);
        const char* const labels[6] = { lb[0], lb[1], lb[2], lb[3], lb[4], lb[5] };
        PagePills(ids, icons, labels, 6, &tk_filter);
    }

    // Lignes visibles (filtre + recherche nom / id)
    std::vector<const TkRow*> vis;
    for (const TkRow& r : g_tkRows) {
        if (tk_filter != TK_ALL && r.cat != tk_filter) continue;
        if (tk_search[0] && !IpContainsCI(r.name, tk_search) && !IpContainsCI(r.id, tk_search)) continue;
        vis.push_back(&r);
    }
    const TkRow* sel = nullptr;
    for (const TkRow& r : g_tkRows) if (r.id == tk_sel) { sel = &r; break; }
    if (!sel && !vis.empty()) { sel = vis[0]; tk_sel = sel->id; }   // premiere quete ouverte d'office

    // ── Liste | fiche (empilees si l'ecran est etroit) ──
    {
        const ImVec2 av = ImGui::GetContentRegionAvail();
        const bool wide = av.x >= 760.0f * s;
        const float h = ImMax(av.y - 4.0f, 380.0f * s);
        const float lw = wide ? floorf((av.x - sp) * 0.63f) : av.x;
        BeginColumn(lw);
        TkListPanel(vis, wide ? h : 420.0f * s);
        EndColumn();
        if (wide) ImGui::SameLine(0.0f, sp);
        BeginColumn(wide ? av.x - lw - sp : av.x);
        TkDetailPanel(sel, wide ? h : 560.0f * s);
        EndColumn();
    }
    ImGui::PopID();
}
