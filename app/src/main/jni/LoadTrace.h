#pragma once
// ZUKE BR - journal READ-ONLY des etapes GameLoadStep d'IL2CPP.
// Installation PARESSEUSE: aucun hook avant la premiere ouverture du menu.
// Ne lit ni le JSON de sauvegarde, ni les tokens, ni les reponses reseau.
#include <atomic>
#include <chrono>
#include <mutex>
#include <string>
#include <vector>
#include <unordered_map>
#include <cstdint>
#include <cstdio>

struct LoadTraceEvent {
    uint64_t milliseconds = 0;
    int status = 0;       // 0 = info, 1 = debut, 2 = termine, 3 = echec
    std::string step;
    uint64_t duration = 0;
};
struct LoadTraceActive { std::string step; uint64_t started; };

static std::mutex g_ltMutex;
static std::vector<LoadTraceEvent> g_ltEvents;
static std::unordered_map<void*, LoadTraceActive> g_ltActive;
static std::chrono::steady_clock::time_point g_ltClock = std::chrono::steady_clock::now();
static std::atomic<int> g_ltHooks{0};  // 0=en attente, -1=introuvable, 1..3=nombre de hooks
static std::atomic<int> g_ltRunning{0};
static std::atomic<bool> g_ltEnabled{true};
static std::atomic<bool> g_ltOverlay{true};
static std::atomic<uint64_t> g_ltLastEvent{0};
static std::atomic<unsigned> g_ltCountOk{0}, g_ltCountError{0};

static uint64_t LoadTraceNow() {
    return (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - g_ltClock).count();
}
static void LoadTraceAppendLocked(uint64_t t, int status, const std::string& step, uint64_t duration = 0) {
    // Journal borne, sans allocation croissante lors de chargements prolonges.
    if (g_ltEvents.size() >= 180) g_ltEvents.erase(g_ltEvents.begin(), g_ltEvents.begin() + 30);
    g_ltEvents.push_back({t, status, step.substr(0, 110), duration});
    g_ltLastEvent.store(t);
}
static void LoadTraceNote(const char* message) {
    if (!message || !g_ltEnabled.load()) return;
    const uint64_t t = LoadTraceNow();
    std::lock_guard<std::mutex> lock(g_ltMutex);
    LoadTraceAppendLocked(t, 0, message);
}
static std::string LoadTraceStepName(void* instance) {
    // Il2CppGetObjectClassName est une API du module AutoUpdate/Il2Cpp.cpp.
    // Les pointeurs du runtime sont prives a ce module et ne sont donc pas
    // accessibles directement depuis ce header.
    const char* name = Il2CppGetObjectClassName(instance);
    if (!name || !*name) return "GameLoadStep";
    return std::string(name).substr(0, 95);
}
static void LoadTraceBegin(void* instance) {
    if (!instance || !g_ltEnabled.load()) return;
    const std::string step = LoadTraceStepName(instance);
    const uint64_t t = LoadTraceNow();
    std::lock_guard<std::mutex> lock(g_ltMutex);
    // L'instrumentation peut etre posee pendant un chargement : jamais supposer
    // que l'absence de 'debut' signifie une etape reussie ou echouee.
    g_ltActive[instance] = {step, t};
    if (g_ltActive.size() > 120) g_ltActive.clear(); // protection contre les pointeurs non termines
    g_ltRunning.store((int)g_ltActive.size());
    LoadTraceAppendLocked(t, 1, step);
}
static void LoadTraceFinish(void* instance, bool success) {
    if (!instance || !g_ltEnabled.load()) return;
    const uint64_t t = LoadTraceNow();
    std::string name;
    uint64_t duration = 0;
    {
        std::lock_guard<std::mutex> lock(g_ltMutex);
        auto it = g_ltActive.find(instance);
        if (it != g_ltActive.end()) {
            name = it->second.step;
            duration = t >= it->second.started ? t - it->second.started : 0;
            g_ltActive.erase(it);
        } else {
            name = LoadTraceStepName(instance);
        }
        g_ltRunning.store((int)g_ltActive.size());
        LoadTraceAppendLocked(t, success ? 2 : 3, name, duration);
    }
    if (success) g_ltCountOk.fetch_add(1);
    else g_ltCountError.fetch_add(1);
}

