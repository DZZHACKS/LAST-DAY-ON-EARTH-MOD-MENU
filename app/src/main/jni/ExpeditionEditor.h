// =====================================================================
//  ExpeditionEditor.h — Controller MERCENAIRES / EXPEDITION (settlement/van).
//
//  Base sur le dump (Models.Model.Battler / Models.Model.Mercenaries) :
//    Mercenary (Models.Model.Mercenaries.Mercenary)
//       Grade @0x30 (IntProperty), ExperienceResource @0x28 (Resource=XP),
//       Description.Id = type (MacheteMan, MinigunWoman...), Grades[] = max grade
//    MercenaryToken (Models.Model.Mercenaries.Token)
//       _amount @0x28 (LongProperty)  -> jetons (5 types)
//    BattlerTransport (Models.Model.Battler.Transport.Data) = LE VAN
//       Grade @0x28 (IntProperty), GearScore
//    BattlerMission (Models.Model.Battler.BattlerData)
//       _completeTs @0x38 (LongProperty)  -> timer d'expedition
//
//  UI : chaque mercenaire a SA FICHE (page dediee, comme les chiens).
//    Liste -> Edit -> page : grade (-/+/SET/MAX), XP (field/MAX/RESET), GS.
//    + sections Tokens, Van, Missions.
//
//  Offsets de _value (Int/LongProperty) resolus via la CLASSE REELLE de
//  l'objet (Il2CppGetFieldOffsetFromObject). Image-agnostique.
//
//  Inclure APRES Languages.h, Globals.h, Toast.h, InboxAddItem.h, ValueEditor.h.
// =====================================================================
#pragma once

#include <vector>
#include <string>
#include <mutex>
#include <unordered_map>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include "AutoUpdate/Il2CppLiveness.h"

static const char* EX_NSBM  = "Models.Model.Battler.BattlerData";        // BattlerMission
static const char* EX_NSTR  = "Models.Model.Battler.Transport.Data";     // BattlerTransport
static const char* EX_NSMC  = "Models.Model.Mercenaries.Mercenary";      // Mercenary
static const char* EX_NSTK  = "Models.Model.Mercenaries.Token";          // MercenaryToken
static const char* EX_NSLT  = "Assets.Core.Models.ZombieContracts.ZombieExplorationContracts"; // daily loot
static const char* EX_NSIS  = "Assets.Core.Models.InventoryModels.InventoryStack";             // OverheatInventoryStack

// offsets (repli = dump ; resolus en AUTO via EXFieldOff)
static size_t ex_off_completeTs = 0;   // BattlerMission._completeTs (LongProperty)
static size_t ex_off_vanGrade   = 0;   // BattlerTransport.Grade     (IntProperty)
static size_t ex_off_mcGrade    = 0;   // Mercenary.Grade            (IntProperty)
static size_t ex_off_mcExp      = 0;   // Mercenary.ExperienceResource (Resource)
static size_t ex_off_mcDescGrd  = 0;   // MercenaryDescription.Grades[] (max grade)
static size_t ex_off_tkAmount   = 0;   // MercenaryToken._amount     (LongProperty)
static size_t ex_off_resetTs    = 0;   // ZombieExplorationContractsModel.ResetTs (double) = daily loot
static size_t ex_off_ohTemp     = 0;   // OverheatInventoryStack.Temperature (double)
static size_t ex_off_ohHot      = 0;   // OverheatInventoryStack.IsOverheat  (bool)

// toggle Features (non-static : reference depuis main.cpp)
bool g_noOverheat = false;
static volatile double g_exLootTs = 0.0;
static volatile int    g_exLootN  = 0;
static void* volatile  g_exLootModel = nullptr;

static bool          ex_init = false, ex_resolved = false;
static volatile bool ex_want = false;

