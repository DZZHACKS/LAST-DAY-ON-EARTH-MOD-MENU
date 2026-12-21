// =====================================================================
//  TimersController.h — Trouver et editer TOUS les timers du jeu.
//
//  Le jeu stocke ses timers en champs *Ts (timestamps Unix : secondes pour
//  les 'double', millisecondes pour les 'long'), compares au temps courant.
//  -> RESET/SKIP = mettre le Ts dans le passe.  AJOUTER = augmenter le Ts.
//
//  Table TIMER_DEFS extensible : {namespace, classe, champ, isLong, libelle}.
//  Chaque entree est scannee (image + offset auto-resolus via IL2CPP), toutes
//  les instances listees avec leur temps restant (Ts - maintenant), et on peut :
//    - Skip (timer expire tout de suite)
//    - + / - heures (par timer)
//    - Skip ALL / + ALL / - ALL (tous les timers d'un coup)
//
//  Inclure APRES Languages.h, Globals.h, Toast.h, InboxAddItem.h.
// =====================================================================
#pragma once

#include <vector>
#include <string>
#include <mutex>
#include <ctime>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include "AutoUpdate/Il2CppLiveness.h"

// nameField (optionnel) : champ string lu PAR INSTANCE pour un libelle precis
// (ex: GlobalMapEvent.Name = "raiders camp", "horde"...). nullptr = libelle fixe.
struct TimerDef { const char* ns; const char* cls; const char* field; bool isLong; const char* label; const char* cat; const char* nameField; };

// Categories (ordre d'affichage). Chaque timer pointe vers l'une d'elles.
static const char* TM_CATS[] = { "Map events", "Loot & Contracts", "Shop", "Events & Daily", "Base & Farm", "Mercenaries", "Player" };
static const int   TM_CATS_N = (int)(sizeof(TM_CATS) / sizeof(TM_CATS[0]));

// Systemes de timer connus, RANGES PAR CATEGORIE (extensible : ajoute une ligne).
static const TimerDef TIMER_DEFS[] = {
  // ── Map events : raiders camp, hordes, threats, refresh de location (Name par instance) ──
  {"Assets.Core.Game.GlobalMap.Models.GlobalMapEvent","GlobalMapEvent","_ts",false,"Map event","Map events","<Name>k__BackingField"},
  // ── Loot & Contracts ──
  {"Assets.Core.Models.ZombieContracts.ZombieExplorationContracts","ZombieExplorationContractsModel","<ResetTs>k__BackingField",false,"Loot refresh","Loot & Contracts"},
  {"Assets.Core.Models.ZombieContracts.ZombieExplorationContracts","ZombieExplorationContractModel", "<EndTs>k__BackingField",  false,"Exploration","Loot & Contracts"},
  {"Assets.Core.Models.ZombieContracts.ZombieCatchingContracts",   "ZombieCatchingContractsModel",   "<ResetTs>k__BackingField",false,"Catching refresh","Loot & Contracts"},
  {"Assets.Core.Models.ZombieContracts.ZombieCatchingContracts",   "ZombieCatchingContractModel",    "<EndTs>k__BackingField",  false,"Catching","Loot & Contracts"},
  // ── Shop ──
  {"Assets.Core.Models.Shop.Model","ResetShopPackModel","<EndTs>k__BackingField",       false,"Shop pack","Shop"},
  {"Assets.Core.Models.Shop.Model","PoolShopPackModel", "<NextUpdateTs>k__BackingField",false,"Shop pool","Shop"},
  // ── Events & Daily ──
  {"Assets.Core.Game.Dialogs.OverlayDialogs.DailyLogin","DailyLoginModel","<CurrentPeriodEndTs>k__BackingField",true, "Daily login","Events & Daily"},
  {"Assets.Core.Game.Dialogs.Rituals","CommuneRitualsModel","<EndTs>k__BackingField",   false,"Commune ritual","Events & Daily"},
  {"Client.Game.Dialogs.EventCalendar.Events.ZombieHunting","ZombieHuntingEventCalendarItemModel","<ContractsRecoveryTs>k__BackingField",false,"Zombie hunting","Events & Daily"},
  {"Assets.Core.Models.Ratings","SingleRating","<EndTs>k__BackingField",                false,"Rating / tournament","Events & Daily"},
  // ── Base & Farm ──
  {"Assets.Core.Game.Features.AnimalFarm","AnimalFarmWorkbench","<EndTs>k__BackingField",false,"Animal farm","Base & Farm"},
  {"Assets.Core.Models.Builder.Workbench","Workbench`1","<LastUpdateTs>k__BackingField",false,"Workbench update","Base & Farm"},
  // ── Mercenaries ──
  {"Assets.Core.Models.NPC.SupportModel","OldMercenariesModel","<CurrentEndTs>k__BackingField",       false,"Mercenary mission","Mercenaries"},
  {"Assets.Core.Models.NPC.SupportModel","OldMercenariesModel","<NextCollectionUpdateTs>k__BackingField",false,"Merc collection","Mercenaries"},
  // ── Player ──
  {"Assets.Core.Models.PlayerPerks","PlayerPerkSlotBase","<CooldownTs>k__BackingField",false,"Perk cooldown","Player"},
  {"Assets.Core.Models.Healer","PlayerHealerModel","<LastTs>k__BackingField",          false,"Healer","Player"},
  {"Assets.Core.Models.Sync.Mailbox.Letters","MailboxLetter","<ExpireTs>k__BackingField",true,"Mail expire","Player"},
};
static const int TIMER_DEFS_N = (int)(sizeof(TIMER_DEFS) / sizeof(TIMER_DEFS[0]));

