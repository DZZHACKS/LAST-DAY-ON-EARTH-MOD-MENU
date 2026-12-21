// =====================================================================
//  FishingController.h — Aide COMPLETE a la peche (Fishing).
//
//  Dump : StartFishingLocationAction (Assets.Core.Models.DomainSpecificLanguage
//  .LocationActions) tient l'etat de la peche EN COURS :
//     _timeToComplete @0xB0, _timeToStart @0xB8, _nibblingTime @0xC8 (double)
//        -> timers du mini-jeu (0 = instantane)
//     _nibbling @0xD8 (bool)  -> le poisson mord (force true = jamais rater)
//     _started  @0x118 (bool)
//     FishMass  @0x128, FishPoints @0x130 (double) -> gros poisson / meilleur reward
//     RewardInfo @0x140 -> FishingChestRewardInfo.Amount @0x20 (Vector2) = quantite recompense
//
//  Toggle "Perfect Fishing (auto)" + sous-options a cocher (ce que l'auto fait) :
//     Instant, Max points, Max mass, Always bite, Max reward.
//  + valeurs custom (FishPoints / FishMass) + actions manuelles.
//  Scan du tas CACHE (comme le no-overheat) -> pas de freeze.
//
//  Inclure APRES Languages.h, Globals.h, Toast.h, InboxAddItem.h.
// =====================================================================
#pragma once

#include <vector>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include "AutoUpdate/Il2CppLiveness.h"

static const char* FISH_IMG = "Client.dll";
static const char* FISH_NS  = "Assets.Core.Models.DomainSpecificLanguage.LocationActions";
static const char* FISH_CLS = "StartFishingLocationAction";

static size_t off_fish_points   = 0;   // FishPoints (double)
static size_t off_fish_mass     = 0;   // FishMass   (double)
static size_t off_fish_ttc      = 0;    // _timeToComplete
static size_t off_fish_tts      = 0;    // _timeToStart
static size_t off_fish_nibtime  = 0;    // _nibblingTime
static size_t off_fish_nibbling = 0;    // _nibbling (bool)
static size_t off_fish_started  = 0;   // _started  (bool)
static size_t off_fish_reward   = 0;   // RewardInfo (FishingChestRewardInfo*)
static size_t off_fish_rewamt   = 0;    // FishingChestRewardInfo.Amount (Vector2)

static const double FISH_MAX_POINTS = 100000.0;
static const double FISH_MAX_MASS   = 100000.0;
static const float  FISH_MAX_REWARD = 999.0f;

// ── toggle + sous-options (Features/controller) ──
bool g_fishPerfect   = false;              // master auto
// tout OFF par defaut : aucune option cochee d'office (l'utilisateur choisit)
bool g_fishOptInstant = false, g_fishOptPoints = false, g_fishOptMass = false,
     g_fishOptBite   = false, g_fishOptReward = false;

static bool          fish_resolved = false;
static volatile int  g_fishN = 0;
static volatile double g_fishPoints = 0.0, g_fishMass = 0.0;
static volatile bool g_fishBiting = false, g_fishStarted = false;

// requete manuelle : 1=points MAX, 2=mass MAX, 3=instant, 4=bite, 5=reward, 6=set custom
static volatile int    fish_pend = 0;
static volatile double fish_qPoints = 0.0, fish_qMass = 0.0;

// cache anti-freeze
static std::vector<void*> g_fishCache;
static void* g_fishKlass = nullptr;
static int   g_fishTick  = 0;

static size_t FishFieldOff(const char* field, size_t fb) {
    size_t o = Il2CppGetFieldOffset(FISH_IMG, FISH_NS, FISH_CLS, field);
    return (o == (size_t)-1 || o < 0x10 || o > 0x400) ? fb : o;
}
static void FishResolve() {
    if (fish_resolved) return;
    fish_resolved = true;
    off_fish_points   = FishFieldOff("<FishPoints>k__BackingField", 0x130);
    off_fish_mass     = FishFieldOff("<FishMass>k__BackingField",   0x128);
    off_fish_ttc      = FishFieldOff("_timeToComplete", 0xB0);
    off_fish_tts      = FishFieldOff("_timeToStart",    0xB8);
    off_fish_nibtime  = FishFieldOff("_nibblingTime",   0xC8);
    off_fish_nibbling = FishFieldOff("_nibbling",       0xD8);
    off_fish_started  = FishFieldOff("_started",        0x118);
    off_fish_reward   = FishFieldOff("<RewardInfo>k__BackingField", 0x140);
    off_fish_rewamt   = Il2CppGetFieldOffset(FISH_IMG, "Assets.Core.Models.DomainSpecificLanguage.LocationActions.Descriptions", "FishingChestRewardInfo", "<Amount>k__BackingField");
    if (off_fish_rewamt == (size_t)-1 || off_fish_rewamt > 0x400) off_fish_rewamt = 0x20;   // repli securite (comme les *FieldOff)
}