// ── image discovery (cache) ──
static std::unordered_map<std::string, const char*> ex_imgCache;
static const char* EXImg(const char* ns, const char* cls) {
    std::string key = std::string(ns) + "|" + cls;
    auto it = ex_imgCache.find(key);
    if (it != ex_imgCache.end()) return it->second;
    const char* img = Il2CppFindImageOfClass(ns, cls);
    ex_imgCache[key] = img;
    return img;
}
static size_t EXFieldOff(const char* ns, const char* cls, const char* field, size_t fb) {
    const char* img = EXImg(ns, cls);
    if (!img) return fb;
    size_t o = Il2CppGetFieldOffset(img, ns, cls, field);
    return (o == (size_t)-1 || o < 0x10 || o > 0x400) ? fb : o;
}
static std::vector<void*> EXScan(const char* ns, const char* cls) {
    const char* img = EXImg(ns, cls);
    if (!img) return std::vector<void*>();
    return Il2CppFindObjects(img, ns, cls);
}

// ── lecture/ecriture d'une Property via _value (classe reelle) ──
static long long EXReadPropLong(void* prop) {
    if (!prop || (uintptr_t)prop < 0x10000) return 0;
    size_t o = Il2CppGetFieldOffsetFromObject(prop, "_value");
    if (o == (size_t)-1 || o > 0x100) return 0;
    return *(long long*)((char*)prop + o);
}
static int EXReadPropInt(void* prop) {
    if (!prop || (uintptr_t)prop < 0x10000) return 0;
    size_t o = Il2CppGetFieldOffsetFromObject(prop, "_value");
    if (o == (size_t)-1 || o > 0x100) return 0;
    return *(int*)((char*)prop + o);
}
static bool EXWritePropLong(void* prop, long long v) {
    if (!prop || (uintptr_t)prop < 0x10000) return false;
    size_t o = Il2CppGetFieldOffsetFromObject(prop, "_value");
    if (o == (size_t)-1 || o > 0x100) return false;
    *(long long*)((char*)prop + o) = v;
    return true;
}
static bool EXWritePropInt(void* prop, int v) {
    if (!prop || (uintptr_t)prop < 0x10000) return false;
    size_t o = Il2CppGetFieldOffsetFromObject(prop, "_value");
    if (o == (size_t)-1 || o > 0x100) return false;
    *(int*)((char*)prop + o) = v;
    return true;
}

// ── snapshots (jeu -> rendu) ──
struct ExMercRow  { void* model; std::string id; int grade; int maxGrade; double xp; };
struct ExTokenRow { void* model; std::string id; long long amount; };

static std::mutex ex_mtx;
static std::vector<ExMercRow>  g_exMerc,  g_exMercBack;
static std::vector<ExTokenRow> g_exTok,   g_exTokBack;
static volatile bool  g_exReady   = false;
static volatile int   g_exMissN   = 0;   // nb missions en cours
static volatile int   g_exVanGrade= -1;
static void* volatile g_exVanProp = nullptr;
static volatile float g_exVanGs   = 0.0f;
static volatile int   g_exVanN = 0, g_exMercN = 0, g_exTokN = 0;

// ── requetes (rendu -> jeu) ──
//  1=finish all missions, 2=set van grade, 3=set merc grade, 4=set merc xp,
//  5=MAX all merc grades, 6=MAX all merc xp, 7=set token amount, 8=MAX all tokens
static volatile int    ex_pend    = 0;
static volatile int    ex_qInt    = 0;
static volatile double ex_qDbl    = 0.0;
static volatile long long ex_qLong = 0;
static void* volatile  ex_qTarget = nullptr;

static const char*          ex_statusId  = nullptr;
static volatile int ex_statusSeq = 0;
static int          ex_statusSeen = 0;

// ── page fiche merc (comme les chiens) ──
static bool merc_page = false;
static char merc_selId[48] = "";
static char merc_gBuf[12]  = "";     // grade a saisir
static char merc_xBuf[16]  = "";     // xp a saisir