// resolution auto (image + offset) par def
static const char* tm_img[64] = {0};
static size_t      tm_off[64];
static size_t      tm_nameOff[64];   // offset du champ Name (ou -1)
static bool        tm_init = false, tm_resolved = false;
static volatile bool tm_want = false;

struct TmRow { int def; void* model; size_t off; bool isLong; double tsSec; std::string name; };  // tsSec = Unix (absolu) -> restant recalcule LIVE a l'affichage
static std::mutex tm_mtx;
static std::vector<TmRow> g_tmRows, g_tmBack;
static volatile bool g_tmReady = false;
static volatile int  g_tmN = 0;
static volatile int  g_tmMapN = 0;   // nb d'objets GlobalMapEvent trouves (debug map)

// requetes : 1=skip one, 2=add one, 3=skip all, 4=add all, 5=skip categorie
static volatile int    tm_pend = 0;
static volatile double tm_delta = 0.0;     // secondes a ajouter (negatif = retirer)
static void* volatile  tm_target = nullptr;
static size_t volatile tm_tOff = 0;
static bool volatile   tm_tLong = false;
static const char* volatile tm_catPtr = nullptr;   // categorie a skip (pend=5)

static const char*          tm_statusId = nullptr;
static volatile int tm_statusSeq = 0;
static int          tm_statusSeen = 0;

static double TmNow() { return (double)time(nullptr); }   // Unix secondes

static void TmResolve() {
    if (tm_resolved) return;
    tm_resolved = true;
    for (int i = 0; i < TIMER_DEFS_N && i < 64; i++) {
        const TimerDef& d = TIMER_DEFS[i];
        tm_img[i] = Il2CppFindImageOfClass(d.ns, d.cls);
        tm_off[i] = tm_img[i] ? Il2CppGetFieldOffset(tm_img[i], d.ns, d.cls, d.field) : (size_t)-1;
        tm_nameOff[i] = (tm_img[i] && d.nameField) ? Il2CppGetFieldOffset(tm_img[i], d.ns, d.cls, d.nameField) : (size_t)-1;
    }
}

// lit un Ts (double sec ou long ms) -> secondes Unix
static double TmReadSec(void* obj, size_t off, bool isLong) {
    if (!obj || off == (size_t)-1 || off > 0x1000) return 0.0;
    if (isLong) return (double)(*(long long*)((char*)obj + off)) / 1000.0;
    return *(double*)((char*)obj + off);
}
static void TmWriteSec(void* obj, size_t off, bool isLong, double sec) {
    if (!obj || off == (size_t)-1 || off > 0x1000) return;
    if (isLong) *(long long*)((char*)obj + off) = (long long)(sec * 1000.0);
    else        *(double*)((char*)obj + off) = sec;
}

