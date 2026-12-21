
// ─────────────────────────────────────────────────────────────────────
//  LoadDiag.h — DIAGNOSTIC DE CHARGEMENT + REFUS SERVEUR
//  But : comprendre pourquoi le jeu reste bloque au loading (engine_init...).
//  Le jeu enchaine des GameLoadStep (Core.Manager.GameLoader.GameLoadSteps).
//  Chaque etape pose Completed=true (fini) ou Failed=true (echec, avec raison
//  dans StepAdditionalData). Les erreurs serveur passent par
//  WarningMessageDialogContainer.SetMessage(term, state).
//
//  On HOOKE ces 3 points (log seulement, thread-safe) et on AFFICHE le journal
//  dans un controller. La derniere etape "OK" = ou on en est ; la 1re "FAIL" ou
//  un "SRV" = ce que le serveur refuse. Aucun tick jeu requis (les hooks tournent
//  sur le thread de loading ; l'UI ne fait que lire le journal).
// ─────────────────────────────────────────────────────────────────────

enum LdKind { LD_STEP_OK = 0, LD_STEP_FAIL, LD_SERVER, LD_INFO };
struct LdEntry { int kind; std::string text; };
static std::mutex g_ldMtx;
static std::vector<LdEntry> g_ldLog;
static const size_t LD_MAX = 250;

static void LdAdd(int kind, const std::string& text) {
    std::lock_guard<std::mutex> lk(g_ldMtx);
    g_ldLog.push_back({ kind, text });
    if (g_ldLog.size() > LD_MAX)
        g_ldLog.erase(g_ldLog.begin(), g_ldLog.begin() + (g_ldLog.size() - LD_MAX));
}

// Nom de classe IL2CPP d'un objet (klass @0 -> name @0x10) : offsets surs, aucun vtable.
static const char* LdClassName(void* obj) {
    if (!obj || (uintptr_t)obj < 0x10000) return "?";
    void* klass = *(void**)obj;
    if (!klass || (uintptr_t)klass < 0x10000) return "?";
    const char* n = *(const char**)((char*)klass + 0x10);
    return n ? n : "?";
}

// Lecteur de System.String IL2CPP (length @0x10, chars UTF-16 @0x14) -> ASCII.
static std::string LdReadStr(void* s) {
    if (!s || (uintptr_t)s < 0x10000) return "";
    int len = *(int*)((char*)s + 0x10);
    if (len <= 0 || len > 2048) return "";
    const uint16_t* c = (const uint16_t*)((char*)s + 0x14);
    std::string out; out.reserve((size_t)len);
    for (int i = 0; i < len; i++) {
        uint16_t ch = c[i];
        out += (ch >= 0x20 && ch < 0x7f) ? (char)ch : (ch ? '?' : ' ');
    }
    return out;
}

// Offset de StepAdditionalData (auto-resolu ; repli connu = 0x18).
static size_t ld_off_addData = 0x18;
static bool   ld_resolved = false;
static void LdResolve() {
    if (ld_resolved) return; ld_resolved = true;
    size_t o = Il2CppGetFieldOffset("Client.dll", "Core.Manager.GameLoader.GameLoadSteps", "GameLoadStep", "<StepAdditionalData>k__BackingField");
    if (o != (size_t)-1 && o >= 0x10 && o < 0x200) ld_off_addData = o;
}

// ── HOOKS (log uniquement, tres defensifs — tournent pendant le loading) ──
void (*old_ldCompleted)(void*, bool);
void new_ldCompleted(void* inst, bool val) {
    if (inst && val) LdAdd(LD_STEP_OK, std::string("OK   ") + LdClassName(inst));
    old_ldCompleted(inst, val);
}
void (*old_ldFailed)(void*, bool);
void new_ldFailed(void* inst, bool val) {
    if (inst && val) {
        LdResolve();
        std::string data = LdReadStr(*(void**)((char*)inst + ld_off_addData));
        std::string msg = std::string("FAIL ") + LdClassName(inst);
        if (!data.empty()) msg += "  ->  " + data;
        LdAdd(LD_STEP_FAIL, msg);
    }
    old_ldFailed(inst, val);
}
void (*old_ldWarn)(void*, void*, int);
void new_ldWarn(void* inst, void* term, int state) {
    std::string t = LdReadStr(term);
    if (!t.empty()) LdAdd(LD_SERVER, std::string("SERVER[") + std::to_string(state) + "]  " + t);
    old_ldWarn(inst, term, state);
}