// applique les options ACTIVEES a une action de peche
static void FishApply(void* a, bool instant, bool points, bool mass, bool bite, bool reward) {
    if (!a || (uintptr_t)a < 0x10000) return;
    if (points) *(double*)((char*)a + off_fish_points) = FISH_MAX_POINTS;
    if (mass)   *(double*)((char*)a + off_fish_mass)   = FISH_MAX_MASS;
    if (instant) {
        *(double*)((char*)a + off_fish_ttc)     = 0.0;
        *(double*)((char*)a + off_fish_tts)     = 0.0;
        *(double*)((char*)a + off_fish_nibtime) = 0.0;
    }
    if (bite) *(bool*)((char*)a + off_fish_nibbling) = true;
    if (reward) {
        void* ri = *(void**)((char*)a + off_fish_reward);
        if (ri && (uintptr_t)ri > 0x10000) {
            *(float*)((char*)ri + off_fish_rewamt)     = FISH_MAX_REWARD;   // Amount.x (min)
            *(float*)((char*)ri + off_fish_rewamt + 4) = FISH_MAX_REWARD;   // Amount.y (max)
        }
    }
}

// ── tick game-thread ──
void FishingGameTick() {
    FishResolve();

    // requete manuelle ponctuelle
    if (fish_pend) {
        std::vector<void*> objs = Il2CppFindObjects(FISH_IMG, FISH_NS, FISH_CLS);
        for (void* a : objs) {
            if (!a || (uintptr_t)a < 0x10000) continue;
            if      (fish_pend == 1) FishApply(a, false, true,  false, false, false);
            else if (fish_pend == 2) FishApply(a, false, false, true,  false, false);
            else if (fish_pend == 3) FishApply(a, true,  false, false, false, false);
            else if (fish_pend == 4) FishApply(a, false, false, false, true,  false);
            else if (fish_pend == 5) FishApply(a, false, false, false, false, true);
            else if (fish_pend == 6) {   // valeurs custom
                *(double*)((char*)a + off_fish_points) = fish_qPoints;
                *(double*)((char*)a + off_fish_mass)   = fish_qMass;
            }
        }
        fish_pend = 0;
    }

    // IMPORTANT : le scan du tas (Il2CppFindObjects) est TRES couteux. On ne le
    // fait QUE si la feature est active, et rarement (~1.5s). L'ancien code avait
    // "if (g_fishCache.empty() || ...)" : quand on ne pechait pas, le cache
    // restait vide -> scan a CHAQUE frame -> lag enorme + jeu bloque au demarrage.
    static bool g_fishPrev = false;
    if (g_fishPerfect) {
        if (!g_fishPrev) g_fishTick = 300;   // vient d'etre active -> scan immediat

        // ecriture sur le cache (cheap) : chaque objet valide par sa classe
        for (void* a : g_fishCache) {
            if (!a || (uintptr_t)a < 0x10000 || ((uintptr_t)a & 0x7)) continue;
            if (*(void**)a != g_fishKlass) continue;
            FishApply(a, g_fishOptInstant, g_fishOptPoints, g_fishOptMass, g_fishOptBite, g_fishOptReward);
        }

        // re-scan periodique SEULEMENT (jamais chaque frame) ~toutes les 5s :
        // le tas GC est lourd a parcourir, on l'espace pour eviter les micro-freezes.
        if (++g_fishTick >= 300) {
            g_fishTick = 0;
            g_fishCache = Il2CppFindObjects(FISH_IMG, FISH_NS, FISH_CLS);
            g_fishKlass = nullptr;
            g_fishN = (int)g_fishCache.size();
            for (void* a : g_fishCache) if (a && (uintptr_t)a > 0x10000) { g_fishKlass = *(void**)a; break; }
            for (void* a : g_fishCache) {
                if (a && (uintptr_t)a > 0x10000) {
                    g_fishPoints  = *(double*)((char*)a + off_fish_points);
                    g_fishMass    = *(double*)((char*)a + off_fish_mass);
                    g_fishBiting  = *(bool*)((char*)a + off_fish_nibbling);
                    g_fishStarted = *(bool*)((char*)a + off_fish_started);
                    break;
                }
            }
        }
    } else if (!g_fishCache.empty()) {
        // inactif : on libere, plus AUCUN scan (cout nul quand off)
        g_fishCache.clear(); g_fishKlass = nullptr; g_fishTick = 0; g_fishN = 0;
    }
    g_fishPrev = g_fishPerfect;
}