// "raiders_camp" / "camp-raiders" -> "Raiders Camp" (lisible).
static std::string TmPretty(std::string s) {
    if (s.empty()) return s;
    for (char& c : s) if (c == '_' || c == '-' || c == '.') c = ' ';
    bool up = true;
    for (char& c : s) {
        if (up && c >= 'a' && c <= 'z') c = (char)(c - 32);
        up = (c == ' ');
    }
    return s;
}

// ── scan (thread du jeu) ──
static void TmFind() {
    std::vector<TmRow> rows;
    for (int i = 0; i < TIMER_DEFS_N && i < 64; i++) {
        if (!tm_img[i] || tm_off[i] == (size_t)-1) continue;
        std::vector<void*> objs = Il2CppFindObjects(tm_img[i], TIMER_DEFS[i].ns, TIMER_DEFS[i].cls);
        if (i == 0) g_tmMapN = (int)objs.size();   // GlobalMapEvent : nb brut (debug)
        for (void* o : objs) {
            if (!o || (uintptr_t)o < 0x10000) continue;
            double sec = TmReadSec(o, tm_off[i], TIMER_DEFS[i].isLong);
            if (sec <= 0.0) continue;                 // pas de timer actif
            TmRow r; r.def = i; r.model = o; r.off = tm_off[i]; r.isLong = TIMER_DEFS[i].isLong;
            r.tsSec = sec;                            // absolu -> restant calcule live
            if (tm_nameOff[i] != (size_t)-1 && tm_nameOff[i] < 0x1000) {  // libelle par instance
                void* s = *(void**)((char*)o + tm_nameOff[i]);
                if (s) r.name = TmPretty(IBReadStr(s));
            }
            rows.push_back(r);
        }
    }
    g_tmN = (int)rows.size();
    std::lock_guard<std::mutex> lk(tm_mtx);
    g_tmBack.swap(rows);
    g_tmReady = true;
}

static void TmApply() {
    bool ok = false;
    double now = TmNow();
    if (tm_pend == 1) {                       // skip un timer -> expire (now - 60s)
        if (tm_target) { TmWriteSec(tm_target, tm_tOff, tm_tLong, now - 60.0); ok = true; }
    } else if (tm_pend == 2) {                // +/- sur un timer
        if (tm_target) {
            double cur = TmReadSec(tm_target, tm_tOff, tm_tLong);
            TmWriteSec(tm_target, tm_tOff, tm_tLong, cur + tm_delta);
            ok = true;
        }
    } else if (tm_pend == 3 || tm_pend == 4) {// ALL : skip ou +/-
        int n = 0;
        for (auto& r : g_tmRows) {
            if (!r.model || (uintptr_t)r.model < 0x10000) continue;
            if (tm_pend == 3) TmWriteSec(r.model, r.off, r.isLong, now - 60.0);
            else { double cur = TmReadSec(r.model, r.off, r.isLong); TmWriteSec(r.model, r.off, r.isLong, cur + tm_delta); }
            n++;
        }
        ok = (n > 0);
    } else if (tm_pend == 5) {                // skip toute une categorie
        int n = 0;
        for (auto& r : g_tmRows) {
            if (!r.model || (uintptr_t)r.model < 0x10000) continue;
            if (TIMER_DEFS[r.def].cat != tm_catPtr) continue;
            TmWriteSec(r.model, r.off, r.isLong, now - 60.0); n++;
        }
        ok = (n > 0);
    } else if (tm_pend == 6) {                // FREE REFRESH : regenere les contrats
        // ZombieExplorationContractsModel.SetNewContracts() = refresh GRATUIT
        // (genere de nouveaux contrats via _random, sans consommer de rations)
        const char* img = Il2CppFindImageOfClass("Assets.Core.Models.ZombieContracts.ZombieExplorationContracts", "ZombieExplorationContractsModel");
        int n = 0;
        if (img) {
            std::vector<void*> ms = Il2CppFindObjects(img, "Assets.Core.Models.ZombieContracts.ZombieExplorationContracts", "ZombieExplorationContractsModel");
            for (void* m : ms)
                if (m && (uintptr_t)m > 0x10000 && Il2CppInvokeSafe0(m, "SetNewContracts")) n++;
        }
        ok = (n > 0);
    }
    tm_statusId = ok ? TR(ve_done) : TR(ve_failed); tm_statusSeq++;
}