static void EXResolve() {
    if (ex_resolved) return;
    ex_resolved = true;
    ex_off_completeTs = EXFieldOff(EX_NSBM, "BattlerMission",   "_completeTs", 0x38);
    ex_off_vanGrade   = EXFieldOff(EX_NSTR, "BattlerTransport", "<Grade>k__BackingField", 0x28);
    ex_off_mcGrade    = EXFieldOff(EX_NSMC, "Mercenary",        "<Grade>k__BackingField", 0x30);
    ex_off_mcExp      = EXFieldOff(EX_NSMC, "Mercenary",        "<ExperienceResource>k__BackingField", 0x28);
    ex_off_tkAmount   = EXFieldOff(EX_NSTK, "MercenaryToken",   "_amount", 0x28);
    ex_off_mcDescGrd  = EXFieldOff("Models.Model.Mercenaries.Mercenary.Description",
                                   "MercenaryDescription", "<Grades>k__BackingField", 0x20);
    ex_off_resetTs    = EXFieldOff(EX_NSLT, "ZombieExplorationContractsModel", "<ResetTs>k__BackingField", 0x50);
    ex_off_ohTemp     = EXFieldOff(EX_NSIS, "OverheatInventoryStack", "<Temperature>k__BackingField", 0xD0);
    ex_off_ohHot      = EXFieldOff(EX_NSIS, "OverheatInventoryStack", "<IsOverheat>k__BackingField",  0xD8);
}

// ── Minigun No-Overheat : reset continu, SANS scanner le tas chaque frame ──
// Le scan du tas GC (Il2CppFindObjects) est TRES couteux -> il causait le freeze.
// On CACHE le(s) pointeur(s) de minigun (GC il2cpp = Boehm, non-deplacant : les
// pointeurs restent valides), on ecrit dessus chaque frame (quasi gratuit), et
// on re-scanne rarement (cache vide, ou ~toutes les 5s). La classe est verifiee
// a chaque ecriture -> jamais d'ecriture sur un objet libere/reutilise.
static std::vector<void*> g_ohCache;
static void* g_ohKlass = nullptr;
static int   g_ohTick  = 0;

void MinigunGameTick() {
    static bool g_ohPrev = false;
    if (!g_noOverheat) { g_ohPrev = false; return; }
    EXResolve();
    if (!g_ohPrev) g_ohTick = 600;   // vient d'etre active -> scan immediat
    g_ohPrev = true;

    // ecriture sur le cache (cheap) : chaque objet valide par sa CLASSE
    for (void* o : g_ohCache) {
        if (!o || (uintptr_t)o < 0x10000 || ((uintptr_t)o & 0x7)) continue;
        if (*(void**)o != g_ohKlass) continue;   // libere/reutilise -> on saute
        *(double*)((char*)o + ex_off_ohTemp) = 0.0;    // refroidi
        *(bool*)((char*)o + ex_off_ohHot)   = false;   // pas surchauffe
    }

    // re-scan (heap walk COUTEUX) periodique SEULEMENT (~10s), jamais chaque frame.
    // (avant : "g_ohCache.empty() || ..." scannait chaque frame si pas de minigun)
    if (++g_ohTick >= 600) {
        g_ohTick = 0;
        g_ohCache = EXScan(EX_NSIS, "OverheatInventoryStack");
        g_ohKlass = nullptr;
        for (void* o : g_ohCache)
            if (o && (uintptr_t)o > 0x10000) { g_ohKlass = *(void**)o; break; }
    }
}

// nb de grades d'un merc (longueur du tableau Description.Grades) -> max grade
static int EXMercMaxGrade(void* merc) {
    void* desc = Il2CppCallPtrGetter(merc, "get_Description");
    if (!desc || (uintptr_t)desc < 0x10000) return 0;
    void* arr = *(void**)((char*)desc + ex_off_mcDescGrd);
    if (!arr || (uintptr_t)arr < 0x10000) return 0;
    int n = *(int*)((char*)arr + 0x18);           // il2cpp array : length @ +0x18
    return (n > 0 && n < 1000) ? n : 0;
}

