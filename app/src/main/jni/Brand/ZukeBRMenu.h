#pragma once
// =====================================================================
//  ZukeBRMenu.h — menu Last Day on Earth avec le skin ZUKE BR (rouge/noir).
//
//  Repris de project/Brand/ZukeBRMenu.h (cadre, sidebar 5 onglets, fond,
//  logo) et de project/ImGui/DMZStoreWidgets.h (cartes, lignes toggle et
//  slider), en version AUTONOME : aucun login, aucune cle, aucun shop,
//  aucune feature Days After. Les features sont celles de LastDay 1.51.1.
//
//  Onglets (liste "Mod Menu Features") :
//    Player · Camera (+ jour/nuit) · Game Manager (Taches, Inbox, Sac, Pets,
//    Pontos de Evento) · S+ Features (Game + Building) · Settings
//    (personnalisation, clavier natif, menu, bulle/taille, statut).
//
//  Toutes les tailles sont en unites "design" x S (= g_MenuScale, suit le DPI).
//  Tout le texte passe par TR(). A inclure APRES tous les controllers.
// =====================================================================

// Palette, animations et widgets : Brand/ZukeBRStyle.h (partage avec les pages et le clavier).

namespace ZukeBR {

enum Tab { TAB_PLAYER = 0, TAB_CAMERA, TAB_GM, TAB_SFEAT, TAB_SETTING, TAB_COUNT };

struct UiState {
    int   tab    = TAB_PLAYER;
    int   gmCtrl = CTRL_TASK;     // page affichee dans Game Manager
    float anim   = 0.0f;          // fondu d'ouverture
};
inline UiState& State() { static UiState s; return s; }

// Toggle de feature + toast premium. patch=true : la feature est un MemoryPatch
// -> ApplyPresets (ecriture memoire uniquement sur changement).
inline void Feature(const char* id, const char* label, bool* v, bool patch) {
    if (RowToggle(id, label, v)) {
        ShowToastToggle(label, *v);
        SaveConfig();                 // la feature reste activee a la prochaine session
        if (patch) ApplyPresets();
    }
}

// ── Onglet Player ─────────────────────────────────────────────────────
inline void DrawPlayer() {
    BeginCard("##zk_player", ImVec2(0.0f, 0.0f));
    SectionTitle(ICON_FA_USER, TR(ct_player));
    Feature("##god",    TR(cb_immortal),             &var.GodMode,       false);
    Feature("##onehit", TR(cb_one_hit_kill),         &var.OneHit,        false);
    Feature("##durab",  TR(cb_unlimited_durability), &var.DurabilityMax, true);
    Feature("##detect", TR(cb_detect_enemies_far),   &var.DetectEnemy,   false);
    Feature("##infuse", TR(cb_inf_use_item),         &var.FoodDontLose,  true);
    Feature("##gather", TR(cb_fast_gathering),       &var.FastGather,    false);
    Feature("##runmap", TR(cb_fast_run_map),         &var.FastRunMap,    true);
    Feature("##chest",  TR(cb_open_chest_instant),   &var.FastLoot,      false);
    RowSeparator();
    RowSlider("##speed", TR(sl_player_speed), &var.Speed, 0.0f, 20.0f, "%.1f");
    EndCard();
}

// ── Onglet Camera : page complete (Brand/ZukeBRCamera.h) ──────────────
//    Position · Vue · options (jour/nuit, doigt droit, camera libre,
//    brouillard...) · presets dont 1re / 3e personne.
inline void DrawCamera() { DrawCameraPage(); }

// ── Onglet S+ Features : Game + Building ──────────────────────────────
inline void DrawSFeatures() {
    const float s = S();
    const float gap = 12.0f * s;
    const float colW = (ImGui::GetContentRegionAvail().x - gap) * 0.5f;

    BeginCard("##zk_game", ImVec2(colW, 0.0f));
    SectionTitle(ICON_FA_GAMEPAD, TR(ct_game));
    Feature("##skins",     TR(cb_unlock_player_skins),  &var.UnlockSkins,       false);
    Feature("##bikeskins", TR(cb_unlock_moto_skins),    &var.UnlockBikeSkins,   true);
    Feature("##atvskins",  TR(cb_unlock_atv_skins),     &var.UnlockAtvSkins,    true);
    Feature("##survpass",  TR(cb_unlock_survivor_pass), &var.ThereIsAnyPremium, true);
    Feature("##bp",        TR(cb_unlock_battlepass),    &var.UnlockPremium,     true);
    Feature("##bpmax",     TR(cb_max_battlepass_lvl),   &var.IsPremiumLvl,      true);
    Feature("##bunker",    TR(cb_no_bunker_code),       &var.NoBunkerCode,      true);
    EndCard();

    ImGui::SameLine(0.0f, gap);

    BeginCard("##zk_build", ImVec2(0.0f, 0.0f));
    SectionTitle(ICON_FA_HAMMER, TR(ct_build));
    Feature("##freecraft",  TR(cb_free_crafting),      &var.NoRequerLVL,     true);
    Feature("##freebuild",  TR(free_build),            &var.FreeBuild,       true);
    Feature("##finalize",   TR(cb_finalize_buildings), &var.FinalizeBuild,   false);
    Feature("##nolimit",    TR(cb_no_limit_building),  &var.NoLimitBuild,    true);
    Feature("##everywhere", TR(build_everywhere),      &var.BuildEverywhere, true);
    Feature("##fastwb",     TR(cb_fast_workbench),     &var.FastWorkBench2,  true);
    Feature("##rembuild",   TR(cb_remove_build),       &var.RemoveBuild,     true);
    Feature("##blueprint",  TR(cb_unlock_blueprint),   &var.UnlockBlueprint, true);
    EndCard();
}

// ── Page "Taches" : Task Manager (TasksEditor.h) ──────────────────────
//    Lecture et actions (completer / reset) sur le thread du jeu ; ici
//    uniquement le dessin du snapshot.
inline void DrawTaskController() { DrawTasksPage(); }

inline void DrawController(int c) {
    switch (c) {
        case CTRL_TASK:     DrawTaskController();  break;
        case CTRL_INBOX:    DrawInboxCombined();   break;
        case CTRL_BACKPACK: DrawBackpackManager(); break;
        case CTRL_PETS:     DrawPetsEditor();      break;
        case CTRL_MERCS:    DrawMercsPage();       break;
        case CTRL_EVENTS:   DrawEventPoints();     break;
        case CTRL_CREDITS:  DrawCreditsPage();     break;
        case CTRL_DIAG:     DrawSaveDiagnostics(); break;
        default: break;
    }
}

// Page visible : seul son scan tourne (gate g_ActiveCtrl + TTL, cf. Variable.h).
// L'option 9 999 est une quantite visuelle ; les ajouts Inbox passent par
// la file protegee. "Croissance des chiots" est dans PetsEditor.h.
inline void ShowControllerPage(int ctrl) {
    selected_controller = ctrl;
    g_ActiveCtrl    = ctrl;
    g_ActiveCtrlTtl = 6;
    BeginCard("##zk_ctrl", ImVec2(0.0f, 0.0f));
    if (ctrl == CTRL_INBOX) { Feature("##inbox9999", TR(cb_inbox_999), &var.InBox999, false); RowSeparator(); }
    // Palette ZUKE BR sur tous les widgets natifs de la page (tableaux, listes,
    // cases, combos, popups, fenetres). Push/Pop a compteurs constants.
    PushPageStyle();
    DrawController(ctrl);
    PopPageStyle();
    EndCard();
}

// ── Onglet Game Manager : Taches · Inbox · Sac · Pets · Mercenaires · Pontos de Evento ──
inline void DrawGameManager() {
    UiState& st = State();
    // Credits est volontairement hors de la barre haute : il vit dans la
    // sidebar, au-dessus de la signature RED EDITION, sous forme de couronne.
    static const int ids[] = { CTRL_TASK, CTRL_INBOX, CTRL_BACKPACK, CTRL_PETS, CTRL_MERCS, CTRL_EVENTS };
    static const char* const icons[] = { ICON_FA_CLIPBOARD_LIST, ICON_FA_INBOX, ICON_FA_SUITCASE,
                                         ICON_FA_PAW, ICON_FA_PERSON_RIFLE, ICON_FA_TROPHY, ICON_FA_SHIELD_HALVED };
    const char* const labels[] = { TR(ctl_task), TR(ctl_inbox), TR(ctl_backpack), TR(ctl_pets), TR(ctl_mercs),
                                   TR(ctl_events) };
    const int n = (int)(sizeof(ids) / sizeof(ids[0]));
    bool known = (st.gmCtrl == CTRL_CREDITS);
    for (int i = 0; i < n; i++) if (ids[i] == st.gmCtrl) known = true;
    if (!known) st.gmCtrl = CTRL_TASK;
    PagePills(ids, icons, labels, n, &st.gmCtrl);
    ShowControllerPage(st.gmCtrl);
}

// ── Onglet Settings : personnalisation, clavier, menu, bulle, statut ──
inline void DrawScrollTutorial() {
    const float s = S();
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float maxW = vp ? vp->WorkSize.x * 0.88f : 520.0f * s;
    ImGui::SetNextWindowSize(ImVec2(ImMin(520.0f * s, maxW), 0.0f), ImGuiCond_Appearing);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 16.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18.0f * s, 16.0f * s));
    if (ImGui::BeginPopupModal("##zk_scroll_tutorial", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextColored(ColTitle(), ICON_FA_HAND_POINTER "  %s", TR(zk_scroll_tutorial));
        ImGui::Spacing();
        const ImVec4 stepCol = ColTitle();
        ImGui::TextColored(stepCol, "1"); ImGui::SameLine(30.0f * s);
        ImGui::TextWrapped("%s", TR(zk_scroll_step1));
        ImGui::TextColored(stepCol, "2"); ImGui::SameLine(30.0f * s);
        ImGui::TextWrapped("%s", TR(zk_scroll_step2));
        ImGui::TextColored(stepCol, "3"); ImGui::SameLine(30.0f * s);
        ImGui::TextWrapped("%s", TR(zk_scroll_step3));
        ImGui::Spacing();
        // Repere du geste a deux doigts : ancre (gauche), mouvement (droite).
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float w = ImGui::GetContentRegionAvail().x;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(p, ImVec2(p.x + w, p.y + 54.0f * s), IM_COL32(20, 8, 14, 210), 8.0f * s);
        dl->AddCircleFilled(ImVec2(p.x + w * 0.28f, p.y + 27.0f * s), 12.0f * s, IM_COL32(45, 162, 255, 255));
        dl->AddCircleFilled(ImVec2(p.x + w * 0.68f, p.y + 27.0f * s), 12.0f * s, IM_COL32(235, 44, 58, 255));
        dl->AddLine(ImVec2(p.x + w * 0.68f, p.y + 8.0f * s), ImVec2(p.x + w * 0.68f, p.y + 46.0f * s), kRedLight, 3.0f * s);
        dl->AddTriangleFilled(ImVec2(p.x + w * 0.68f, p.y + 49.0f * s), ImVec2(p.x + w * 0.68f - 5.0f * s, p.y + 39.0f * s), ImVec2(p.x + w * 0.68f + 5.0f * s, p.y + 39.0f * s), kRedLight);
        ImGui::Dummy(ImVec2(w, 54.0f * s));
        ImGui::Spacing();
        // button_close contient deja son icone dans chaque traduction.
        if (Btn(TR(button_close), ImVec2(-1.0f, 42.0f * s), BTN_SECONDARY))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar(2);
}

// Textes de l’assistant/réglages dans les 7 langues proposées.
// Les six indices v16 sont conservés ; français ajouté en dernier.
enum UiNewText { NW_SETUP, NW_SETUP_HINT, NW_SIZE, NW_FULL, NW_RESET, NW_RESET_HINT,
                 NW_CONFIRM_RESET, NW_CANCEL, NW_CONTINUE, NW_SETUP_SAVED, NW_RESET_DONE, NW_WELCOME, NW_CHOOSE_LANG, NW_PREVIEW, NW_PREVIEW_HELP, NW_LATER, NW_BACK, NW_FINISH, NW_SIZE_HELP, NW_SETTINGS_HINT, NW_COUNT };
inline const char* NewText(UiNewText k) {
    static const char* t[LANG_COUNT][NW_COUNT] = {
        { "Primeira abertura", "Escolha o idioma e o tamanho do menu.", "Tamanho da interface e texto", "Menu em tela cheia", "Redefinir menu e apagar configuracao", "Todas as preferencias serao restauradas.", "Apagar configuracao e redefinir?", "Cancelar", "Confirmar", "Configuracao salva", "Menu redefinido", "Bem-vindo", "Escolha seu idioma para começar", "Prévia", "Veja os menus no idioma escolhido", "Mais tarde", "Voltar", "Concluir", "Escolha um tamanho confortável", "Você pode alterar isso nas configurações" },
        { "First launch", "Choose your language and menu size.", "Interface and text size", "Fullscreen menu", "Reset menu and delete configuration", "All menu preferences will return to defaults.", "Delete configuration and reset?", "Cancel", "Confirm", "Setup saved", "Menu reset", "Welcome", "Choose your language to get started", "Preview", "See the menu in your selected language", "Later", "Back", "Finish", "Choose a comfortable interface size", "You can change this later in Settings" },
        { "Primo avvio", "Scegli lingua e dimensione del menu.", "Dimensioni interfaccia e testo", "Menu a schermo intero", "Ripristina menu ed elimina configurazione", "Tutte le preferenze torneranno predefinite.", "Eliminare configurazione e ripristinare?", "Annulla", "Conferma", "Configurazione salvata", "Menu ripristinato", "Benvenuto", "Scegli la lingua per iniziare", "Anteprima", "Guarda il menu nella lingua selezionata", "Più tardi", "Indietro", "Fine", "Scegli la dimensione dell’interfaccia", "Puoi cambiarla nelle impostazioni" },
        { "Primer inicio", "Elige idioma y tamano del menu.", "Tamano de interfaz y texto", "Menu en pantalla completa", "Restablecer menu y borrar configuracion", "Todas las preferencias volveran a sus valores originales.", "Borrar configuracion y restablecer?", "Cancelar", "Confirmar", "Configuracion guardada", "Menu restablecido", "Bienvenido", "Elige el idioma para empezar", "Vista previa", "Mira el menú en el idioma elegido", "Más tarde", "Atrás", "Finalizar", "Elige el tamaño de la interfaz", "Puedes cambiarlo en Ajustes" },
        { "Первый запуск", "Выберите язык и размер меню.", "Размер интерфейса и текста", "Полноэкранное меню", "Сбросить меню и удалить настройки", "Все настройки будут восстановлены.", "Удалить настройки и сбросить?", "Отмена", "Подтвердить", "Настройки сохранены", "Меню сброшено", "Добро пожаловать", "Выберите язык, чтобы начать", "Просмотр", "Пример меню на выбранном языке", "Позже", "Назад", "Готово", "Выберите удобный размер интерфейса", "Позже можно изменить в настройках" },
        { "Pertama kali", "Pilih bahasa dan ukuran menu.", "Ukuran antarmuka dan teks", "Menu layar penuh", "Reset menu dan hapus konfigurasi", "Semua pengaturan akan kembali ke default.", "Hapus konfigurasi dan reset?", "Batal", "Konfirmasi", "Pengaturan tersimpan", "Menu direset", "Selamat datang", "Pilih bahasa untuk memulai", "Pratinjau", "Lihat menu dalam bahasa pilihan", "Nanti", "Kembali", "Selesai", "Pilih ukuran menu yang nyaman", "Bisa diubah di Pengaturan" },
        { "Première ouverture", "Choisissez votre langue et la taille du menu.", "Taille de l’interface et du texte", "Menu en plein écran", "Réinitialiser le menu et supprimer la configuration", "Tous les paramètres reviendront à leurs valeurs initiales.", "Supprimer la configuration et réinitialiser ?", "Annuler", "Confirmer", "Configuration enregistrée", "Menu réinitialisé", "Bienvenue", "Choisissez votre langue pour commencer", "Aperçu", "Voici le menu dans la langue sélectionnée", "Plus tard", "Retour", "Terminer", "Choisissez une taille confortable", "Vous pourrez modifier ces choix dans les paramètres" },
    };
    const int lang = (selectedLanguage >= 0 && selectedLanguage < LANG_COUNT) ? selectedLanguage : LANG_EN;
    return t[lang][k];
}

// Notifications : libelles concis pour les sept langues, aucun asset requis.
enum ToastSettingText { TS_FULL_RECOMMENDED, TS_TITLE, TS_ANCHOR, TS_MARGIN, TS_PREVIEW, TS_AUTO,
                        TS_TOP_RIGHT, TS_TOP_LEFT, TS_BOTTOM_RIGHT, TS_BOTTOM_LEFT, TS_BOTTOM_CENTER, TS_HELP, TS_COUNT };
inline const char* ToastSetting(ToastSettingText key) {
    static const char* labels[LANG_COUNT][TS_COUNT] = {
        { "Recomendado: tela cheia. Notificacoes ficam visiveis.", "Notificacoes", "Posicao", "Margem da tela", "Testar notificacao", "Automatico (recomendado)", "Superior direito", "Superior esquerdo", "Inferior direito", "Inferior esquerdo", "Inferior centro", "Posicao automatica: canto superior na janela e centro inferior em tela cheia." },
        { "Recommended: fullscreen. Notifications stay on screen.", "Notifications", "Position", "Screen margin", "Test notification", "Auto (recommended)", "Top right", "Top left", "Bottom right", "Bottom left", "Bottom center", "Auto: top right in windowed mode; bottom center in fullscreen." },
        { "Consigliato: schermo intero. Notifiche sempre visibili.", "Notifiche", "Posizione", "Margine schermo", "Prova notifica", "Auto (consigliato)", "Alto destra", "Alto sinistra", "Basso destra", "Basso sinistra", "Basso centro", "Auto: alto destra in finestra e basso centro a schermo intero." },
        { "Recomendado: pantalla completa. Avisos visibles.", "Notificaciones", "Posicion", "Margen de pantalla", "Probar notificacion", "Auto (recomendado)", "Arriba derecha", "Arriba izquierda", "Abajo derecha", "Abajo izquierda", "Abajo centro", "Auto: arriba derecha en ventana y abajo centro en pantalla completa." },
        { "Рекомендуется полный экран. Уведомления остаются видимыми.", "Уведомления", "Положение", "Отступ от края", "Тест уведомления", "Авто (рекомендуется)", "Сверху справа", "Сверху слева", "Снизу справа", "Снизу слева", "Снизу по центру", "Авто: сверху справа в окне и снизу по центру на полном экране." },
        { "Disarankan: layar penuh. Notifikasi tetap terlihat.", "Notifikasi", "Posisi", "Jarak tepi layar", "Tes notifikasi", "Otomatis (disarankan)", "Kanan atas", "Kiri atas", "Kanan bawah", "Kiri bawah", "Tengah bawah", "Otomatis: kanan atas saat jendela, tengah bawah saat layar penuh." },
        { "Recommandé : plein écran. Notifications dans le cadre du téléphone.", "Notifications", "Position", "Marge de l’écran", "Tester une notification", "Auto (recommandé)", "En haut à droite", "En haut à gauche", "En bas à droite", "En bas à gauche", "En bas au centre", "Auto : en haut à droite en fenêtre, en bas au centre en plein écran." }
    };
    const int lang = (selectedLanguage >= 0 && selectedLanguage < LANG_COUNT) ? selectedLanguage : LANG_EN;
    return labels[lang][key];
}

// Première ouverture — parcours guidé inspiré de la maquette ZUKE BR.
// Les cartes utilisent des drapeaux vectoriels (pas d'emoji, donc pas de
// glyphes de drapeaux manquants sur les polices Android).
inline void WizardFlag(ImDrawList* dl, const ImVec2& p, float w, float h, int lang) {
    dl->AddRectFilled(p, ImVec2(p.x+w,p.y+h), IM_COL32(242,242,244,255), 4.0f);
    const float band=w/3.0f, third=h/3.0f;
    switch (lang) {
        case LANG_FR: // France
            dl->AddRectFilled(p, ImVec2(p.x+band,p.y+h), IM_COL32(24,46,171,255), 3.0f);
            dl->AddRectFilled(ImVec2(p.x+2*band,p.y), ImVec2(p.x+w,p.y+h), IM_COL32(238,45,55,255), 3.0f);
            break;
        case LANG_EN: // États-Unis
            dl->AddRectFilled(p, ImVec2(p.x+w,p.y+h), IM_COL32(201,38,56,255), 3.0f);
            for (int r=1;r<13;r+=2)
                dl->AddRectFilled(ImVec2(p.x,p.y+h*r/13.0f),ImVec2(p.x+w,p.y+h*(r+1)/13.0f),IM_COL32(245,245,245,255));
            dl->AddRectFilled(p,ImVec2(p.x+w*0.43f,p.y+h*7/13.0f),IM_COL32(33,54,112,255),2.0f);
            break;
        case LANG_PTBR: // Brésil
            dl->AddRectFilled(p,ImVec2(p.x+w,p.y+h),IM_COL32(5,139,76,255),4.0f);
            dl->AddQuadFilled(ImVec2(p.x+w*0.5f,p.y+h*0.1f),ImVec2(p.x+w*0.92f,p.y+h*0.5f),
                              ImVec2(p.x+w*0.5f,p.y+h*0.9f),ImVec2(p.x+w*0.08f,p.y+h*0.5f),IM_COL32(255,218,41,255));
            dl->AddCircleFilled(ImVec2(p.x+w*.5f,p.y+h*.5f),h*.22f,IM_COL32(17,58,132,255));
            break;
        case LANG_ES: // Espagne
            dl->AddRectFilled(p,ImVec2(p.x+w,p.y+h),IM_COL32(187,22,40,255),4.0f);
            dl->AddRectFilled(ImVec2(p.x,p.y+h*.25f),ImVec2(p.x+w,p.y+h*.75f),IM_COL32(250,196,39,255));
            break;
        case LANG_IT: // Italie
            dl->AddRectFilled(p,ImVec2(p.x+band,p.y+h),IM_COL32(0,151,89,255),3.0f);
            dl->AddRectFilled(ImVec2(p.x+band*2,p.y),ImVec2(p.x+w,p.y+h),IM_COL32(210,44,62,255),3.0f);
            break;
        case LANG_RU: // Russie
            dl->AddRectFilled(ImVec2(p.x,p.y+third),ImVec2(p.x+w,p.y+2*third),IM_COL32(33,69,155,255));
            dl->AddRectFilled(ImVec2(p.x,p.y+2*third),ImVec2(p.x+w,p.y+h),IM_COL32(209,43,53,255));
            break;
        case LANG_ID: // Indonésie
            dl->AddRectFilled(p,ImVec2(p.x+w,p.y+h*.5f),IM_COL32(219,27,40,255),3.0f);
            break;
    }
    dl->AddRect(p,ImVec2(p.x+w,p.y+h),IM_COL32(255,255,255,60),4.0f);
}

inline bool WizardButton(const char* id, const char* label, const ImVec2& xy, const ImVec2& size,
                         bool primary, float radius) {
    ImGui::SetCursorScreenPos(xy);
    const bool clicked=ImGui::InvisibleButton(id,size);
    const bool hover=ImGui::IsItemHovered();
    const ImVec2 end(xy.x+size.x,xy.y+size.y);
    ImDrawList* dl=ImGui::GetWindowDrawList();
    dl->AddRectFilled(xy,end,primary ? (hover ? IM_COL32(207,20,38,255) : IM_COL32(159,10,25,247)) :
                      (hover ? IM_COL32(62,21,30,247) : IM_COL32(20,10,16,242)),radius);
    dl->AddRect(xy,end,primary ? kRedLight : IM_COL32(174,34,47,223),radius,0,primary?1.6f:1.0f);
    const ImVec2 text=ImGui::CalcTextSize(label);
    dl->AddText(ImVec2(xy.x+(size.x-text.x)*.5f, xy.y+(size.y-text.y)*.5f),kText,label);
    return clicked;
}

inline void WizardLangCard(int lang, const char* name, const ImVec2& xy, const ImVec2& size, float u) {
    ImGui::PushID(lang);
    ImGui::SetCursorScreenPos(xy);
    const bool clicked=ImGui::InvisibleButton("##wlang",size);
    const bool hovered=ImGui::IsItemHovered();
    const bool selected=selectedLanguage==lang;
    const ImVec2 end(xy.x+size.x,xy.y+size.y);
    ImDrawList* dl=ImGui::GetWindowDrawList();
    const float r=10.0f*u;
    dl->AddRectFilled(xy,end,selected ? IM_COL32(135,12,27,252) : (hovered ? IM_COL32(52,15,26,252) : IM_COL32(20,10,17,237)),r);
    dl->AddRect(xy,end,selected ? kRedLight : IM_COL32(122,26,37,225),r,0,selected ? 2.0f*u : 1.0f);
    WizardFlag(dl,ImVec2(xy.x+14*u,xy.y+(size.y-31*u)*.5f),43*u,31*u,lang);
    const float available=size.x-90*u;
    const std::string label=Ellipsize(name,available);
    const ImVec2 ts=ImGui::CalcTextSize(label.c_str());
    dl->AddText(ImVec2(xy.x+72*u,xy.y+(size.y-ts.y)*.5f),kText,label.c_str());
    if(selected) {
        const ImVec2 c(end.x-22*u,xy.y+size.y*.5f);
        dl->AddCircleFilled(c,12*u,IM_COL32(248,248,250,255),20);
        const ImVec2 mark=ImGui::CalcTextSize(ICON_FA_CHECK);
        dl->AddText(ImVec2(c.x-mark.x*.5f,c.y-mark.y*.5f),IM_COL32(177,14,34,255),ICON_FA_CHECK);
    }
    if(clicked) selectedLanguage=lang;
    ImGui::PopID();
}

// Size controls share one column. Conditional help participates in layout.
inline void DrawWizardSizeOptions(float width, float u) {
    ImGui::BeginGroup();
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
    ImGui::TextWrapped("%s : %d%%", NewText(NW_SIZE), (int)(g_MenuScale*100+.5f));
    ImGui::Dummy(ImVec2(0, 8*u));
    ImGui::SetNextItemWidth(width);
    float scale = g_MenuScale;
    if (ImGui::SliderFloat("##zk_wizard_scale", &scale, .65f, 1.35f, "%.2f")) {
        g_MenuScale = ImClamp(scale, .65f, 1.35f);
        g_userScaled = true;
    }
    ImGui::Dummy(ImVec2(0, 12*u));
    const char* presets[] = {"80%", "100%", "120%"};
    const float values[] = {.8f, 1.f, 1.2f};
    const ImVec2 presetPos = ImGui::GetCursorScreenPos();
    const float gap = 12*u, presetWidth = ImMax(1.f, (width-2*gap)/3);
    for (int i=0; i<3; ++i) {
        if (WizardButton(i==0?"##wsmall":i==1?"##wnormal":"##wlarge", presets[i],
                         ImVec2(presetPos.x+i*(presetWidth+gap),presetPos.y),
                         ImVec2(presetWidth,49*u), fabsf(g_MenuScale-values[i])<.045f,9*u)) {
            g_MenuScale=values[i]; g_userScaled=true;
        }
    }
    ImGui::SetCursorScreenPos(ImVec2(presetPos.x,presetPos.y+49*u+16*u));
    const char* fullLabel = selectedLanguage == LANG_FR ? "Menu plein ecran###zk_wizard_fullscreen" : "Fullscreen menu###zk_wizard_fullscreen";
    const char* moveLabel = selectedLanguage == LANG_FR ? "Clavier deplacable###zk_wizard_movable" : "Movable keyboard###zk_wizard_movable";
    ImGui::Checkbox(fullLabel, &g_MenuFullscreen);
    if (g_MenuFullscreen) {
        ImGui::PushStyleColor(ImGuiCol_Text, ColMuted());
        ImGui::TextWrapped("%s", selectedLanguage == LANG_FR ? "Clavier Android natif automatique en plein ecran." : "Native Android keyboard automatically used in fullscreen.");
        ImGui::PopStyleColor();
        ImGui::Dummy(ImVec2(0,6*u));
    }
    ImGui::Checkbox(moveLabel, &g_KeyboardMovable);
    ImGui::PopTextWrapPos();
    ImGui::EndGroup();
}

inline void DrawFirstSetup() {
    // L'assistant ne reparait que si la config manque ou après un reset.
    static bool wasNeeded=false;
    static int page=0;
    if(!g_FirstSetupNeeded) {wasNeeded=false;return;}
    if(!wasNeeded) {page=0;wasNeeded=true;}
    const ImGuiViewport* vp=ImGui::GetMainViewport();
    if(!vp)return;
    const float aw=vp->WorkSize.x, ah=vp->WorkSize.y;
    const float u=ImClamp(ImMin(aw/1380.0f,ah/765.0f),0.45f,1.15f);
    const bool wide=(aw>ah*1.30f) && aw>680.0f;
    const float w=ImMin(1380*u,aw*.96f),h=ImMin(765*u,ah*.94f);
    const ImVec2 pos(vp->WorkPos.x+(aw-w)*.5f,vp->WorkPos.y+(ah-h)*.5f);
    ImGui::SetNextWindowPos(ImVec2(pos.x+w*.5f,pos.y+h*.5f),ImGuiCond_Always,ImVec2(.5f,.5f));
    ImGui::SetNextWindowSize(ImVec2(w,h),ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,14.0f*u);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,1.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(0,0));
    ImGui::PushStyleColor(ImGuiCol_WindowBg,ImVec4(.054f,.014f,.025f,.99f));
    ImGui::PushStyleColor(ImGuiCol_Border,ImVec4(.97f,.12f,.18f,.92f));
    ImGui::OpenPopup("##zk_initial_setup");
    if(ImGui::BeginPopupModal("##zk_initial_setup",nullptr,ImGuiWindowFlags_NoTitleBar |
                              ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::SetWindowFontScale(ImClamp(u,.72f,1.1f));
        ImDrawList* dl=ImGui::GetWindowDrawList();
        const ImVec2 a=ImGui::GetWindowPos();
        const float side=wide?218*u:0.0f;
        const float pad=wide?36*u:18*u;
        const float right=a.x+w-24*u;
        const float left=a.x+side+pad;
        const float innerW=right-left;
        const float textSize=ImGui::GetFontSize();
        dl->AddRectFilled(a,ImVec2(a.x+w,a.y+h),IM_COL32(15,5,10,253),14*u);
        const GLuint tex=BackgroundTexture();
        if(tex) dl->AddImageRounded(AsImTex(tex),ImVec2(a.x+2*u,a.y+2*u),ImVec2(a.x+w-2*u,a.y+h-2*u),
                                    ImVec2(0,0),ImVec2(1,1),IM_COL32(255,255,255,86),13*u);
        dl->AddRectFilledMultiColor(ImVec2(a.x+side,a.y+2*u),ImVec2(a.x+w-2*u,a.y+h-2*u),
                                    IM_COL32(12,4,9,237),IM_COL32(12,4,9,144),IM_COL32(12,4,9,144),IM_COL32(12,4,9,220));
        if(wide){
            dl->AddRectFilled(a,ImVec2(a.x+side,a.y+h),IM_COL32(10,7,11,243),12*u,ImDrawFlags_RoundCornersLeft);
            dl->AddLine(ImVec2(a.x+side,a.y+20*u),ImVec2(a.x+side,a.y+h-20*u),IM_COL32(200,34,47,170),1.2f*u);
            const GLuint logo=LogoTexture();
            if(logo)dl->AddImageRounded(AsImTex(logo),ImVec2(a.x+48*u,a.y+26*u),ImVec2(a.x+(side/u-48)*u,a.y+164*u),
                                       ImVec2(0,0),ImVec2(1,1),IM_COL32_WHITE,68*u);
            dl->AddText(ImVec2(a.x+26*u,a.y+182*u),IM_COL32(255,101,103,255),"LAST DAY ON EARTH");
            dl->AddLine(ImVec2(a.x+20*u,a.y+212*u),ImVec2(a.x+side-20*u,a.y+212*u),IM_COL32(158,26,37,220),1.0f*u);
            const char* tabs[]={TR(ct_player),TR(zk_sec_camera),TR(zk_tab_gm),TR(zk_tab_sfeat),TR(zk_tab_setting)};
            const char* glyphs[]={ICON_FA_USER,ICON_FA_CAMERA,ICON_FA_GAMEPAD,ICON_FA_STAR,ICON_FA_GEAR};
            for(int i=0;i<5;i++){
                const float y=a.y+(244+i*60)*u;
                const bool active=i==2;
                if(active)dl->AddRectFilled(ImVec2(a.x+10*u,y-10*u),ImVec2(a.x+side-10*u,y+34*u),IM_COL32(139,13,29,235),9*u);
                dl->AddText(ImVec2(a.x+22*u,y),active?kText:kMuted,glyphs[i]);
                const std::string txt=Ellipsize(tabs[i],side-70*u);
                dl->AddText(ImVec2(a.x+55*u,y),active?kText:kMuted,txt.c_str());
            }
            dl->AddText(ImVec2(a.x+20*u,a.y+h-36*u),IM_COL32(255,90,94,236),"ZUKE BR / RED EDITION");
        }
        dl->AddRect(ImVec2(a.x+1*u,a.y+1*u),ImVec2(a.x+w-1*u,a.y+h-1*u),IM_COL32(255,42,60,236),14*u,0,1.6f*u);

        // Le choix de langue ne bouge pas le menu : aucune hauteur dynamique
        // n'est injectée dans la mise en page lorsqu'on sélectionne une carte.
        const float headerY=a.y+32*u;
        dl->AddRectFilled(ImVec2(left,headerY),ImVec2(left+150*u,headerY+31*u),IM_COL32(34,12,20,243),16*u);
        dl->AddRect(ImVec2(left,headerY),ImVec2(left+150*u,headerY+31*u),kRedLight,16*u);
        char stage[56];snprintf(stage,sizeof(stage),page==0?"1 / 2":"2 / 2");
        dl->AddText(ImVec2(left+53*u,headerY+7*u),kText,stage);
        const char* heading=page==0?NewText(NW_WELCOME):NewText(NW_SIZE);
        // Keep the heading inside its reserved row, even at 135% in portrait.
        float headingSize=ImMin(textSize*2.35f,53*u);
        const float headingWidth=ImGui::GetFont()->CalcTextSizeA(headingSize,FLT_MAX,0,heading).x;
        if(headingWidth>innerW) headingSize*=innerW/headingWidth;
        dl->AddText(ImGui::GetFont(),headingSize,ImVec2(left,a.y+91*u),kText,heading);
        const std::string introHelp=Ellipsize(page==0?NewText(NW_CHOOSE_LANG):NewText(NW_SIZE_HELP),innerW);
        dl->AddText(ImVec2(left,a.y+154*u),IM_COL32(203,194,198,255),introHelp.c_str());

        const float footer=a.y+h-80*u;
        const float bodyTop=a.y+211*u;
        const float previewW=wide?innerW*.33f:0.0f;
        const float sectionGap=wide?24*u:0.0f;
        const float cardsW=innerW-previewW-sectionGap;
        if(page==0){
            const int order[]={LANG_FR,LANG_EN,LANG_PTBR,LANG_ES,LANG_IT,LANG_RU,LANG_ID};
            const char* names[]={"Français","English","Português","Español","Italiano","Русский","Indonesia"};
            const int cols=wide?2:2;
            const float gap=12*u, cardW=(cardsW-gap*(cols-1))/cols;
            const float rowH=68*u;
            for(int i=0;i<7;i++){
                const int col=i%cols,row=i/cols;
                WizardLangCard(order[i],names[i],ImVec2(left+col*(cardW+gap),bodyTop+row*(rowH+13*u)),ImVec2(cardW,rowH),u);
            }
        } else {
            const ImVec2 controlsPos(left+4*u,bodyTop+20*u);
            // The footer remains reachable if a narrow display needs more text
            // lines. Only this column scrolls, not the sidebar or the footer.
            ImGui::SetCursorScreenPos(controlsPos);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(0,0));
            ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize,6*u);
            ImGui::BeginChild("##zk_wizard_size_options",ImVec2(cardsW-8*u,ImMax(1.f,footer-30*u-controlsPos.y)),false,
                              ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove);
            DrawWizardSizeOptions(ImMax(1.f,ImGui::GetContentRegionAvail().x-10*u),u);
            ImGui::EndChild();
            ImGui::PopStyleVar(2);
        }

        if(wide){
            const float x=left+cardsW+sectionGap;
            const ImVec2 p(x,bodyTop),q(x+previewW,bodyTop+342*u);
            dl->AddRectFilled(p,q,IM_COL32(13,6,11,246),13*u);
            dl->AddRect(p,q,IM_COL32(194,40,54,220),13*u);
            dl->AddText(ImVec2(x+20*u,bodyTop+22*u),kRedLight,ICON_FA_EYE);
            dl->AddText(ImVec2(x+51*u,bodyTop+22*u),kText,NewText(NW_PREVIEW));
            const std::string previewHelp=Ellipsize(NewText(NW_PREVIEW_HELP),previewW-40*u);
            dl->AddText(ImVec2(x+20*u,bodyTop+61*u),kMuted,previewHelp.c_str());
            const char* menuItems[]={TR(ctl_task),TR(ctl_inbox),TR(ctl_backpack),TR(ctl_pets)};
            const char* menuIcons[]={ICON_FA_CLIPBOARD_LIST,ICON_FA_INBOX,ICON_FA_SUITCASE,ICON_FA_PAW};
            for(int i=0;i<4;i++){
                const float y=bodyTop+(103+i*54)*u;
                dl->AddRectFilled(ImVec2(x+16*u,y),ImVec2(x+previewW-16*u,y+45*u),
                                  i==0?IM_COL32(132,13,27,255):IM_COL32(31,13,22,250),8*u);
                dl->AddRect(ImVec2(x+16*u,y),ImVec2(x+previewW-16*u,y+45*u),
                            i==0?kRedLight:IM_COL32(110,38,50,200),8*u);
                dl->AddText(ImVec2(x+29*u,y+13*u),kText,menuIcons[i]);
                const std::string name=Ellipsize(menuItems[i],previewW-100*u);
                dl->AddText(ImVec2(x+65*u,y+13*u),kText,name.c_str());
            }
        }
        // Pied fixe : reste dans la fenêtre même quand la taille du menu varie.
        dl->AddLine(ImVec2(left,footer-18*u),ImVec2(right,footer-18*u),IM_COL32(173,30,44,160),1.0f);
        if(wide){
            const std::string msg=Ellipsize(NewText(NW_SETTINGS_HINT),innerW*.40f);
            dl->AddText(ImVec2(left,footer+16*u),kMuted,msg.c_str());
        }
        const float btnW=wide?184*u:(innerW-14*u)*.5f;
        const float rightBtnX=right-btnW;
        const float leftBtnX=rightBtnX-btnW-12*u;
        if(WizardButton("##zk_wizard_back",page==0?NewText(NW_LATER):NewText(NW_BACK),
                        ImVec2(leftBtnX,footer),ImVec2(btnW,48*u),false,10*u)){
            if(page==0) page=1; else page=0;
        }
        if(WizardButton("##zk_wizard_next",page==0?NewText(NW_CONTINUE):NewText(NW_FINISH),
                        ImVec2(rightBtnX,footer),ImVec2(btnW,48*u),true,10*u)){
            if(page==0) page=1;
            else {
                g_userScaled=true;
                if(SaveConfig()){
                    g_FirstSetupNeeded=false;
                    g_FirstSetupComplete=true;
                    page=0;
                    ImGui::CloseCurrentPopup();
                } else ShowToast(TR(cfg_save_fail),false);
            }
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);
}