// Signature IL2CPP ARM64: void Foo(this, const MethodInfo*).
static void (*g_ltOldLoad)(void*, void*) = nullptr;
static void (*g_ltOldCompleted)(void*, void*) = nullptr;
static void (*g_ltOldFailed)(void*, void*) = nullptr;
static void LoadTraceHookLoad(void* instance, void* mi) {
    LoadTraceBegin(instance);
    if (g_ltOldLoad) g_ltOldLoad(instance, mi);
}
static void LoadTraceHookCompleted(void* instance, void* mi) {
    // Capturer avant le callback: le callback original peut liberer un objet.
    LoadTraceFinish(instance, true);
    if (g_ltOldCompleted) g_ltOldCompleted(instance, mi);
}
static void LoadTraceHookFailed(void* instance, void* mi) {
    LoadTraceFinish(instance, false);
    if (g_ltOldFailed) g_ltOldFailed(instance, mi);
}
static void LoadTraceInstallHooks() {
    // La classe et les 3 methodes sont presentes dans le dump 2026-10-20.
    // Pas d'offset fixe: une version differente du jeu peut ne pas les contenir.
    const char* img = "Client.dll";
    const char* ns = "Core.Manager.GameLoader.GameLoadSteps";
    const char* cls = "GameLoadStep";
    const char* methods[3] = {"Load", "CallCompleted", "CallFailed"};
    void* handlers[3] = {(void*)LoadTraceHookLoad, (void*)LoadTraceHookCompleted, (void*)LoadTraceHookFailed};
    void** originals[3] = {(void**)&g_ltOldLoad, (void**)&g_ltOldCompleted, (void**)&g_ltOldFailed};
    int count = 0;
    for (int i = 0; i < 3; ++i) {
        void* origin = Il2CppGetMethodOffset(img, ns, cls, methods[i], 0);
        if (origin && DobbyHook(origin, handlers[i], originals[i]) == 0) count++;
    }
    g_ltHooks.store(count > 0 ? count : -1);
    LoadTraceNote(count > 0 ? "Trace des chargements active (apres ouverture du menu)"
                             : "Chargements: methodes non disponibles sur cette version");
}

static std::string LoadTraceLabel(const std::string& step) {
    // Etiquettes non sensibles: le nom indique une etape, PAS son resultat serveur.
    if (step == "LoadPlayerStep") return "Chargement du joueur";
    if (step == "ReloadPlayerFromSaveStep") return "Rechargement depuis la sauvegarde";
    if (step == "ReloadPlayerFromJSONStep") return "Rechargement des donnees joueur";
    if (step == "ReloadPlayerStep") return "Reinitialisation du joueur";
    if (step == "LoadReferencesStep") return "Chargement des donnees de reference";
    if (step == "SyncSynchronizationStep") return "Synchronisation";
    if (step == "SyncControllersLoadStep") return "Synchronisation des controleurs";
    if (step == "WaitSyncPlayerInitializationStep") return "Attente de synchronisation du joueur";
    if (step == "AuthInitializationStep") return "Initialisation de l'authentification";
    if (step == "ConnectionInitializerStep") return "Initialisation connexion";
    if (step == "HostConnectionStep") return "Connexion hote";
    if (step == "CheckInternetConnectionStep") return "Verification reseau";
    if (step == "AssetsLoadStep") return "Chargement des ressources";
    if (step == "StartSceneInitializationStep") return "Initialisation scene";
    if (step == "InterruptBannedGameLoadStep") return "Controle de restriction (statut inconnu)";
    return step;
}