// ── scan (thread du jeu) ──
static void EXFind() {
    std::vector<ExMercRow>  merc;
    std::vector<ExTokenRow> tok;

    // missions (juste le compteur + on ecrira dessus a l'apply)
    g_exMissN = (int)EXScan(EX_NSBM, "BattlerMission").size();

    // van
    std::vector<void*> vans = EXScan(EX_NSTR, "BattlerTransport");
    g_exVanN = (int)vans.size();
    int vg = -1; void* vprop = nullptr; float vgs = 0.0f;
    for (void* v : vans) {
        if (!v || (uintptr_t)v < 0x10000) continue;
        void* gp = *(void**)((char*)v + ex_off_vanGrade);
        int g = EXReadPropInt(gp);
        if (g > vg) { vg = g; vprop = gp; vgs = Il2CppCallFloatGetter(v, "get_GearScore"); }
    }
    g_exVanGrade = vg; g_exVanProp = vprop; g_exVanGs = vgs;

    // mercenaires
    std::vector<void*> mcs = EXScan(EX_NSMC, "Mercenary");
    g_exMercN = (int)mcs.size();
    for (void* mc : mcs) {
        if (!mc || (uintptr_t)mc < 0x10000) continue;
        ExMercRow r; r.model = mc;
        void* desc = Il2CppCallPtrGetter(mc, "get_Description");
        r.id    = desc ? IBReadStr(Il2CppCallPtrGetter(desc, "get_Id")) : std::string();
        if (r.id.empty()) r.id = "merc";
        r.grade    = EXReadPropInt(*(void**)((char*)mc + ex_off_mcGrade));
        r.maxGrade = EXMercMaxGrade(mc);
        void* xr = *(void**)((char*)mc + ex_off_mcExp);
        r.xp    = xr ? Il2CppCallDoubleGetter(xr, "GetAmount") : 0.0;
        merc.push_back(r);
    }

    // tokens
    std::vector<void*> tks = EXScan(EX_NSTK, "MercenaryToken");
    g_exTokN = (int)tks.size();
    for (void* tk : tks) {
        if (!tk || (uintptr_t)tk < 0x10000) continue;
        ExTokenRow r; r.model = tk;
        void* desc = Il2CppCallPtrGetter(tk, "get_Description");
        r.id     = desc ? IBReadStr(Il2CppCallPtrGetter(desc, "get_Id")) : std::string("token");
        r.amount = EXReadPropLong(*(void**)((char*)tk + ex_off_tkAmount));
        tok.push_back(r);
    }

    // daily loot (expeditions classiques : ResetTs = "loot refresh in ...")
    std::vector<void*> loot = EXScan(EX_NSLT, "ZombieExplorationContractsModel");
    g_exLootN = (int)loot.size();
    g_exLootModel = nullptr; g_exLootTs = 0.0;
    for (void* l : loot) {
        if (l && (uintptr_t)l > 0x10000) {
            g_exLootModel = l;
            g_exLootTs = *(double*)((char*)l + ex_off_resetTs);
            break;
        }
    }

    std::lock_guard<std::mutex> lk(ex_mtx);
    g_exMercBack.swap(merc); g_exTokBack.swap(tok);
    g_exReady = true;
}

