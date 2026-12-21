#pragma once
// =====================================================================
//  ZukeBRCamera.h — onglet Camera (maquette) : en-tete, 4 cartes
//  (Position · Vue · Options visuelles · Presets) + Apply / Reset /
//  Save Preset.
//
//  Dessin uniquement (thread GL). La camera elle-meme est reglee sur le
//  thread du jeu par CameraController.h : ici on modifie g_cam et on pose
//  des demandes. A inclure apres ZukeBRItems.h, avant ZukeBRMenu.h.
// =====================================================================

namespace ZukeBR {

// ── Hauteurs egales sur une ligne de cartes ──────────────────────────
//  Hauteur "naturelle" de chaque carte (frame precedente) ; la plus petite
//  des deux est completee pour s'aligner sur l'autre.
inline std::unordered_map<ImGuiID, float>& CamNat() { static std::unordered_map<ImGuiID, float> m; return m; }
inline float CamRowTarget(const char* a, const char* b) {
    return fmaxf(CamNat()[ImGui::GetID(a)], CamNat()[ImGui::GetID(b)]);
}
inline void CamBoxFill(const char* id, float target) {
    if (Boxes().empty()) return;
    const BoxState& st = Boxes().back();
    const float used = ImGui::GetCursorScreenPos().y - st.p0.y;
    CamNat()[ImGui::GetID(id)] = used;
    const float d = target - used;
    if (d > 1.0f) ImGui::Dummy(ImVec2(1.0f, fmaxf(0.0f, d - ImGui::GetStyle().ItemSpacing.y)));
}

// En-tete de carte : icone rouge + titre + sous-titre.
inline void CamCardHeader(const char* icon, const char* title, const char* sub) {
    const float s = S();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImFont* f = ImGui::GetFont();
    const float fs = ImGui::GetFontSize();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    const float is = fs * 1.45f;
    const ImVec2 isz = f->CalcTextSizeA(is, FLT_MAX, 0.0f, icon);
    const float h = fs * 1.1f + fs * 0.82f + 6.0f * s;
    ImGui::Dummy(ImVec2(w, h));
    dl->AddText(f, is, ImVec2(p.x + 2.0f * s, p.y + (h - isz.y) * 0.5f), kRed, icon);
    const float tx = p.x + fmaxf(isz.x, is) + 14.0f * s;
    TextAt(dl, ImVec2(tx, p.y), kText, title, p.x + w, 1.1f);
    TextAt(dl, ImVec2(tx, p.y + fs * 1.1f + 4.0f * s), kMuted, sub, p.x + w, 0.82f);
    ImGui::Dummy(ImVec2(w, 2.0f * s));
}

// Ligne de curseur (maquette) : icone · libelle · piste rouge · valeur encadree.
inline bool CamSlider(const char* id, const char* icon, const char* label, float* v, float lo, float hi, const char* fmt) {
    ImGuiWindow* win = ImGui::GetCurrentWindow();
    if (win->SkipItems) return false;
    ImGuiContext& g = *GImGui;
    const float s = S();
    const float rowH = fmaxf(38.0f * s, g.FontSize + 14.0f * s);
    const ImVec2 pos = win->DC.CursorPos;
    const float w = ImGui::GetContentRegionAvail().x;
    ImGui::ItemSize(ImRect(pos, ImVec2(pos.x + w, pos.y + rowH)), 0.0f);
    const ImGuiID gid = win->GetID(id);
    const float iconW = 30.0f * s, boxW = 66.0f * s;
    const float labelW = fmaxf(84.0f * s, w * 0.33f);
    const float tx0 = pos.x + iconW + labelW + 6.0f * s;
    const float tx1 = pos.x + w - boxW - 14.0f * s;
    const float cy = pos.y + rowH * 0.5f;
    const ImRect hit(ImVec2(tx0 - 10.0f * s, pos.y), ImVec2(tx1 + 10.0f * s, pos.y + rowH));
    if (!ImGui::ItemAdd(hit, gid)) return false;
    bool hovered = false, held = false;
    ImGui::ButtonBehavior(hit, gid, &hovered, &held);
    bool changed = false;
    if (held && tx1 > tx0 && hi > lo) {
        const float t = ImClamp((g.IO.MousePos.x - tx0) / (tx1 - tx0), 0.0f, 1.0f);
        const float nv = lo + (hi - lo) * t;
        if (nv != *v) { *v = nv; changed = true; ImGui::MarkItemEdited(gid); }
    }
    ImDrawList* dl = win->DrawList;
    const ImVec2 isz = ImGui::CalcTextSize(icon);
    dl->AddText(ImVec2(pos.x + (iconW - isz.x) * 0.5f, cy - isz.y * 0.5f), IM_COL32(200, 190, 194, 255), icon);
    TextAt(dl, ImVec2(pos.x + iconW + 4.0f * s, cy - g.FontSize * 0.475f), kText, label, tx0 - 12.0f * s, 0.95f);

    const float frac = hi > lo ? ImClamp((Ease(gid, *v, 20.0f) - lo) / (hi - lo), 0.0f, 1.0f) : 0.0f;
    const float th = 6.0f * s;
    if (tx1 > tx0) {
        dl->AddRectFilled(ImVec2(tx0, cy - th * 0.5f), ImVec2(tx1, cy + th * 0.5f), IM_COL32(62, 52, 57, 255), th * 0.5f);
        const float fx = tx0 + (tx1 - tx0) * frac;
        if (frac > 0.001f) dl->AddRectFilled(ImVec2(tx0, cy - th * 0.5f), ImVec2(fx, cy + th * 0.5f), kRed, th * 0.5f);
        const float gr = (held ? 10.0f : 8.5f) * s;
        dl->AddCircleFilled(ImVec2(fx, cy), gr + 3.0f * s, IM_COL32(237, 20, 35, hovered || held ? 80 : 52), 20);
        dl->AddCircleFilled(ImVec2(fx, cy), gr, IM_COL32(255, 255, 255, 255), 20);
    }
    const ImVec2 b0(pos.x + w - boxW, cy - 15.0f * s), b1(pos.x + w, cy + 15.0f * s);
    dl->AddRectFilled(b0, b1, IM_COL32(14, 10, 12, 235), 7.0f * s);
    dl->AddRect(b0, b1, held ? kRedLight : IM_COL32(95, 42, 48, 210), 7.0f * s, 0, 1.0f);
    char vb[32];
    snprintf(vb, sizeof(vb), fmt, *v);
    const ImVec2 vs = ImGui::CalcTextSize(vb);
    dl->AddText(ImVec2((b0.x + b1.x - vs.x) * 0.5f, cy - vs.y * 0.5f), kText, vb);
    return changed;
}

// Ligne interrupteur avec icone (le switch est celui du skin : RowToggle).
inline bool CamToggle(const char* id, const char* icon, const char* label, bool* v) {
    const float s = S();
    const float rowH = fmaxf(34.0f * s, ImGui::GetFontSize() + 12.0f * s);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const ImVec2 isz = ImGui::CalcTextSize(icon);
    const float iconW = 30.0f * s;
    ImGui::GetWindowDrawList()->AddText(ImVec2(p.x + (iconW - isz.x) * 0.5f, p.y + (rowH - isz.y) * 0.5f),
                                        *v ? kRedLight : IM_COL32(200, 190, 194, 255), icon);
    ImGui::SetCursorScreenPos(ImVec2(p.x + iconW, p.y));
    return RowToggle(id, label, v);
}

// ── Tuiles de presets : petit paysage dessine + icone + nom ───────────
struct CamTileArt { const char* icon; ImU32 top, bot, hill; };
inline const CamTileArt& CamArt(int p) {
    static const CamTileArt art[CAMP_COUNT] = {
        { ICON_FA_MOUNTAIN_SUN,    IM_COL32( 88, 138, 176, 255), IM_COL32(168, 180, 168, 255), IM_COL32( 30,  70,  42, 240) },  // Default
        { ICON_FA_CROSSHAIRS,      IM_COL32(128,  24,  28, 255), IM_COL32( 40,   6,  10, 255), IM_COL32( 18,   4,   6, 240) },  // Combat
        { ICON_FA_FILM,            IM_COL32(236, 128,  60, 255), IM_COL32( 96,  40,  64, 255), IM_COL32( 38,  14,  24, 240) },  // Cinematique
        { ICON_FA_EXPAND,          IM_COL32( 74, 150, 198, 255), IM_COL32(176, 206, 214, 255), IM_COL32( 46,  90,  68, 240) },  // Large
        { ICON_FA_PERSON_WALKING,  IM_COL32( 60,  60,  88, 255), IM_COL32( 22,  22,  34, 255), IM_COL32( 12,  12,  20, 240) },  // 3e personne
        { ICON_FA_EYE,             IM_COL32( 44,  74,  60, 255), IM_COL32( 12,  24,  18, 255), IM_COL32(  8,  16,  12, 240) },  // 1re personne
        { ICON_FA_BOOKMARK,        IM_COL32( 74,  22,  34, 255), IM_COL32( 22,   8,  12, 255), IM_COL32( 12,   4,   8, 240) },  // Mon preset
    };
    return art[(p >= 0 && p < CAMP_COUNT) ? p : 0];
}

inline bool CamPresetTile(const char* id, int preset, const char* label, ImVec2 size, bool sel, bool enabled) {
    const float s = S();
    const bool clicked = ImGui::InvisibleButton(id, size);
    const bool hover = ImGui::IsItemHovered();
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    const float w = b.x - a.x, h = b.y - a.y;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const CamTileArt& art = CamArt(preset);
    const float rr = 10.0f * s;
    const float al = enabled ? 1.0f : 0.45f;

    if (sel) dl->AddRectFilled(ImVec2(a.x - 3.0f, a.y - 3.0f), ImVec2(b.x + 3.0f, b.y + 3.0f), IM_COL32(255, 20, 35, 70), rr + 3.0f);
    // Ciel : coins arrondis haut / bas pleins, degrade au milieu.
    dl->AddRectFilled(a, b, WithAlpha(art.bot, al), rr);
    dl->AddRectFilled(a, ImVec2(b.x, a.y + h * 0.5f), WithAlpha(art.top, al), rr, ImDrawFlags_RoundCornersTop);
    dl->AddRectFilledMultiColor(ImVec2(a.x, a.y + rr), ImVec2(b.x, b.y - rr), WithAlpha(art.top, al), WithAlpha(art.top, al),
                                WithAlpha(art.bot, al), WithAlpha(art.bot, al));
    // Astre + deux collines (dans la tuile : aucun clip necessaire).
    dl->AddCircleFilled(ImVec2(a.x + w * 0.78f, a.y + h * 0.26f), h * 0.11f, WithAlpha(IM_COL32(255, 236, 200, 150), al), 20);
    const float band = h * 0.30f, gy = b.y - band;
    dl->AddTriangleFilled(ImVec2(a.x + 1.0f, gy), ImVec2(a.x + w * 0.30f, a.y + h * 0.40f), ImVec2(a.x + w * 0.62f, gy), WithAlpha(art.hill, al));
    dl->AddTriangleFilled(ImVec2(a.x + w * 0.38f, gy), ImVec2(a.x + w * 0.74f, a.y + h * 0.50f), ImVec2(b.x - 1.0f, gy), WithAlpha(art.hill, al));
    // Bandeau du nom
    dl->AddRectFilled(ImVec2(a.x, gy), b, WithAlpha(IM_COL32(6, 4, 6, 215), al), rr, ImDrawFlags_RoundCornersBottom);
    ImFont* f = ImGui::GetFont();
    const float fs = ImGui::GetFontSize();
    const float is = fs * 1.3f;
    const ImVec2 isz = f->CalcTextSizeA(is, FLT_MAX, 0.0f, art.icon);
    const ImVec2 ip((a.x + b.x - isz.x) * 0.5f, a.y + (h - band - isz.y) * 0.5f);
    dl->AddText(f, is, ImVec2(ip.x + 1.5f, ip.y + 1.5f), IM_COL32(0, 0, 0, (int)(120 * al)), art.icon);
    dl->AddText(f, is, ip, WithAlpha(IM_COL32(255, 255, 255, 235), al), art.icon);
    const std::string e = Ellipsize(label, w - 12.0f * s, 0.92f);
    const float lw = f->CalcTextSizeA(fs * 0.92f, FLT_MAX, 0.0f, e.c_str()).x;
    dl->AddText(f, fs * 0.92f, ImVec2((a.x + b.x - lw) * 0.5f, gy + (band - fs * 0.92f) * 0.5f), WithAlpha(kText, al), e.c_str());
    // Bord + coche si actif
    dl->AddRect(a, b, sel ? kRedLight : (hover ? IM_COL32(220, 60, 70, 220) : IM_COL32(110, 30, 38, 200)), rr, 0, sel ? 2.2f * s : 1.0f);
    if (sel) {
        const float cr = 10.0f * s;
        const ImVec2 c(b.x - cr - 5.0f * s, a.y + cr + 5.0f * s);
        dl->AddCircleFilled(c, cr, kRed, 20);
        const ImVec2 cs = f->CalcTextSizeA(fs * 0.7f, FLT_MAX, 0.0f, ICON_FA_CHECK);
        dl->AddText(f, fs * 0.7f, ImVec2(c.x - cs.x * 0.5f, c.y - cs.y * 0.5f), kText, ICON_FA_CHECK);
    }
    return clicked;
}

inline const char* CamPresetName(int p) {
    switch (p) {
        case CAMP_COMBAT:    return TR(cam_p_combat);
        case CAMP_CINEMATIC: return TR(cam_p_cinematic);
        case CAMP_WIDE:      return TR(cam_p_wide);
        case CAMP_THIRD:     return TR(cam_p_third);
        case CAMP_FIRST:     return TR(cam_p_first);
        case CAMP_USER:      return TR(cam_p_user);
        default:             return TR(cam_p_default);
    }
}

// ── En-tete de page : icone, titre, sous-titre, statut ───────────────
inline void CamHeader() {
    const float s = S();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImFont* f = ImGui::GetFont();
    const float fs = ImGui::GetFontSize();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    const float h = fs * 1.7f + fs * 0.9f + 8.0f * s;
    ImGui::Dummy(ImVec2(w, h));

    // Statut a droite : en location / doigt actif / hors location.
    const bool inLoc = CamInLocation();
    const bool fing  = inLoc && g_camFinger.load();
    const char* st = !inLoc ? TR(cam_st_off) : (fing ? TR(cam_st_finger) : TR(cam_st_on));
    const ImU32 dot = !inLoc ? IM_COL32(150, 140, 145, 255) : (fing ? IM_COL32(255, 196, 60, 255) : IM_COL32(60, 210, 100, 255));
    const float stW = fminf(ImGui::CalcTextSize(st).x + 34.0f * s, w * 0.36f);
    const ImVec2 s0(p.x + w - stW, p.y + 4.0f * s), s1(p.x + w, p.y + 4.0f * s + fs + 12.0f * s);
    dl->AddRectFilled(s0, s1, IM_COL32(16, 10, 12, 230), (s1.y - s0.y) * 0.5f);
    dl->AddRect(s0, s1, kBorder, (s1.y - s0.y) * 0.5f, 0, 1.0f);
    dl->AddCircleFilled(ImVec2(s0.x + 14.0f * s, (s0.y + s1.y) * 0.5f), 4.5f * s, dot, 12);
    TextAt(dl, ImVec2(s0.x + 26.0f * s, s0.y + 6.0f * s), kText, st, s1.x - 8.0f * s);

    const float is = fs * 2.1f;
    const ImVec2 isz = f->CalcTextSizeA(is, FLT_MAX, 0.0f, ICON_FA_CAMERA);
    dl->AddText(f, is, ImVec2(p.x + 4.0f * s, p.y + (h - isz.y) * 0.5f), kText, ICON_FA_CAMERA);
    const float tx = p.x + isz.x + 20.0f * s;
    TextAt(dl, ImVec2(tx, p.y), kText, TR(zk_sec_camera), s0.x - 10.0f * s, 1.7f);
    TextAt(dl, ImVec2(tx, p.y + fs * 1.7f + 6.0f * s), kMuted, TR(cam_sub), p.x + w, 0.9f);
    // Filet sous l'en-tete
    const float ly = p.y + h + 4.0f * s;
    dl->AddLine(ImVec2(p.x, ly), ImVec2(p.x + w, ly), kLineSoft, 1.0f);
    ImGui::Dummy(ImVec2(w, 8.0f * s));
}

// ── Cartes ───────────────────────────────────────────────────────────
inline void CamPositionBox(float target) {
    BeginBox("##cam_pos");
    CamCardHeader(ICON_FA_CROSSHAIRS, TR(cam_pos_t), TR(cam_pos_sub));
    // Default : les curseurs montrent les valeurs DU JEU ; en toucher un
    // passe en reglage perso a partir de ces valeurs (rien ne saute).
    const CamBase& b = g_camBase;
    if (!g_cam.custom && b.valid) {
        g_cam.dist = b.dist; g_cam.height = b.offY; g_cam.pitch = b.pitch; g_cam.yaw = b.yaw; g_cam.fov = b.fov;
    }
    bool ed = false;
    ed |= CamSlider("##cam_dist", ICON_FA_ARROWS_LEFT_RIGHT, TR(cam_dist),   &g_cam.dist,   0.05f, 80.0f,  "%.1f");
    ed |= CamSlider("##cam_h",    ICON_FA_ARROWS_UP_DOWN,    TR(cam_height), &g_cam.height, -2.0f, 12.0f,  "%.1f");
    ed |= CamSlider("##cam_ax",   ICON_FA_LEFT_RIGHT,        TR(cam_angx),   &g_cam.pitch, -60.0f, 89.0f,  "%.1f");
    ed |= CamSlider("##cam_ay",   ICON_FA_UP_DOWN,           TR(cam_angy),   &g_cam.yaw, -180.0f, 180.0f,  "%.1f");
    if (ed) { g_cam.custom = true; g_cam.preset = (float)CAMP_CUSTOM; }
    CamBoxFill("##cam_pos", target);
    EndBox();
}

inline void CamViewBox(float target) {
    BeginBox("##cam_view");
    CamCardHeader(ICON_FA_EYE, TR(cam_view_t), TR(cam_view_sub));
    if (CamSlider("##cam_fov", ICON_FA_EXPAND, TR(cam_fov), &g_cam.fov, 20.0f, 120.0f, "%.0f")) {
        g_cam.custom = true; g_cam.preset = (float)CAMP_CUSTOM;
    }
    CamSlider("##cam_sm",  ICON_FA_WAVE_SQUARE, TR(cam_smooth), &g_cam.smooth,   0.0f, 0.95f, "%.2f");
    CamSlider("##cam_rot", ICON_FA_ROTATE,      TR(cam_rot),    &g_cam.rotSpeed, 0.1f, 3.0f,  "%.2f");
    ImGui::Dummy(ImVec2(0.0f, 2.0f * S()));
    Note(TR(cam_touch_note));
    CamBoxFill("##cam_view", target);
    EndBox();
}

inline void CamTogglesBox(float target) {
    BeginBox("##cam_tog");
    CamCardHeader(ICON_FA_GEAR, TR(cam_tog_t), TR(cam_tog_sub));
    if (CamToggle("##cam_daynight", ICON_FA_SUN, TR(time_changer), &var.ChangeTime)) {
        ShowToastToggle(TR(time_changer), var.ChangeTime);
        SaveConfig();
    }
    if (var.ChangeTime)
        CamSlider("##cam_time", ICON_FA_CLOCK, TR(time_slider), &var.TimeChanger, 0.0f, 24.0f, "%.1f");
    RowSeparator();
    if (CamToggle("##cam_touch", ICON_FA_HAND_POINT_UP, TR(cam_touch), &g_cam.touchCam)) {
        if (!g_cam.touchCam) g_cam.freeCam = false;
        ShowToastToggle(TR(cam_touch), g_cam.touchCam);
        SaveConfig();
    }
    if (CamToggle("##cam_free", ICON_FA_UP_DOWN_LEFT_RIGHT, TR(cam_free), &g_cam.freeCam)) {
        if (g_cam.freeCam) g_cam.touchCam = true;   // la camera libre se pilote au doigt
        ShowToastToggle(TR(cam_free), g_cam.freeCam);
        SaveConfig();
    }
    if (CamToggle("##cam_fog", ICON_FA_CLOUD, TR(cam_fog), &g_cam.hideFog)) {
        g_camFogDirty = true;
        ShowToastToggle(TR(cam_fog), g_cam.hideFog);
        SaveConfig();
    }
    if (CamToggle("##cam_shake", ICON_FA_BULLSEYE, TR(cam_noshake), &g_cam.noShake)) {
        ShowToastToggle(TR(cam_noshake), g_cam.noShake);
        SaveConfig();
    }
    if (CamToggle("##cam_auto", ICON_FA_ROTATE_LEFT, TR(cam_auto), &g_cam.autoReset)) {
        ShowToastToggle(TR(cam_auto), g_cam.autoReset);
        SaveConfig();
    }
    if (CamToggle("##cam_dpad", ICON_FA_GAMEPAD, TR(cam_dpad), &g_cam.dpadFix)) {
        ShowToastToggle(TR(cam_dpad), g_cam.dpadFix);
        SaveConfig();
    }
    CamBoxFill("##cam_tog", target);
    EndBox();
}

inline void CamPresetsBox(float target) {
    const float s = S();
    BeginBox("##cam_pre");
    CamCardHeader(ICON_FA_BOOKMARK, TR(cam_pre_t), TR(cam_pre_sub));
    const float gap = 10.0f * s;
    const float w = ImGui::GetContentRegionAvail().x;
    const int cols = (w >= 3.0f * 104.0f * s + 2.0f * gap) ? 3 : 2;
    const float tw = floorf((w - (float)(cols - 1) * gap) / (float)cols);
    const float th = ImClamp(tw * 0.58f, 64.0f * s, 104.0f * s);
    const int cur = g_cam.custom ? (int)g_cam.preset : CAMP_DEFAULT;
    for (int p = 0; p < CAMP_COUNT; p++) {
        if (p % cols != 0) ImGui::SameLine(0.0f, gap);
        char id[24];
        snprintf(id, sizeof(id), "##cam_tile_%d", p);
        const bool en = (p != CAMP_USER) || g_camUser.saved >= 0.5f;
        if (CamPresetTile(id, p, CamPresetName(p), ImVec2(tw, th), cur == p, en)) {
            if (!en) {
                ShowToast(TR(cam_user_none), false);
            } else {
                CamApplyPreset(p);
                SaveConfig();
                ShowToastInfo(CamPresetName(p), TR(cam_preset_sub));
            }
        }
    }
    if (cur == CAMP_FIRST || cur == CAMP_THIRD) {
        ImGui::Dummy(ImVec2(0.0f, 2.0f * s));
        Note(TR(cam_fp_note));
    }
    CamBoxFill("##cam_pre", target);
    EndBox();
}

// Apply · Reset · Save Preset
inline void CamButtons() {
    const float s = S();
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    const float w = ImGui::GetContentRegionAvail().x;
    const float h = 50.0f * s;
    const float bw = floorf((w - 2.0f * sp) / 3.0f);
    if (ActionBtn("##cam_apply", ICON_FA_CHECK, TR(cam_apply), nullptr, ImVec2(bw, h), BTN_PRIMARY)) {
        g_camFogDirty = true;
        if (SaveConfig()) ShowToastInfo(TR(cam_applied), TR(cam_applied_sub));
        else              ShowToast(TR(cfg_save_fail), false);
    }
    ImGui::SameLine(0.0f, sp);
    if (ActionBtn("##cam_reset", ICON_FA_ARROWS_ROTATE, TR(cam_reset), nullptr, ImVec2(bw, h), BTN_SECONDARY)) {
        CamResetDefault();
        SaveConfig();
        ShowToastInfo(TR(cam_reset_done), TR(cam_reset_sub));
    }
    ImGui::SameLine(0.0f, sp);
    if (ActionBtn("##cam_save", ICON_FA_FLOPPY_DISK, TR(cam_save), nullptr, ImVec2(w - 2.0f * (bw + sp), h), BTN_DANGER)) {
        CamSaveUserPreset();
        SaveConfig();
        ShowToastInfo(TR(cam_saved), TR(cam_saved_sub));
    }
}

} // namespace ZukeBR