static void LoadTraceDrawPanel() {
    using namespace ZukeBR;
    const float s = S();
    ImGui::Separator();
    Header(ICON_FA_CLOCK, selectedLanguage == LANG_FR ? "Journal du chargement" : "Loading timeline");
    Note(selectedLanguage == LANG_FR
        ? "Evenements captures en lecture seule. Aucun token, sauvegarde brute ou reponse serveur n'est enregistre."
        : "Read-only events. No tokens, raw save data or server responses are recorded.");
    if (g_ltHooks.load() == 0) Note(selectedLanguage == LANG_FR
        ? "Trace indisponible avant la premiere ouverture du menu (protection contre les blocages au demarrage)."
        : "Tracing starts after first menu open to avoid startup freezes.");
    else if (g_ltHooks.load() < 0) ImGui::TextColored(ColWarn(), "%s", "Hooks GameLoadStep indisponibles");
    else ImGui::TextColored(ColGood(), "GameLoadStep : %d/3", g_ltHooks.load());
    Note(selectedLanguage == LANG_FR
        ? "Le premier chargement deja termine ne peut pas etre recupere. Les suivants seront enregistres."
        : "The first completed loading session cannot be recovered. Later loads are recorded.");
    bool enabled = g_ltEnabled.load();
    if (ImGui::Checkbox("Capture active###lt_capture", &enabled)) g_ltEnabled.store(enabled);
    bool overlay = g_ltOverlay.load();
    if (ImGui::Checkbox("Afficher pendant chargement###lt_overlay", &overlay)) g_ltOverlay.store(overlay);
    if (Btn(selectedLanguage == LANG_FR ? "Effacer le journal###lt_clear" : "Clear timeline###lt_clear", ImVec2(0.0f, 0.0f), BTN_SECONDARY)) {
        std::lock_guard<std::mutex> lock(g_ltMutex);
        g_ltEvents.clear(); // ne touche jamais aux objets / requetes du jeu
        g_ltCountOk = 0;
        g_ltCountError = 0;
    }
    ImGui::SameLine();
    ImGui::Text("%u OK  |  %u erreurs  |  %d actives", g_ltCountOk.load(), g_ltCountError.load(), g_ltRunning.load());
    // Espace non bloquant : une longue attente n'est PAS un diagnostic de cause.
    std::vector<LoadTraceActive> active;
    {
        std::lock_guard<std::mutex> lock(g_ltMutex);
        active.reserve(g_ltActive.size());
        for (const auto& item : g_ltActive) active.push_back(item.second);
    }
    const uint64_t nowMs = LoadTraceNow();
    for (size_t i = 0; i < active.size() && i < 8; ++i) {
        const auto& a = active[i];
        const uint64_t elapsed = nowMs > a.started ? nowMs - a.started : 0;
        ImGui::TextColored(elapsed >= 30000 ? ColWarn() : ColMuted(),
                           "%s : %.1fs %s", LoadTraceLabel(a.step).c_str(), elapsed / 1000.0,
                           elapsed >= 30000 ? "(attente longue, cause inconnue)" : "");
    }
    std::vector<LoadTraceEvent> entries;
    {
        std::lock_guard<std::mutex> lock(g_ltMutex);
        entries = g_ltEvents;
    }
    const float viewH = ImClamp(ImGui::GetContentRegionAvail().y, 125.0f * s, 265.0f * s);
    BeginList("##lt_entries", ImVec2(0.0f, viewH));
    if (entries.empty()) Note("Aucune etape capturee pour le moment.");
    for (int i = (int)entries.size() - 1; i >= 0; --i) {
        const auto& e = entries[(size_t)i];
        const char* state = e.status == 1 ? "DEBUT" : e.status == 2 ? "OK" : e.status == 3 ? "ERREUR" : "INFO";
        const ImVec4 color = e.status == 3 ? ColBad() : e.status == 2 ? ColGood() : e.status == 1 ? ColWarn() : ColMuted();
        ImGui::PushID(i);
        ImGui::TextColored(color, "[%6.1fs] %-6s", e.milliseconds / 1000.0, state);
        ImGui::SameLine();
        const std::string label = LoadTraceLabel(e.step);
        ImGui::TextWrapped("%s", label.c_str());
        if (e.duration) { ImGui::SameLine(); ImGui::TextColored(ColMuted(), "(%llums)", (unsigned long long)e.duration); }
        ImGui::PopID();
    }
    EndList();
    Note(selectedLanguage == LANG_FR ? "Une etape de controle ne prouve ni ban ni flag cheater."
                                    : "A validation step does not prove a ban or cheater flag.");
}

static void LoadTraceDrawOverlay() {
    if (!g_ltEnabled.load() || !g_ltOverlay.load() || g_ltRunning.load() <= 0 || g_ShowMenu) return;
    // Une etape peut disparaitre sans callback (changement de scene/version).
    // Ne jamais laisser une notification permanente bloquee a l'ecran.
    if (LoadTraceNow() > g_ltLastEvent.load() + 180000ULL) return;
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    if (!vp || vp->WorkSize.x < 210.0f || vp->WorkSize.y < 120.0f) return;
    std::string name;
    {
        std::lock_guard<std::mutex> lock(g_ltMutex);
        if (g_ltActive.empty()) return;
        name = g_ltActive.begin()->second.step;
    }
    const float margin = 12.0f;
    const float width = ImMin(vp->WorkSize.x - margin * 2.0f, 355.0f);
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + (vp->WorkSize.x - width) * 0.5f,
                                   vp->WorkPos.y + ImMin(58.0f, vp->WorkSize.y * 0.08f)), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(width, 0.0f), ImGuiCond_Always);
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing;
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.075f, 0.018f, 0.028f, 0.93f));
    if (ImGui::Begin("##zk_loading_trace", nullptr, flags)) {
        ImGui::TextColored(ZukeBR::ColTitle(), ICON_FA_CLOCK "  ZUKE BR - Chargement");
        const std::string label = LoadTraceLabel(name);
        ImGui::TextWrapped("%s", label.c_str());
        ImGui::TextColored(ZukeBR::ColMuted(), "Analyse en lecture seule");
    }
    ImGui::End();
    ImGui::PopStyleColor();
}