static void TmTick() {
    TmResolve();
    if (tm_pend) { TmApply(); tm_pend = 0; tm_want = true; return; }
    if (tm_want) { tm_want = false; TmFind(); }
}
void TimersGameTick() { if (!tm_init) return; TmTick(); }

// format secondes -> jour/heure/minute/seconde complet (le 0 devant est masque).
static void TmFmt(double sec, char* out, size_t n) {
    if (sec < 0) sec = 0;
    long s = (long)sec;
    long d = s / 86400; s %= 86400;
    long h = s / 3600;  s %= 3600;
    long m = s / 60;    s %= 60;
    if (d > 0)      snprintf(out, n, "%ldj %ldh %ldm %lds", d, h, m, s);
    else if (h > 0) snprintf(out, n, "%ldh %ldm %lds", h, m, s);
    else if (m > 0) snprintf(out, n, "%ldm %lds", m, s);
    else            snprintf(out, n, "%lds", s);
}

// ─────────────────────────────────────────────────────────────────────
//  UI — "Timers"
// ─────────────────────────────────────────────────────────────────────
void DrawTimersController() {
    ImGui::PushID("ldoe_tm");
    if (!tm_init) { tm_init = true; tm_want = true; }
    if (g_tmReady) { std::lock_guard<std::mutex> lk(tm_mtx); g_tmRows = g_tmBack; g_tmReady = false; }
    if (tm_statusSeq != tm_statusSeen) {
        tm_statusSeen = tm_statusSeq;
        if (tm_statusId != nullptr) ShowToast(tm_statusId, true);
    }

    const ImVec4 ORANGE(1.0f,0.80f,0.30f,1.0f), GREY(0.6f,0.6f,0.6f,1.0f),
                 GREEN(0.45f,1.0f,0.55f,1.0f), CYAN(0.45f,0.80f,1.0f,1.0f);
    float sc = g_MenuScale;
    double now = TmNow();   // heure courante -> restant recalcule chaque frame (live)

    ImGui::TextColored(ORANGE, "%s", TR(tm_title));
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f,0.45f,0.85f,1.0f));
    if (ImGui::Button(ICON_FA_DOWNLOAD "  Refresh###tmref", ImVec2(0, 26 * sc))) tm_want = true;
    ImGui::PopStyleColor();
    ImGui::TextDisabled("timers=%d  |  map events=%d (ouvre la MAP + Refresh)", g_tmN, g_tmMapN);
    ImGui::TextColored(ImVec4(1.0f,0.55f,0.30f,1.0f), "%s", TR(tm_srvnote));

    // actions globales : MONTANT + UNITE (jour/heure/min/sec) + ALL + Skip ALL
    static char amtbuf[8] = "10";
    static int  tm_unit = 2;                       // 0=jour 1=heure 2=min 3=sec (defaut min)
    static bool hideExpired = true;
    const double unitSec[4] = { 86400.0, 3600.0, 60.0, 1.0 };
    const char*  unitLbl[4] = { "J", "H", "M", "S" };
    ImGui::TextDisabled("%s:", TR(tm_amount)); ImGui::SameLine();
    IBNumericField("tmamt", amtbuf, sizeof(amtbuf), 60 * sc); ImGui::SameLine();
    for (int u = 0; u < 4; u++) {                  // selecteur d'unite (etat fige avant Push/Pop)
        bool sel = (tm_unit == u);
        if (sel) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f,0.55f,0.95f,1.0f));
        char ub[8]; snprintf(ub, sizeof(ub), "%s###tmu%d", unitLbl[u], u);
        if (ImGui::SmallButton(ub)) tm_unit = u;
        if (sel) ImGui::PopStyleColor();
        ImGui::SameLine();
    }
    double amt   = amtbuf[0] ? atof(amtbuf) : 0.0;
    double delta = amt * unitSec[tm_unit];         // secondes a ajouter/retirer
    if (ImGui::SmallButton("+ ALL###tmaddall") && tm_pend == 0) { tm_delta =  delta; tm_pend = 4; }
    ImGui::SameLine();
    if (ImGui::SmallButton("- ALL###tmsuball") && tm_pend == 0) { tm_delta = -delta; tm_pend = 4; }
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f,0.55f,0.30f,1.0f));
    if (ImGui::SmallButton(TR(tm_skipall)) && tm_pend == 0) tm_pend = 3;
    ImGui::PopStyleColor();

    // FREE REFRESH : regenere les contrats d'exploration SANS payer les rations
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.85f,0.45f,0.10f,1.0f));
    if (ImGui::Button(TR(tm_freerefresh), ImVec2(-1.0f, 30 * sc)) && tm_pend == 0) tm_pend = 6;
    ImGui::PopStyleColor();
    ImGui::Checkbox(TR(tm_hideexp), &hideExpired);

    ImGui::Separator();
    if (g_tmRows.empty()) {
        ImGui::TextColored(GREY, "%s", TR(tm_none));
    } else {
        // ── un bloc repliable par CATEGORIE ──
        for (int c = 0; c < TM_CATS_N; c++) {
            const char* cat = TM_CATS[c];
            int dcount[64] = {0};
            int nc = 0;                                  // nb de lignes visibles dans la cat
            for (auto& r : g_tmRows) {
                if (TIMER_DEFS[r.def].cat != cat) continue;
                if (hideExpired && (r.tsSec - now) <= 0) continue;
                dcount[r.def]++; nc++;
            }
            if (nc == 0) continue;
            char hdr[64]; snprintf(hdr, sizeof(hdr), "%s (%d)###tmcat%d", cat, nc, c);
            if (!ImGui::CollapsingHeader(hdr, ImGuiTreeNodeFlags_DefaultOpen)) continue;

            ImGui::PushID(c);
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f,0.55f,0.30f,1.0f));
            if (ImGui::SmallButton(TR(tm_skipcat)) && tm_pend == 0) { tm_catPtr = cat; tm_pend = 5; }
            ImGui::PopStyleColor();

            static ImGuiTableFlags tf = ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders;
            char tid[16]; snprintf(tid, sizeof(tid), "tmT%d", c);
            if (ImGui::BeginTable(tid, 3, tf)) {
                ImGui::TableSetupColumn(TR(tm_name),  ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableSetupColumn(TR(tm_left),  ImGuiTableColumnFlags_WidthFixed, 140 * sc);
                ImGui::TableSetupColumn("",                    ImGuiTableColumnFlags_WidthFixed, 150 * sc);
                ImGui::TableHeadersRow();
                int dseen[64] = {0};
                for (int i = 0; i < (int)g_tmRows.size(); i++) {
                    const TmRow& r = g_tmRows[i];
                    if (TIMER_DEFS[r.def].cat != cat) continue;
                    if (hideExpired && (r.tsSec - now) <= 0) continue;
                    int k = ++dseen[r.def];
                    ImGui::PushID(i);
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    if (!r.name.empty())        ImGui::TextUnformatted(r.name.c_str());        // nom reel (map event)
                    else if (dcount[r.def] > 1) ImGui::Text("%s #%d", TIMER_DEFS[r.def].label, k);
                    else                        ImGui::TextUnformatted(TIMER_DEFS[r.def].label);
                    ImGui::TableNextColumn();
                    double rem = r.tsSec - now;                 // restant LIVE (tick chaque frame)
                    if (rem <= 0) ImGui::TextColored(GREEN, "%s", TR(tm_ready));
                    else { char b[32]; TmFmt(rem, b, sizeof(b)); ImGui::TextColored(CYAN, "%s", b); }
                    ImGui::TableNextColumn();
                    if (ImGui::SmallButton("+##t") && tm_pend == 0) { tm_target = r.model; tm_tOff = r.off; tm_tLong = r.isLong; tm_delta =  delta; tm_pend = 2; }
                    ImGui::SameLine();
                    if (ImGui::SmallButton("-##t") && tm_pend == 0) { tm_target = r.model; tm_tOff = r.off; tm_tLong = r.isLong; tm_delta = -delta; tm_pend = 2; }
                    ImGui::SameLine();
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f,0.55f,0.30f,1.0f));
                    if (ImGui::SmallButton(TR(tm_skip)) && tm_pend == 0) { tm_target = r.model; tm_tOff = r.off; tm_tLong = r.isLong; tm_pend = 1; }
                    ImGui::PopStyleColor();
                    ImGui::PopID();
                }
                ImGui::EndTable();
            }
            ImGui::PopID();
        }
    }

    if (tm_pend) ImGui::TextColored(ORANGE, "%s", TR(bp_processing));
    ImGui::PopID();
}