inline void DrawSettings() {
    const float s = S();
    const float gap = 12.0f * s;
    const float colW = (ImGui::GetContentRegionAvail().x - gap) * 0.5f;
    const ImVec4 muted = ImGui::ColorConvertU32ToFloat4(kMuted);
    bool openScrollTutorial = false;

    BeginCard("##zk_set_l", ImVec2(colW, 0.0f));
    SectionTitle(ICON_FA_PALETTE, TR(zk_sec_custom));
    ImGui::TextUnformatted(TR(config_language));
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    // La langue du menu est aussi la source des noms d'items (I2). Persister
    // le choix tout de suite permet au cache des noms de se recharger dans la
    // bonne langue des la frame suivante, y compris apres un redemarrage.
    if (ImGui::Combo("##zk_lang", &selectedLanguage, languageOptions, LANG_COUNT)) SaveConfig();
    ImGui::Dummy(ImVec2(0.0f, 6.0f * s));
    RowSlider("##zk_iconscale", TR(lbl_scale), &g_IconScale, 0.4f, 2.0f, "%.1f");
    RowSlider("##zk_iconalpha", TR(lbl_alpha), &g_IconAlpha, 0.2f, 1.0f, "%.1f");
    if (RowToggle("##zk_opaque", TR(zk_opaque_bg), &g_OpaqueBg)) { ShowToastToggle(TR(zk_opaque_bg), g_OpaqueBg); SaveConfig(); }
    ImGui::Dummy(ImVec2(0.0f, 10.0f * s));

    SectionTitle(ICON_FA_SCROLL, TR(zk_sec_scroll));
    if (RowSlider("##zk_scrollbar_width", TR(zk_scrollbar_width), &g_ScrollbarWidth, 8.0f, 48.0f, "%.0f")) SaveConfig();
    char scrollHelpBtn[128]; snprintf(scrollHelpBtn, sizeof(scrollHelpBtn), "%s  %s", ICON_FA_CIRCLE_INFO, TR(zk_scroll_tutorial));
    if (Btn(scrollHelpBtn, ImVec2(-1.0f, 0.0f), BTN_SECONDARY))
        openScrollTutorial = true;
    ImGui::Dummy(ImVec2(0.0f, 10.0f * s));

    SectionTitle(ICON_FA_KEYBOARD, TR(zk_sec_keyboard));
    if (g_MenuFullscreen) {
        ImGui::TextWrapped("%s", selectedLanguage == LANG_FR ? "En plein ecran, le clavier Android natif est active automatiquement." : "In fullscreen, the native Android keyboard is automatically enabled.");
    } else if (RowToggle("##zk_nativekb", TR(zk_native_kb), &g_UseNativeKeyboard)) { ShowToastToggle(TR(zk_native_kb), g_UseNativeKeyboard); SaveConfig(); }
    if ((g_MenuFullscreen || g_UseNativeKeyboard) && !NativeKeyboardAvailable()) {
        ImGui::PushStyleColor(ImGuiCol_Text, muted);
        ImGui::TextWrapped("%s", TR(zk_native_kb_off));
        ImGui::PopStyleColor();
    }
    EndCard();

    ImGui::SameLine(0.0f, gap);

    BeginCard("##zk_set_r", ImVec2(0.0f, 0.0f));
    SectionTitle(ICON_FA_FLOPPY_DISK, TR(zk_sec_menu));
    char save_btn[128], load_btn[128];
    snprintf(save_btn, sizeof(save_btn), "%s  %s", ICON_FA_FLOPPY_DISK, TR(btn_save));
    snprintf(load_btn, sizeof(load_btn), "%s  %s", ICON_FA_DOWNLOAD, TR(btn_load));
    const float hw = (ImGui::GetContentRegionAvail().x - 8.0f * s) * 0.5f;
    if (RedButton("##zk_save", save_btn, ImVec2(hw, 44.0f * s), true)) {
        if (SaveConfig()) ShowToastInfo(TR(cfg_saved), TR(cfg_saved_sub));
        else              ShowToast(TR(cfg_save_fail), false);
    }
    ImGui::SameLine(0.0f, 8.0f * s);
    if (RedButton("##zk_load", load_btn, ImVec2(hw, 44.0f * s))) {
        if (LoadConfig()) ShowToastInfo(TR(cfg_loaded), TR(cfg_loaded_sub));
        else              ShowToast(TR(cfg_none), false);
    }
    {   // ou est le fichier (aide au diagnostic) + sauvegarde automatique
        ImGui::PushStyleColor(ImGuiCol_Text, muted);
        ImGui::TextWrapped("%s", TR(cfg_auto_note));
        ImGui::SetWindowFontScale(0.8f);
        ImGui::TextWrapped("%s", ConfigPath().c_str());
        ImGui::SetWindowFontScale(1.0f);
        ImGui::PopStyleColor();
    }
    ImGui::Dummy(ImVec2(0.0f, 12.0f * s));

    // Bulle : tap = ouvrir/fermer, glisser = deplacer (gestes dans OpenIcon) +
    // taille du menu. Boutons -/+ plutot qu'un slider : le menu change de taille
    // sous le doigt, un slider "suivrait" son propre deplacement.
    SectionTitle(ICON_FA_CIRCLE_DOT, TR(zk_sec_bubble));
    ImGui::PushStyleColor(ImGuiCol_Text, muted);
    ImGui::TextWrapped("%s", TR(zk_bubble_hint));
    ImGui::PopStyleColor();
    ImGui::Text("%s: %d%%", TR(zk_menu_size), (int)(g_MenuScale * 100.0f + 0.5f));
    const float bw = (ImGui::GetContentRegionAvail().x - 2.0f * 8.0f * s) / 3.0f;
    const ImVec2 bsz(bw, 42.0f * s);
    if (RedButton("##zk_sz_dn", ICON_FA_MINUS, bsz)) { g_MenuScale = ImMax(0.65f, g_MenuScale - 0.1f); g_userScaled = true; SaveConfig(); }
    ImGui::SameLine(0.0f, 8.0f * s);
    if (RedButton("##zk_sz_up", ICON_FA_PLUS, bsz))  { g_MenuScale = ImMin(1.35f, g_MenuScale + 0.1f); g_userScaled = true; SaveConfig(); }
    ImGui::SameLine(0.0f, 8.0f * s);
    if (RedButton("##zk_sz_auto", TR(zk_auto), bsz, !g_userScaled)) { g_userScaled = false; SaveConfig(); }
    ImGui::Spacing();
    float sizeSlider = ImClamp(g_MenuScale, 0.65f, 1.35f);
    if (RowSlider("##zk_menu_size_slider", NewText(NW_SIZE), &sizeSlider, 0.65f, 1.35f, "%.2f")) {
        g_MenuScale = sizeSlider;
        g_userScaled = true;
        SaveConfig();
    }
    if (RowToggle("##zk_fullscreen", NewText(NW_FULL), &g_MenuFullscreen)) SaveConfig();
    Note(ToastSetting(TS_FULL_RECOMMENDED));
    ImGui::Spacing();
    SectionTitle(ICON_FA_BELL, ToastSetting(TS_TITLE));
    Label(ToastSetting(TS_ANCHOR));
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    const char* anchorLabels[] = { ToastSetting(TS_AUTO), ToastSetting(TS_TOP_RIGHT), ToastSetting(TS_TOP_LEFT),
                                   ToastSetting(TS_BOTTOM_RIGHT), ToastSetting(TS_BOTTOM_LEFT), ToastSetting(TS_BOTTOM_CENTER) };
    int anchor = ImClamp((int)(g_ToastAnchor + 0.5f), 0, 5);
    if (ImGui::Combo("##zk_toast_anchor", &anchor, anchorLabels, 6)) {
        g_ToastAnchor = (float)anchor;
        SaveConfig();
        ShowToastInfo(ToastSetting(TS_TITLE), anchorLabels[anchor]);
    }
    if (RowSlider("##zk_toast_margin", ToastSetting(TS_MARGIN), &g_ToastMargin, 8.0f, 56.0f, "%.0f")) SaveConfig();
    Note(ToastSetting(TS_HELP));
    if (Btn(ToastSetting(TS_PREVIEW), ImVec2(-1.0f, 0.0f), BTN_SECONDARY))
        ShowToastInfo(ToastSetting(TS_TITLE), ToastSetting(TS_PREVIEW));
    ImGui::Spacing();
    if (Btn(NewText(NW_RESET), ImVec2(-1.0f, 0.0f), BTN_DANGER)) ImGui::OpenPopup("##zk_reset_confirm");
    if (ImGui::BeginPopupModal("##zk_reset_confirm", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextWrapped("%s", NewText(NW_CONFIRM_RESET));
        ImGui::TextWrapped("%s", NewText(NW_RESET_HINT));
        if (Btn(NewText(NW_CANCEL), ImVec2(125.0f * s, 0.0f))) ImGui::CloseCurrentPopup();
        ImGui::SameLine();
        if (Btn(NewText(NW_CONTINUE), ImVec2(125.0f * s, 0.0f), BTN_DANGER)) {
            const bool removed = DeleteAndResetMenuConfig();
            ImGui::CloseCurrentPopup();
            if (!removed) ShowToast(TR(cfg_save_fail), false);
        }
        ImGui::EndPopup();
    }
    EndCard();

    // Ouvrir le popup depuis la fenetre principale (et non depuis une Card,
    // qui est un child ImGui avec une pile d'ID differente).
    if (openScrollTutorial) ImGui::OpenPopup("##zk_scroll_tutorial");
    DrawScrollTutorial();
}

// ── Onglet lateral (repris de project : SideTab) ──────────────────────
inline bool SideTab(const char* name, const char* glyph, int index, const ImVec2& place, const ImVec2& dims) {
    UiState& st = State();
    const float s = S();
    ImGui::SetCursorPos(place);
    ImGui::PushID(index);
    const bool sel = (st.tab == index);          // fige AVANT le clic
    const bool pressed = ImGui::InvisibleButton("##nav", dims);
    const float threshold = 12.0f*s;
    const bool moved = ImGui::GetIO().MouseDragMaxDistanceSqr[0] > threshold*threshold;
    // Touch scrolling is shared by every panel (Input/MenuInput.h).
    const bool hover = ImGui::IsItemHovered();
    const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = 8.0f * s;
    if (sel) {
        dl->AddRectFilled(ImVec2(mn.x - 3.0f, mn.y - 2.0f), ImVec2(mx.x + 2.0f, mx.y + 2.0f), IM_COL32(190, 10, 17, 58), rr + 2.0f);
        dl->AddRectFilled(mn, mx, IM_COL32(122, 12, 23, 215), rr);
        dl->AddRect(mn, mx, IM_COL32(255, 58, 62, 230), rr, 0, 1.2f);
        dl->AddRectFilled(ImVec2(mn.x, mn.y + 6.0f * s), ImVec2(mn.x + 3.0f * s, mx.y - 6.0f * s), kRedLight, 2.0f);
    } else if (hover) {
        dl->AddRectFilled(mn, mx, IM_COL32(70, 20, 28, 150), rr);
    }
    const float fy = mn.y + (dims.y - ImGui::GetFontSize()) * 0.5f;
    dl->AddText(ImVec2(mn.x + 17.0f * s, fy), sel ? IM_COL32(255, 242, 242, 255) : IM_COL32(172, 157, 162, 255), glyph);
    dl->AddText(ImVec2(mn.x + 50.0f * s, fy), sel ? kText : kMuted, name);
    ImGui::PopID();
    return pressed && !moved;
}

// ── Cadre complet du menu ─────────────────────────────────────────────
//  Pile de styles : 6 PushStyleVar + 15 PushStyleColor AVANT Begin, depiles
//  APRES End (toujours, quel que soit le retour de Begin).
inline void Render() {
    UiState& st = State();
    const float s = S();

    // Navigation demandee par la roue radiale (appui long sur la bulle) :
    // g_radialGoto = une page du Game Manager (CTRL_*).
    if (g_radialGoto >= 0) {
        st.tab = TAB_GM;
        st.gmCtrl = g_radialGoto;
        g_radialGoto = -1;
    }

    // Fondu d'ouverture : Render() n'est appele que menu ouvert ; s'il n'a pas
    // tourne au frame precedent, le menu vient d'etre (re)ouvert -> on repart de 0.
    static int lastFrame = -10;
    const int frame = ImGui::GetFrameCount();
    if (frame - lastFrame > 1) st.anim = 0.0f;
    lastFrame = frame;
    st.anim += (1.0f - st.anim) * (1.0f - expf(-17.0f * Dt()));

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float w = g_MenuFullscreen ? vp->WorkSize.x : ImMin(1100.0f * s, vp->WorkSize.x * 0.94f);
    const float h = g_MenuFullscreen ? vp->WorkSize.y : ImMin(640.0f * s, vp->WorkSize.y * 0.90f);
    const ImVec2 pos(vp->WorkPos.x + (vp->WorkSize.x - w) * 0.5f, vp->WorkPos.y + (vp->WorkSize.y - h) * 0.5f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 16.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.2f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 10.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, ImClamp(g_ScrollbarWidth, 8.0f, 48.0f) * s);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImClamp(st.anim, 0.05f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.83f, 0.12f, 0.16f, 0.92f));
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(kText));
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, ImGui::ColorConvertU32ToFloat4(kMuted));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.19f, 0.055f, 0.079f, 0.95f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.45f, 0.077f, 0.104f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.64f, 0.09f, 0.13f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.10f, 0.045f, 0.06f, 0.92f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.21f, 0.06f, 0.085f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.26f, 0.07f, 0.095f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.96f, 0.16f, 0.20f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4(1.0f, 0.32f, 0.35f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 0.23f, 0.29f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.55f, 0.12f, 0.14f, 0.7f));

    ImGui::SetNextWindowPos(pos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(w, h), ImGuiCond_Always);
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus |
                                   ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
    if (ImGui::Begin("##zuke_br_menu", nullptr, flags)) {
        const float side = ImClamp(w * 0.19f, 170.0f * s, 240.0f * s);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 root = ImGui::GetWindowPos();

        // Fond ZUKE BR sur la draw-list PARENTE, avant tout enfant : visible
        // derriere la sidebar et le contenu (enfants en NoBackground).
        //  "Remover fundo transparente" : sous-couche pleine + image 100 % opaque
        //  (le jeu ne se voit plus a travers le menu).
        const GLuint bg = BackgroundTexture();
        if (g_OpaqueBg)
            dl->AddRectFilled(ImVec2(root.x + 2.0f, root.y + 2.0f), ImVec2(root.x + w - 2.0f, root.y + h - 2.0f),
                              IM_COL32(12, 6, 9, 255), 14.0f * s);
        if (bg) {
            dl->AddImageRounded(AsImTex(bg), ImVec2(root.x + 2.0f, root.y + 2.0f), ImVec2(root.x + w - 2.0f, root.y + h - 2.0f),
                                ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, g_OpaqueBg ? 255 : 239), 14.0f * s);
            dl->AddRectFilledMultiColor(ImVec2(root.x + 3.0f, root.y + 3.0f), ImVec2(root.x + w - 3.0f, root.y + h - 3.0f),
                                        IM_COL32(5, 3, 7, 120), IM_COL32(5, 3, 7, 40), IM_COL32(5, 3, 7, 40), IM_COL32(5, 3, 7, 120));
        } else {
            dl->AddRectFilled(ImVec2(root.x + 2.0f, root.y + 2.0f), ImVec2(root.x + w - 2.0f, root.y + h - 2.0f),
                              IM_COL32(15, 6, 10, 242), 14.0f * s);
        }
        dl->AddRectFilled(ImVec2(root.x + 1.0f, root.y + 1.0f), ImVec2(root.x + side, root.y + h - 1.0f),
                          IM_COL32(12, 8, 12, g_OpaqueBg ? 245 : 170), 14.0f * s, ImDrawFlags_RoundCornersLeft);
        dl->AddLine(ImVec2(root.x + side, root.y + 20.0f * s), ImVec2(root.x + side, root.y + h - 20.0f * s),
                    IM_COL32(217, 39, 49, 138), 1.0f);
        dl->AddRect(ImVec2(root.x + 1.0f, root.y + 1.0f), ImVec2(root.x + w - 1.0f, root.y + h - 1.0f),
                    IM_COL32(248, 32, 46, 214), 15.0f * s, 0, 1.5f);
        dl->AddLine(ImVec2(root.x + 28.0f * s, root.y + 3.0f), ImVec2(root.x + w - 28.0f * s, root.y + 3.0f),
                    IM_COL32(242, 45, 55, 136), 1.4f);

        const char* names[TAB_COUNT] = { TR(ct_player), TR(zk_sec_camera), TR(zk_tab_gm), TR(zk_tab_sfeat), TR(zk_tab_setting) };
        const char* icons[TAB_COUNT] = { ICON_FA_USER, ICON_FA_CAMERA, ICON_FA_GAMEPAD, ICON_FA_STAR, ICON_FA_GEAR };

        // Titre de l'onglet courant (barre du haut) + bouton fermer. La page
        // Camera a son propre grand en-tete (maquette) : pas de doublon.
        if (st.tab != TAB_CAMERA) {
            char title[128];
            snprintf(title, sizeof(title), "%s  %s", icons[st.tab], names[st.tab]);
            dl->AddText(ImVec2(root.x + side + 18.0f * s, root.y + 18.0f * s), kText, title);
        }
        ImGui::SetCursorPos(ImVec2(w - 46.0f * s, 12.0f * s));
        if (ImGui::InvisibleButton("##zuke_close", ImVec2(32.0f * s, 32.0f * s))) g_ShowMenu = false;
        {
            const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
            const ImVec2 c((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
            dl->AddCircleFilled(c, 16.0f * s, ImGui::IsItemHovered() ? IM_COL32(125, 16, 26, 255) : IM_COL32(35, 24, 30, 255), 24);
            dl->AddCircle(c, 16.0f * s, IM_COL32(210, 22, 30, 200), 24, 1.2f);
            const ImVec2 xs = ImGui::CalcTextSize(ICON_FA_XMARK);
            dl->AddText(ImVec2(c.x - xs.x * 0.5f, c.y - xs.y * 0.5f), kText, ICON_FA_XMARK);
        }

        // ── Sidebar : logo + 5 onglets ──
        ImGui::SetCursorPos(ImVec2(0.0f, 0.0f));
        ImGui::BeginChild("##zuke_sidebar", ImVec2(side, h), false,
                          ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        {
            ImDrawList* sdl = ImGui::GetWindowDrawList();
            const ImVec2 o = ImGui::GetWindowPos();
            const float logoSz = ImClamp(h * 0.17f, 48.0f * s, 116.0f * s);
            const GLuint logo = LogoTexture();
            if (logo) sdl->AddImage(AsImTex(logo), ImVec2(o.x + (side - logoSz) * 0.5f, o.y + 16.0f * s),
                                    ImVec2(o.x + (side + logoSz) * 0.5f, o.y + 16.0f * s + logoSz));
            else      sdl->AddText(ImVec2(o.x + 24.0f * s, o.y + 37.0f * s), kText, "ZUKE BR");
            const char* sub = "LAST DAY ON EARTH";
            const ImVec2 subSz = ImGui::CalcTextSize(sub);
            sdl->AddText(ImVec2(o.x + (side - subSz.x) * 0.5f, o.y + logoSz + 24.0f * s), kRedLight, sub);
            const float menuTop = logoSz + 54.0f * s;
            sdl->AddLine(ImVec2(o.x + 18.0f * s, o.y + menuTop - 14.0f * s), ImVec2(o.x + side - 18.0f * s, o.y + menuTop - 14.0f * s),
                         IM_COL32(207, 29, 40, 166), 1.5f);
            // A separate scrolling area keeps all five tabs reachable on short
            // displays, without overlapping the existing credits shortcut.
            const float navHeight = ImMax(32.0f * s, h - 86.0f * s - menuTop);
            ImGui::SetCursorPos(ImVec2(0,menuTop));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(0,0));
            ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize,4.0f*s);
            ImGui::BeginChild("##zuke_navigation",ImVec2(side,navHeight),false,
                              ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove);
            const float tabH = 46.0f * s, tabStep = 53.0f * s;
            for (int i = 0; i < TAB_COUNT; i++) {
                if (SideTab(names[i], icons[i], i, ImVec2(10.0f*s, i*tabStep), ImVec2(side-20.0f*s,tabH)))
                    st.tab = i;
            }
            ImGui::EndChild();
            ImGui::PopStyleVar(2);
            // Acces Credits : uniquement la couronne, proprement alignee juste
            // au-dessus de la signature de la sidebar (hors barre haute).
            const ImVec2 creditPos((side - 42.0f * s) * 0.5f, h - 76.0f * s);
            ImGui::SetCursorPos(creditPos);
            const bool creditActive = (st.tab == TAB_GM && st.gmCtrl == CTRL_CREDITS);
            const bool creditClick = ImGui::InvisibleButton("##zuke_credits", ImVec2(42.0f * s, 32.0f * s));
            const bool creditHover = ImGui::IsItemHovered();
            const ImVec2 ca = ImGui::GetItemRectMin(), cb = ImGui::GetItemRectMax();
            if (creditActive || creditHover)
                sdl->AddRectFilled(ca, cb, IM_COL32(178, 18, 29, creditActive ? 205 : 125), 9.0f * s);
            sdl->AddRect(ca, cb, creditActive ? kRedLight : IM_COL32(132, 22, 30, 190), 9.0f * s);
            const ImVec2 crown = ImGui::CalcTextSize(ICON_FA_CROWN);
            sdl->AddText(ImVec2((ca.x + cb.x - crown.x) * 0.5f, (ca.y + cb.y - crown.y) * 0.5f),
                         creditActive ? kText : kRedLight, ICON_FA_CROWN);
            if (creditClick) { st.tab = TAB_GM; st.gmCtrl = CTRL_CREDITS; }
            sdl->AddText(ImVec2(o.x + 22.0f * s, o.y + h - 31.0f * s), IM_COL32(240, 70, 73, 178), "ZUKE BR  /  RED EDITION");
        }
        ImGui::EndChild();

        // ── Contenu de l'onglet ──
        ImGui::SetCursorPos(ImVec2(side + 10.0f * s, 54.0f * s));
        ImGui::BeginChild("##zuke_content", ImVec2(w - side - 20.0f * s, h - 64.0f * s), false, ImGuiWindowFlags_NoBackground);
        {
            // Hors Game Manager : aucune page n'est visible -> le TTL de
            // g_ActiveCtrl s'eteint tout seul et plus aucun scan ne tourne.
            switch (st.tab) {
                case TAB_PLAYER:  DrawPlayer();      break;
                case TAB_CAMERA:  DrawCamera();      break;
                case TAB_GM:      DrawGameManager(); break;
                case TAB_SFEAT:   DrawSFeatures();   break;
                default:          DrawSettings();    break;
            }
        }
        ImGui::EndChild();
    }
    ImGui::End();
    ImGui::PopStyleColor(15);
    ImGui::PopStyleVar(7);
    DrawFirstSetup();
}

} // namespace ZukeBR