static void EXApply() {
    bool ok = true;
    if (ex_pend == 1) {                 // terminer TOUTES les expeditions
        int n = 0;
        std::vector<void*> ms = EXScan(EX_NSBM, "BattlerMission");
        for (void* m : ms)
            if (m && (uintptr_t)m > 0x10000 && EXWritePropLong(*(void**)((char*)m + ex_off_completeTs), 1)) n++;
        ok = (n > 0);
    } else if (ex_pend == 2) {          // grade du van
        ok = ex_qTarget && EXWritePropInt(ex_qTarget, ex_qInt);
    } else if (ex_pend == 3) {          // grade d'un merc
        ok = ex_qTarget && EXWritePropInt(ex_qTarget, ex_qInt);
    } else if (ex_pend == 4) {          // xp d'un merc (double ecriture robuste)
        ok = ex_qTarget && VESetResource(ex_qTarget, ex_qDbl, nullptr);
    } else if (ex_pend == 5) {          // MAX grade sur tous les mercs
        int n = 0;
        for (auto& r : g_exMerc) {
            void* mc = r.model;
            int g = r.maxGrade > 0 ? r.maxGrade : ex_qInt;
            if (mc && (uintptr_t)mc > 0x10000 && EXWritePropInt(*(void**)((char*)mc + ex_off_mcGrade), g)) n++;
        }
        ok = (n > 0);
    } else if (ex_pend == 6) {          // MAX xp sur tous les mercs (double ecriture)
        int n = 0;
        for (auto& r : g_exMerc) {
            void* xr = r.model ? *(void**)((char*)r.model + ex_off_mcExp) : nullptr;
            if (xr && VESetResource(xr, ex_qDbl, nullptr)) n++;
        }
        ok = (n > 0);
    } else if (ex_pend == 7) {          // montant d'un token
        ok = ex_qTarget && EXWritePropLong(ex_qTarget, ex_qLong);
    } else if (ex_pend == 8) {          // MAX tous les tokens
        int n = 0;
        for (auto& r : g_exTok)
            if (r.model && (uintptr_t)r.model > 0x10000 &&
                EXWritePropLong(*(void**)((char*)r.model + ex_off_tkAmount), ex_qLong)) n++;
        ok = (n > 0);
    } else if (ex_pend == 9) {          // daily loot : ResetTs -> passe = refresh
        if (g_exLootModel && (uintptr_t)g_exLootModel > 0x10000) {
            *(double*)((char*)g_exLootModel + ex_off_resetTs) = 1.0;
            ok = true;
        } else ok = false;
    }
    ex_statusId = ok ? TR(ve_done) : TR(ve_failed); ex_statusSeq++;
}

static void EXTick() {
    EXResolve();
    if (ex_pend) { EXApply(); ex_pend = 0; ex_want = true; return; }
    if (ex_want) { ex_want = false; EXFind(); }
}
void ExpeditionEditorGameTick() { if (!ex_init) return; EXTick(); }