// ── Page Camera (onglet lateral) ─────────────────────────────────────
void DrawCameraPage() {
    using namespace ZukeBR;
    ImGui::PushID("ldoe_camera");
    const float s = S();
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    CamHeader();
    if (!CamInLocation()) Note(TR(cam_off_note));

    const float W = ImGui::GetContentRegionAvail().x;
    const bool wide = W >= 700.0f * s;
    const float lw = wide ? floorf((W - sp) * 0.5f) : W;
    const float rw = wide ? W - lw - sp : W;

    // Ligne 1 : Position | Vue
    const float t1 = wide ? CamRowTarget("##cam_pos", "##cam_view") : 0.0f;
    BeginColumn(lw);
    CamPositionBox(t1);
    EndColumn();
    if (wide) ImGui::SameLine(0.0f, sp);
    BeginColumn(rw);
    CamViewBox(t1);
    EndColumn();

    // Ligne 2 : Options visuelles | Presets
    const float t2 = wide ? CamRowTarget("##cam_tog", "##cam_pre") : 0.0f;
    BeginColumn(lw);
    CamTogglesBox(t2);
    EndColumn();
    if (wide) ImGui::SameLine(0.0f, sp);
    BeginColumn(rw);
    CamPresetsBox(t2);
    EndColumn();

    ImGui::Dummy(ImVec2(0.0f, 4.0f * s));
    CamButtons();
    ImGui::Dummy(ImVec2(0.0f, 6.0f * s));
    ImGui::PopID();
}