void LoadDiagInstallHooks() {
    LdAdd(LD_INFO, "Diagnostic actif - en attente des etapes de chargement...");
    void* a = Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Core.Manager.GameLoader.GameLoadSteps"), oxorany("GameLoadStep"), oxorany("set_Completed"), 1);
    if (a) DobbyHook(a, (void*)new_ldCompleted, (void**)&old_ldCompleted);
    void* b = Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Core.Manager.GameLoader.GameLoadSteps"), oxorany("GameLoadStep"), oxorany("set_Failed"), 1);
    if (b) DobbyHook(b, (void*)new_ldFailed, (void**)&old_ldFailed);
    void* c = Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Game.Dialogs.OverlayDialogs.WarningMessageDialog"), oxorany("WarningMessageDialogContainer"), oxorany("SetMessage"), 2);
    if (c) DobbyHook(c, (void*)new_ldWarn, (void**)&old_ldWarn);
}

// ── UI (onglet Manager -> "Load Diag") ──
void DrawLoadDiag() {
    ImGui::PushID("ldoe_loaddiag");
    const ImVec4 ORANGE(1.0f,0.80f,0.30f,1.0f), GREEN(0.45f,1.0f,0.55f,1.0f),
                 RED(1.0f,0.32f,0.30f,1.0f), GREY(0.62f,0.62f,0.62f,1.0f), BLUE(0.62f,0.80f,1.0f,1.0f);

    ImGui::TextColored(ORANGE, ICON_FA_CIRCLE_INFO "  Diagnostic Chargement / Serveur");
    ImGui::TextWrapped("Journal des etapes de chargement et des refus serveur. La derniere etape 'OK' = ou le jeu se bloque ; 'FAIL'/'SERVER' rouge = ce que le serveur refuse.");
    ImGui::Spacing();

    // Resume rapide
    {
        std::lock_guard<std::mutex> lk(g_ldMtx);
        int nOk = 0, nFail = 0, nSrv = 0; std::string last;
        for (const LdEntry& e : g_ldLog) {
            if (e.kind == LD_STEP_OK)   { nOk++;  last = e.text; }
            if (e.kind == LD_STEP_FAIL) nFail++;
            if (e.kind == LD_SERVER)    nSrv++;
        }
        ImGui::Text("Etapes OK: "); ImGui::SameLine(); ImGui::TextColored(GREEN, "%d", nOk);
        ImGui::SameLine(); ImGui::Text("  Echecs: "); ImGui::SameLine(); ImGui::TextColored(nFail?RED:GREY, "%d", nFail);
        ImGui::SameLine(); ImGui::Text("  Serveur: "); ImGui::SameLine(); ImGui::TextColored(nSrv?ORANGE:GREY, "%d", nSrv);
        if (!last.empty()) {
            ImGui::Text("Bloque apres:"); ImGui::SameLine();
            ImGui::TextColored(BLUE, "%s", last.c_str() + 5);   // sans le prefixe "OK   "
        }
    }
    if (ImGui::Button("Vider le journal", ImVec2(190 * g_MenuScale, 0))) {
        std::lock_guard<std::mutex> lk(g_ldMtx); g_ldLog.clear();
    }
    ImGui::Separator();

    ImGui::BeginChild("##ldlog", ImVec2(0, 0), true);
    {
        std::lock_guard<std::mutex> lk(g_ldMtx);
        if (g_ldLog.empty())
            ImGui::TextColored(GREY, "Aucune entree. Relance le jeu avec ce build : les etapes s'affichent au chargement.");
        for (const LdEntry& e : g_ldLog) {
            ImVec4 col = GREY;
            if (e.kind == LD_STEP_OK)   col = GREEN;
            if (e.kind == LD_STEP_FAIL) col = RED;
            if (e.kind == LD_SERVER)    col = ORANGE;
            ImGui::TextColored(col, "%s", e.text.c_str());
        }
    }
    ImGui::EndChild();
    ImGui::PopID();
}