// ─────────────────────────────────────────────────────────────────────
//  Fiche d'un mercenaire (page dediee, ouverte par Edit ; retour = <)
// ─────────────────────────────────────────────────────────────────────
static void DrawMercDetail(const ExMercRow* cur, float sc) {
    const ImVec4 ORANGE(1.0f,0.80f,0.30f,1.0f), GOLD(1.0f,0.80f,0.35f,1.0f),
                 CYAN(0.45f,0.80f,1.0f,1.0f), GREY(0.6f,0.6f,0.6f,1.0f);

    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.30f,0.30f,0.38f,1.0f));
    bool back = ImGui::Button(" <  ###excb", ImVec2(54 * sc, 30 * sc));
    ImGui::PopStyleColor();
    if (back) { merc_page = false; return; }
    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_DOWNLOAD "###excr", ImVec2(40 * sc, 30 * sc))) ex_want = true;
    if (ex_pend) { ImGui::SameLine(); ImGui::TextColored(ORANGE, "%s", TR(bp_processing)); }

    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.07f,0.025f,0.04f,0.90f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 10.0f * sc);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12 * sc, 10 * sc));
    ImGui::BeginChild("##mercpage", ImVec2(0, 0), true);

    ImGui::SetWindowFontScale(1.25f);
    ImGui::TextColored(GOLD, "%s", cur->id.c_str());
    ImGui::SetWindowFontScale(1.0f);
    ImGui::TextColored(GOLD, "%s %d / %d", TR(ex_grade), cur->grade, cur->maxGrade);
    ImGui::SameLine(); ImGui::TextColored(CYAN, "|  XP %.0f", cur->xp);
    ImGui::Separator(); ImGui::Spacing();

    // — GRADE : -/+ / field / SET / MAX —
    ImGui::TextColored(ORANGE, "%s", TR(ex_grade)); ImGui::SameLine(100 * sc);
    void* gp = *(void**)((char*)cur->model + ex_off_mcGrade);
    if (ImGui::Button("-##mg", ImVec2(30 * sc, 0)) && cur->grade > 0 && ex_pend == 0) {
        ex_qTarget = gp; ex_qInt = cur->grade - 1; ex_pend = 3;
    }
    ImGui::SameLine(); ImGui::TextColored(GOLD, " %d ", cur->grade); ImGui::SameLine();
    if (ImGui::Button("+##mg", ImVec2(30 * sc, 0)) && ex_pend == 0) {
        ex_qTarget = gp; ex_qInt = cur->grade + 1; ex_pend = 3;
    }
    ImGui::SameLine();
    IBNumericField("mgf", merc_gBuf, sizeof(merc_gBuf), 70 * sc);
    ImGui::SameLine();
    char gb[40]; snprintf(gb, sizeof(gb), "%s###mgset", TR(ve_set));
    if (ImGui::Button(gb, ImVec2(64 * sc, 0)) && merc_gBuf[0] && ex_pend == 0) {
        ex_qTarget = gp; ex_qInt = atoi(merc_gBuf); ex_pend = 3;
    }
    ImGui::SameLine();
    if (ImGui::Button("MAX###mgmax", ImVec2(60 * sc, 0)) && ex_pend == 0) {
        ex_qTarget = gp; ex_qInt = cur->maxGrade > 0 ? cur->maxGrade : 10; ex_pend = 3;
    }

    // — XP : field / MAX / RESET —
    ImGui::Spacing();
    ImGui::TextColored(ORANGE, "XP"); ImGui::SameLine(100 * sc);
    void* xr = *(void**)((char*)cur->model + ex_off_mcExp);
    IBNumericField("mxf", merc_xBuf, sizeof(merc_xBuf), 130 * sc);
    ImGui::SameLine();
    char xb[40]; snprintf(xb, sizeof(xb), "%s###mxset", TR(ve_set));
    if (ImGui::Button(xb, ImVec2(64 * sc, 0)) && merc_xBuf[0] && ex_pend == 0) {
        ex_qTarget = xr; ex_qDbl = atof(merc_xBuf); ex_pend = 4;
    }
    ImGui::SameLine();
    if (ImGui::Button("MAX###mxmax", ImVec2(60 * sc, 0)) && ex_pend == 0) {
        ex_qTarget = xr; ex_qDbl = 1e9; ex_pend = 4;
    }
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.55f,0.20f,0.20f,1.0f));
    if (ImGui::Button("RESET###mxrst", ImVec2(64 * sc, 0)) && ex_pend == 0) {
        ex_qTarget = xr; ex_qDbl = 0.0; ex_pend = 4;
    }
    ImGui::PopStyleColor();

    ImGui::Spacing(); ImGui::Separator();
    ImGui::TextColored(GREY, "%s", TR(ve_srvnote));

    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
}