// ─────────────────────────────────────────────────────────────────────
//  UI — "Fishing"
// ─────────────────────────────────────────────────────────────────────
void DrawFishingController() {
    ImGui::PushID("ldoe_fish");
    const ImVec4 ORANGE(1.0f,0.80f,0.30f,1.0f), GREY(0.6f,0.6f,0.6f,1.0f),
                 GOLD(1.0f,0.80f,0.35f,1.0f), GREEN(0.45f,1.0f,0.55f,1.0f), CYAN(0.45f,0.80f,1.0f,1.0f);
    float sc = g_MenuScale;

    ImGui::TextColored(ORANGE, "%s", TR(fish_title));
    ImGui::SameLine(); ImGui::TextDisabled("fishing=%d", g_fishN);

    // ── etat en direct ──
    ImGui::TextColored(GOLD, "%s:", TR(fish_current));
    ImGui::SameLine(); ImGui::TextColored(CYAN, "Pts %.0f", (double)g_fishPoints);
    ImGui::SameLine(); ImGui::TextColored(CYAN, "| Mass %.0f", (double)g_fishMass);
    ImGui::SameLine(); ImGui::TextColored(g_fishBiting ? GREEN : GREY, "| %s", g_fishBiting ? TR(fish_biting) : "-");
    ImGui::Separator();

    // ── master toggle ──
    ImGui::PushStyleColor(ImGuiCol_Button, g_fishPerfect ? ImVec4(0.16f,0.55f,0.30f,1.0f)
                                                         : ImVec4(0.30f,0.30f,0.38f,1.0f));
    if (ImGui::Button(g_fishPerfect ? (ICON_FA_CHECK "  ON###fp") : "OFF###fp", ImVec2(70*sc, 32*sc))) g_fishPerfect = !g_fishPerfect;
    ImGui::PopStyleColor();
    ImGui::SameLine();
    ImGui::TextColored(g_fishPerfect ? GREEN : GREY, "%s", TR(fish_perfect));
    ImGui::TextDisabled("%s", TR(fish_perfect_h));

    // ── sous-options (ce que fait l'auto) ──
    ImGui::Spacing();
    ImGui::TextColored(GOLD, "%s", TR(fish_options));
    ImGui::Checkbox(TR(fish_opt_instant), &g_fishOptInstant);
    ImGui::Checkbox(TR(fish_opt_points),  &g_fishOptPoints);
    ImGui::Checkbox(TR(fish_opt_mass),    &g_fishOptMass);
    ImGui::Checkbox(TR(fish_opt_bite),    &g_fishOptBite);
    ImGui::Checkbox(TR(fish_opt_reward),  &g_fishOptReward);

    // ── valeurs custom ──
    ImGui::Separator();
    ImGui::TextColored(GOLD, "%s", TR(fish_custom));
    static char pbuf[16] = "", mbuf[16] = "";
    ImGui::TextUnformatted("Points"); ImGui::SameLine(90 * sc);
    IBNumericField("fpts", pbuf, sizeof(pbuf), 130 * sc);
    ImGui::TextUnformatted("Mass");   ImGui::SameLine(90 * sc);
    IBNumericField("fmass", mbuf, sizeof(mbuf), 130 * sc);
    if (ImGui::Button(TR(ve_set), ImVec2(-1.0f, 28 * sc)) && fish_pend == 0) {
        fish_qPoints = pbuf[0] ? atof(pbuf) : g_fishPoints;
        fish_qMass   = mbuf[0] ? atof(mbuf) : g_fishMass;
        fish_pend = 6;
    }

    // ── actions manuelles ──
    ImGui::Separator();
    ImGui::TextColored(GOLD, "%s", TR(fish_manual));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f,0.55f,0.30f,1.0f));
    if (ImGui::Button(TR(fish_maxpts),  ImVec2(-1.0f, 26*sc)) && fish_pend == 0) fish_pend = 1;
    if (ImGui::Button(TR(fish_maxmass), ImVec2(-1.0f, 26*sc)) && fish_pend == 0) fish_pend = 2;
    if (ImGui::Button(TR(fish_instant), ImVec2(-1.0f, 26*sc)) && fish_pend == 0) fish_pend = 3;
    if (ImGui::Button(TR(fish_opt_bite),ImVec2(-1.0f, 26*sc)) && fish_pend == 0) fish_pend = 4;
    if (ImGui::Button(TR(fish_opt_reward),ImVec2(-1.0f,26*sc)) && fish_pend == 0) fish_pend = 5;
    ImGui::PopStyleColor();

    if (g_fishN == 0) {
        ImGui::Spacing();
        ImGui::TextColored(GREY, "%s", TR(fish_none));
    }

    ImGui::PopID();
}