// ─────────────────────────────────────────────────────────────────────
//  UI — "Mercenaries"
// ─────────────────────────────────────────────────────────────────────
void DrawExpeditionEditor() {
    ImGui::PushID("ldoe_exp");
    if (!ex_init) { ex_init = true; ex_want = true; }
    if (g_exReady) {
        std::lock_guard<std::mutex> lk(ex_mtx);
        g_exMerc = g_exMercBack; g_exTok = g_exTokBack; g_exReady = false;
    }
    if (ex_statusSeq != ex_statusSeen) {
        ex_statusSeen = ex_statusSeq;
        if (ex_statusId != nullptr) ShowToast(ex_statusId, true);
    }

    const ImVec4 ORANGE(1.0f,0.80f,0.30f,1.0f), GREY(0.6f,0.6f,0.6f,1.0f),
                 GOLD(1.0f,0.80f,0.35f,1.0f), CYAN(0.45f,0.80f,1.0f,1.0f);
    float sc = g_MenuScale;

    // ── PAGE FICHE MERC (comme les chiens) ──
    if (merc_page) {
        const ExMercRow* cur = nullptr;
        for (const ExMercRow& r : g_exMerc) if (r.id == merc_selId) { cur = &r; break; }
        if (!cur) merc_page = false;
        else { DrawMercDetail(cur, sc); ImGui::PopID(); return; }
    }

    ImGui::TextColored(ORANGE, "%s", TR(ex_title));
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f,0.45f,0.85f,1.0f));
    if (ImGui::Button(ICON_FA_DOWNLOAD "  Refresh###exref", ImVec2(0, 26 * sc))) ex_want = true;
    ImGui::PopStyleColor();
    ImGui::TextDisabled("miss=%d van=%d merc=%d tok=%d loot=%d", g_exMissN, g_exVanN, g_exMercN, g_exTokN, g_exLootN);
    ImGui::TextColored(ImVec4(0.9f,0.6f,0.3f,1.0f), "%s", TR(ve_srvnote));

    // ═══ Missions ═══
    ImGui::Separator();
    ImGui::TextColored(GOLD, "%s (%d)", TR(ex_missions), g_exMissN);
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f,0.55f,0.30f,1.0f));
    if (ImGui::Button(TR(ex_finish), ImVec2(0, 0)) && ex_pend == 0) ex_pend = 1;
    ImGui::PopStyleColor();

    // ═══ Van ═══
    ImGui::Separator();
    ImGui::TextColored(GOLD, "%s", TR(ex_van));
    if (g_exVanGrade < 0) {
        ImGui::SameLine(); ImGui::TextColored(GREY, "- %s", TR(ex_novan));
    } else {
        ImGui::SameLine(); ImGui::TextColored(GOLD, "%s %d", TR(ex_grade), g_exVanGrade);
        ImGui::SameLine(); ImGui::TextColored(CYAN, "GS %.0f", (double)g_exVanGs);
        static char vbuf[12] = "";
        IBNumericField("exvan", vbuf, sizeof(vbuf), 90 * sc);
        ImGui::SameLine();
        char vb[40]; snprintf(vb, sizeof(vb), "%s###exvanset", TR(ve_set));
        if (ImGui::Button(vb, ImVec2(64 * sc, 0)) && vbuf[0] && g_exVanProp && ex_pend == 0) {
            ex_qTarget = g_exVanProp; ex_qInt = atoi(vbuf); ex_pend = 2;
        }
        ImGui::SameLine();
        if (ImGui::Button("MAX###exvanmax", ImVec2(60 * sc, 0)) && g_exVanProp && ex_pend == 0) {
            ex_qTarget = g_exVanProp; ex_qInt = 10; ex_pend = 2;
        }
    }

    // ═══ Daily Loot (expeditions classiques) ═══
    ImGui::Separator();
    ImGui::TextColored(GOLD, "%s", TR(ex_daily));
    if (g_exLootN == 0) {
        ImGui::SameLine(); ImGui::TextColored(GREY, "- %s", TR(ex_openexp));
    } else {
        ImGui::SameLine(); ImGui::TextColored(CYAN, "ResetTs %.0f", (double)g_exLootTs);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f,0.55f,0.30f,1.0f));
        if (ImGui::Button(TR(ex_refresh), ImVec2(-1.0f, 30 * sc)) && ex_pend == 0) ex_pend = 9;
        ImGui::PopStyleColor();
    }

    // ═══ Tokens ═══
    ImGui::Separator();
    ImGui::TextColored(GOLD, "%s (%d)", TR(ex_tokens), (int)g_exTok.size());
    ImGui::SameLine();
    if (ImGui::SmallButton("MAX ALL###extkall") && !g_exTok.empty() && ex_pend == 0) {
        ex_qLong = 1000000000LL; ex_pend = 8;
    }
    for (int i = 0; i < (int)g_exTok.size(); i++) {
        const ExTokenRow& t = g_exTok[i];
        ImGui::PushID(2000 + i);
        ImGui::TextUnformatted(t.id.c_str()); ImGui::SameLine(180 * sc);
        ImGui::TextColored(GOLD, "%lld", t.amount); ImGui::SameLine(300 * sc);
        if (ImGui::SmallButton("MAX##tk") && ex_pend == 0) {
            ex_qTarget = *(void**)((char*)t.model + ex_off_tkAmount);  // le LongProperty _amount
            ex_qLong = 1000000000LL; ex_pend = 7;
        }
        ImGui::PopID();
    }

    // ═══ Mercenaires (liste -> Edit -> fiche) ═══
    ImGui::Separator();
    ImGui::TextColored(GOLD, "%s (%d)", TR(ex_mercs), (int)g_exMerc.size());
    ImGui::SameLine();
    static char mgbuf[12] = "";
    IBNumericField("exmg", mgbuf, sizeof(mgbuf), 60 * sc);
    ImGui::SameLine();
    if (ImGui::SmallButton(TR(ex_allgrade)) && ex_pend == 0) { ex_qInt = mgbuf[0] ? atoi(mgbuf) : 0; ex_pend = 5; }
    ImGui::SameLine();
    if (ImGui::SmallButton(TR(ex_allxp)) && ex_pend == 0) { ex_qDbl = 1e9; ex_pend = 6; }

    if (g_exMerc.empty()) {
        ImGui::TextColored(GREY, "%s", TR(ex_nomerc));
    } else {
        static ImGuiTableFlags mtf = ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY;
        if (ImGui::BeginTable("ExMerc", 4, mtf, ImVec2(0, 240 * sc))) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn(TR(ex_merc),  ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn(TR(ex_grade), ImGuiTableColumnFlags_WidthFixed, 70 * sc);
            ImGui::TableSetupColumn("XP",                  ImGuiTableColumnFlags_WidthFixed, 110 * sc);
            ImGui::TableSetupColumn("",                    ImGuiTableColumnFlags_WidthFixed, 60 * sc);
            ImGui::TableHeadersRow();
            for (int i = 0; i < (int)g_exMerc.size(); i++) {
                const ExMercRow& r = g_exMerc[i];
                ImGui::PushID(i);
                ImGui::TableNextRow();
                ImGui::TableNextColumn(); ImGui::TextUnformatted(r.id.c_str());
                ImGui::TableNextColumn(); ImGui::TextColored(GOLD, "%d/%d", r.grade, r.maxGrade);
                ImGui::TableNextColumn(); ImGui::TextColored(CYAN, "%.0f", r.xp);
                ImGui::TableNextColumn();
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f,0.45f,0.85f,1.0f));
                if (ImGui::SmallButton(TR(pet_edit))) {
                    snprintf(merc_selId, sizeof(merc_selId), "%s", r.id.c_str());
                    snprintf(merc_gBuf, sizeof(merc_gBuf), "%d", r.grade);
                    snprintf(merc_xBuf, sizeof(merc_xBuf), "%.0f", r.xp);
                    merc_page = true;
                }
                ImGui::PopStyleColor();
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
    }

    if (ex_pend) ImGui::TextColored(ORANGE, "%s", TR(bp_processing));
    ImGui::PopID();
}
