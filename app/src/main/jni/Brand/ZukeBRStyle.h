#pragma once
// =====================================================================
//  ZukeBRStyle.h — palette + widgets du skin ZUKE BR (rouge / noir).
//
//  Partage par le cadre du menu (ZukeBRMenu.h), les pages du Game Manager
//  (Inbox, Sac, Pets, Pontos de Evento) et le clavier (ZukeBRKeyboard.h).
//  A inclure APRES Globals.h / Languages.h / Keyboard.h et AVANT les
//  controllers (main.cpp : juste apres Toast.h).
//
//  Repris de project (ZukeBRMenu.h + DMZStoreWidgets.h) puis etendu.
//  Toutes les tailles sont en unites "design" x S() (= g_MenuScale).
//  Regles : aucun PushClipRect manuel (texte clippe par RenderTextClipped),
//  et chaque Push a son Pop dans la MEME fonction (compteurs constants).
// =====================================================================

#include <unordered_map>
#include "Input/MenuInput.h"

namespace ZukeBR {

// ── Palette ZUKE BR ──────────────────────────────────────────────────
static constexpr ImU32 kRed       = IM_COL32(244,  34,  43, 255);
static constexpr ImU32 kRedLight  = IM_COL32(255,  77,  80, 255);
static constexpr ImU32 kText      = IM_COL32(241, 235, 237, 255);
static constexpr ImU32 kMuted     = IM_COL32(155, 145, 150, 255);
static constexpr ImU32 kBorder    = IM_COL32(112,  15,  19, 175);
static constexpr ImU32 kLineSoft  = IM_COL32(112,  15,  19,  88);
static constexpr ImU32 kTrackOff  = IM_COL32( 45,  35,  39, 245);
static constexpr ImU32 kTrack     = IM_COL32( 47,  30,  34, 255);

// Couleurs de TEXTE des pages : une seule palette (plus d'orange / or / cyan / bleu).
inline ImVec4 ColTitle() { return ImVec4(1.00f, 0.30f, 0.31f, 1.0f); }
inline ImVec4 ColText()  { return ImVec4(0.945f, 0.92f, 0.93f, 1.0f); }
inline ImVec4 ColMuted() { return ImVec4(0.61f, 0.57f, 0.59f, 1.0f); }
inline ImVec4 ColGood()  { return ImVec4(0.45f, 0.92f, 0.55f, 1.0f); }
inline ImVec4 ColWarn()  { return ImVec4(1.00f, 0.72f, 0.30f, 1.0f); }
inline ImVec4 ColBad()   { return ImVec4(1.00f, 0.36f, 0.33f, 1.0f); }

inline float S() { return g_MenuScale > 0.3f ? g_MenuScale : 1.0f; }

// Applique un facteur d'alpha a une couleur packee (etat desactive).
inline ImU32 WithAlpha(ImU32 c, float a) {
    const int al = (int)(((c >> IM_COL32_A_SHIFT) & 0xFF) * ImClamp(a, 0.0f, 1.0f));
    return (c & ~IM_COL32_A_MASK) | ((ImU32)al << IM_COL32_A_SHIFT);
}

// ── Moteur d'animation (Motion.h de project) : etat par ImGuiID, independant du FPS ──
struct Anim { float v = 0.0f, vel = 0.0f; bool init = false; };
inline std::unordered_map<ImGuiID, Anim>& Anims() { static std::unordered_map<ImGuiID, Anim> m; return m; }
inline float Dt() { float d = ImGui::GetIO().DeltaTime; return (d > 0.0f && d < 0.1f) ? d : (1.0f / 60.0f); }

inline float Ease(ImGuiID id, float target, float speed = 16.0f) {
    Anim& a = Anims()[id];
    if (!a.init) { a.v = target; a.vel = 0.0f; a.init = true; return a.v; }
    a.v += (target - a.v) * (1.0f - expf(-speed * Dt()));
    return a.v;
}
inline float Spring(ImGuiID id, float target, float stiffness = 300.0f, float damping = 22.0f) {
    Anim& a = Anims()[id];
    if (!a.init) { a.v = target; a.vel = 0.0f; a.init = true; return a.v; }
    const float dt = Dt();
    const int steps = 1 + (int)(dt * 120.0f);
    const float h = dt / (float)steps;
    for (int i = 0; i < steps; ++i) {
        const float acc = -stiffness * (a.v - target) - damping * a.vel;
        a.vel += acc * h;
        a.v   += a.vel * h;
    }
    return a.v;
}
inline ImU32 LerpCol(ImU32 a, ImU32 b, float t) {
    const ImVec4 ca = ImGui::ColorConvertU32ToFloat4(a), cb = ImGui::ColorConvertU32ToFloat4(b);
    return ImGui::ColorConvertFloat4ToU32(ImVec4(ca.x + (cb.x - ca.x) * t, ca.y + (cb.y - ca.y) * t,
                                                 ca.z + (cb.z - ca.z) * t, ca.w + (cb.w - ca.w) * t));
}

// ── Style des PAGES (tableaux, listes, cases, combos, popups, fenetres) ──
//  Pousse une palette ZUKE BR complete sur tous les widgets ImGui natifs des
//  pages. Les compteurs sont des constantes : PopPageStyle depile exactement
//  ce que PushPageStyle a empile.
static constexpr int kPageColors = 27;
static constexpr int kPageVars   = 12;

inline void PushPageStyle() {
    const float s = S();
    const ImGuiCol cols[kPageColors] = {
        ImGuiCol_Button, ImGuiCol_ButtonHovered, ImGuiCol_ButtonActive,
        ImGuiCol_Header, ImGuiCol_HeaderHovered, ImGuiCol_HeaderActive,
        ImGuiCol_FrameBg, ImGuiCol_FrameBgHovered, ImGuiCol_FrameBgActive,
        ImGuiCol_CheckMark,
        ImGuiCol_TableHeaderBg, ImGuiCol_TableBorderStrong, ImGuiCol_TableBorderLight,
        ImGuiCol_TableRowBg, ImGuiCol_TableRowBgAlt,
        ImGuiCol_ScrollbarBg, ImGuiCol_ScrollbarGrab, ImGuiCol_ScrollbarGrabHovered, ImGuiCol_ScrollbarGrabActive,
        ImGuiCol_PopupBg, ImGuiCol_WindowBg, ImGuiCol_Border,
        ImGuiCol_TitleBg, ImGuiCol_TitleBgActive,
        ImGuiCol_Separator, ImGuiCol_ModalWindowDimBg, ImGuiCol_TextSelectedBg,
    };
    const ImVec4 vals[kPageColors] = {
        ImVec4(0.19f, 0.055f, 0.079f, 0.95f), ImVec4(0.45f, 0.077f, 0.104f, 1.0f), ImVec4(0.64f, 0.09f, 0.13f, 1.0f),
        ImVec4(0.48f, 0.05f, 0.09f, 0.55f),   ImVec4(0.55f, 0.08f, 0.11f, 0.70f),  ImVec4(0.75f, 0.10f, 0.14f, 0.85f),
        ImVec4(0.10f, 0.045f, 0.06f, 0.92f),  ImVec4(0.21f, 0.06f, 0.085f, 1.0f),  ImVec4(0.26f, 0.07f, 0.095f, 1.0f),
        ImVec4(1.00f, 0.30f, 0.32f, 1.0f),
        ImVec4(0.30f, 0.04f, 0.07f, 0.90f),   ImVec4(0.55f, 0.08f, 0.11f, 0.65f),  ImVec4(0.40f, 0.06f, 0.09f, 0.40f),
        ImVec4(0.00f, 0.00f, 0.00f, 0.00f),   ImVec4(1.00f, 0.25f, 0.28f, 0.05f),
        ImVec4(0.04f, 0.015f, 0.025f, 0.60f), ImVec4(0.55f, 0.08f, 0.11f, 0.85f),  ImVec4(0.75f, 0.10f, 0.14f, 1.0f), ImVec4(0.96f, 0.16f, 0.20f, 1.0f),
        ImVec4(0.06f, 0.022f, 0.035f, 0.98f), ImVec4(0.06f, 0.022f, 0.035f, 0.98f), ImVec4(0.62f, 0.09f, 0.12f, 0.75f),
        ImVec4(0.30f, 0.04f, 0.07f, 1.0f),    ImVec4(0.48f, 0.05f, 0.09f, 1.0f),
        ImVec4(0.55f, 0.12f, 0.14f, 0.70f),   ImVec4(0.00f, 0.00f, 0.00f, 0.55f),  ImVec4(0.96f, 0.16f, 0.20f, 0.35f),
    };
    for (int i = 0; i < kPageColors; i++) ImGui::PushStyleColor(cols[i], vals[i]);

    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,     9.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,      ImVec2(12.0f * s, 7.0f * s));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,       ImVec2(10.0f * s, 8.0f * s));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing,  ImVec2(8.0f * s, 6.0f * s));
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,       ImVec2(8.0f * s, 5.0f * s));
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize,     ImClamp(g_ScrollbarWidth, 8.0f, 48.0f) * s);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarRounding, 8.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding,      8.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding,     14.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,    14.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,   1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding,     10.0f * s);
}
inline void PopPageStyle() {
    ImGui::PopStyleVar(kPageVars);
    ImGui::PopStyleColor(kPageColors);
}

// ── Carte (panneau arrondi translucide : le fond ZUKE BR reste visible) ──
//    5 Push -> 5 Pop dans EndCard (3 vars + 2 couleurs).
inline void BeginCard(const char* id, const ImVec2& size) {
    const float s = S();
    // Translucide par defaut (le fond ZUKE BR reste visible) ; opaque si
    // Settings > "Remover fundo transparente".
    ImGui::PushStyleColor(ImGuiCol_ChildBg, g_OpaqueBg ? ImVec4(0.07f, 0.025f, 0.04f, 0.97f)
                                                       : ImVec4(0.035f, 0.012f, 0.024f, 0.36f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImGui::ColorConvertU32ToFloat4(kBorder));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 12.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f * s, 12.0f * s));
    ImGui::BeginChild(id, size, true, ImGuiWindowFlags_None);
}
inline void EndCard() {
    ImGui::EndChild();
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
}

// Liste deroulante encadree (pickers d'items, grilles). 5 Push -> 5 Pop.
inline void BeginList(const char* id, const ImVec2& size) {
    const float s = S();
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.03f, 0.01f, 0.02f, g_OpaqueBg ? 0.95f : 0.55f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImGui::ColorConvertU32ToFloat4(kBorder));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 10.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f * s, 6.0f * s));
    ImGui::BeginChild(id, size, true, ImGuiWindowFlags_None);
}
inline void EndList() {
    ImGui::EndChild();
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
}

// Titre de section : icone + texte rouge clair + filet.
inline void SectionTitle(const char* icon, const char* label) {
    const float s = S();
    ImGui::TextColored(ColTitle(), "%s  %s", icon, label);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    ImGui::GetWindowDrawList()->AddLine(ImVec2(p.x, p.y + 2.0f * s), ImVec2(p.x + w, p.y + 2.0f * s), kLineSoft, 1.0f);
    ImGui::Dummy(ImVec2(w, 8.0f * s));
}

// Pastille (compteur, nom d'inventaire, statut). Hauteur = ligne de widget.
inline void Badge(const char* text, bool accent = false) {
    const float s = S();
    const ImVec2 ts = ImGui::CalcTextSize(text);
    const float fh = ImGui::GetFrameHeight();
    const float h  = ts.y + 6.0f * s;
    const float w  = ts.x + 16.0f * s;
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(w, fh));
    const float y0 = p.y + (fh - h) * 0.5f;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(ImVec2(p.x, y0), ImVec2(p.x + w, y0 + h),
                      accent ? IM_COL32(150, 14, 24, 235) : IM_COL32(45, 22, 28, 235), h * 0.5f);
    dl->AddRect(ImVec2(p.x, y0), ImVec2(p.x + w, y0 + h), accent ? kRedLight : kBorder, h * 0.5f, 0, 1.0f);
    dl->AddText(ImVec2(p.x + 8.0f * s, y0 + 3.0f * s), kText, text);
}

// Boutons du skin. kind : BTN_SECONDARY (sombre), BTN_PRIMARY (rouge plein),
// BTN_DANGER (suppression). size.x : 0 = auto, < 0 = remplir la largeur.
// Le libelle sert d'ID (### et ## comme ImGui::Button). Grise si desactive.
enum { BTN_SECONDARY = 0, BTN_PRIMARY = 1, BTN_DANGER = 2 };

inline bool Btn(const char* label, ImVec2 size = ImVec2(0.0f, 0.0f), int kind = BTN_SECONDARY, bool enabled = true) {
    const float s = S();
    const char* end = ImGui::FindRenderedTextEnd(label);
    const ImVec2 ts = ImGui::CalcTextSize(label, end);
    const float h = size.y > 0.0f ? size.y : ImGui::GetFrameHeight() + 6.0f * s;
    const ImVec2 sz = ImGui::CalcItemSize(ImVec2(size.x, h), ts.x + 30.0f * s, h);

    if (!enabled) ImGui::BeginDisabled();
    const bool disabled = !enabled || (GImGui->CurrentItemFlags & ImGuiItemFlags_Disabled) != 0;
    const bool clicked = ImGui::InvisibleButton(label, sz);
    const bool hover = !disabled && ImGui::IsItemHovered();
    const bool held  = !disabled && ImGui::IsItemActive();
    if (!enabled) ImGui::EndDisabled();

    ImU32 fill, border, text = kText;
    if (kind == BTN_PRIMARY) {
        fill   = held ? IM_COL32(220, 30, 42, 255) : hover ? IM_COL32(190, 22, 34, 250) : IM_COL32(150, 16, 26, 245);
        border = kRedLight;
    } else if (kind == BTN_DANGER) {
        fill   = held ? IM_COL32(200, 20, 28, 255) : hover ? IM_COL32(160, 14, 20, 250) : IM_COL32(95, 9, 13, 245);
        border = IM_COL32(255, 95, 95, 230);
        text   = IM_COL32(255, 228, 228, 255);
    } else {
        fill   = held ? IM_COL32(90, 16, 26, 250) : hover ? IM_COL32(59, 14, 22, 244) : IM_COL32(24, 15, 21, 228);
        border = hover ? kRedLight : IM_COL32(210, 22, 30, 210);
    }
    const float al = disabled ? 0.38f : 1.0f;
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = ImMin(11.0f * s, (b.y - a.y) * 0.5f);
    if (hover || kind == BTN_PRIMARY)
        dl->AddRectFilled(ImVec2(a.x - 2.0f, a.y - 2.0f), ImVec2(b.x + 2.0f, b.y + 2.0f),
                          WithAlpha(IM_COL32(255, 20, 35, hover ? 52 : 26), al), rr + 1.0f);
    dl->AddRectFilled(a, b, WithAlpha(fill, al), rr);
    dl->AddRect(a, b, WithAlpha(border, al), rr, 0, 1.35f);
    dl->AddLine(ImVec2(a.x + rr, a.y + 2.0f), ImVec2(b.x - rr, a.y + 2.0f),
                WithAlpha(IM_COL32(255, 120, 125, kind == BTN_PRIMARY ? 110 : 34), al), 1.0f);
    dl->AddText(ImVec2((a.x + b.x - ts.x) * 0.5f, (a.y + b.y - ts.y) * 0.5f), WithAlpha(text, al), label, end);
    return clicked && !disabled;
}

// Bouton carre a icone (rafraichir, fermer, retour...). "icone###id".
inline bool IconBtn(const char* icon_id, int kind = BTN_SECONDARY, bool enabled = true) {
    const float h = ImGui::GetFrameHeight() + 6.0f * S();
    return Btn(icon_id, ImVec2(h, h), kind, enabled);
}

// Bouton historique du cadre (onglets du Game Manager) : RedButton(id, texte, taille, actif).
inline bool RedButton(const char* id_str, const char* label, const ImVec2& size, bool active = false) {
    const float s = S();
    const bool clicked = ImGui::InvisibleButton(id_str, size);
    const bool hover = ImGui::IsItemHovered();
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = 11.0f * s;
    const ImU32 fill = active ? IM_COL32(119, 13, 23, 244) : hover ? IM_COL32(59, 14, 22, 244) : IM_COL32(24, 15, 21, 228);
    dl->AddRectFilled(ImVec2(a.x - 2.0f, a.y - 2.0f), ImVec2(b.x + 2.0f, b.y + 2.0f),
                      IM_COL32(255, 20, 35, (active || hover) ? 48 : 15), rr + 1.0f);
    dl->AddRectFilled(a, b, fill, rr);
    dl->AddRect(a, b, hover ? kRedLight : IM_COL32(210, 22, 30, 210), rr, 0, 1.35f);
    dl->AddLine(ImVec2(a.x + 13.0f * s, a.y + 2.0f), ImVec2(b.x - 13.0f * s, a.y + 2.0f),
                IM_COL32(255, 100, 110, active ? 92 : 31), 1.0f);
    const char* end = ImGui::FindRenderedTextEnd(label);
    const ImVec2 ts = ImGui::CalcTextSize(label, end);
    dl->AddText(ImVec2((a.x + b.x - ts.x) * 0.5f, (a.y + b.y - ts.y) * 0.5f), kText, label, end);
    return clicked;
}

// En-tete de section : icone + titre + compteur (pastille) + filet.
// actionIcon ("icone###id") : bouton a icone aligne a droite ; retourne son clic.
inline bool Header(const char* icon, const char* title, int count = -1, const char* actionIcon = nullptr) {
    const float s = S();
    bool action = false;
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ColTitle(), "%s  %s", icon, title);
    if (count >= 0) {
        char b[16]; snprintf(b, sizeof(b), "%d", count);
        ImGui::SameLine(0.0f, 8.0f * s);
        Badge(b, true);
    }
    if (actionIcon) {
        const float bw = ImGui::GetFrameHeight() + 6.0f * s;
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - bw));
        action = IconBtn(actionIcon);
    }
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    ImGui::GetWindowDrawList()->AddLine(ImVec2(p.x, p.y + 1.0f * s), ImVec2(p.x + w, p.y + 1.0f * s), kLineSoft, 1.0f);
    ImGui::Dummy(ImVec2(w, 6.0f * s));
    return action;
}

// Libelle discret aligne sur les widgets de la meme ligne.
inline void Label(const char* text) {
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ColMuted(), "%s", text);
}

// Note discrete sur plusieurs lignes.
inline void Note(const char* text) {
    ImGui::PushStyleColor(ImGuiCol_Text, ColMuted());
    ImGui::TextWrapped("%s", text);
    ImGui::PopStyleColor();
}

// Champ de saisie TACTILE : affiche la valeur (ou le placeholder) ; un tap
// ouvre le clavier (natif ou ZUKE BR). width : 0 = 130, < 0 = remplir.
inline bool Field(const char* id, char* buf, size_t bufSize, float width = 0.0f,
                  const char* placeholder = nullptr, const char* icon = ICON_FA_KEYBOARD) {
    const float s = S();
    const float h = ImGui::GetFrameHeight() + 6.0f * s;
    const ImVec2 sz = ImGui::CalcItemSize(ImVec2(width, h), 130.0f * s, h);
    const bool clicked = ImGui::InvisibleButton(id, sz);
    const bool hover = ImGui::IsItemHovered();
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = ImMin(9.0f * s, (b.y - a.y) * 0.5f);
    dl->AddRectFilled(a, b, hover ? IM_COL32(48, 14, 22, 245) : IM_COL32(26, 10, 15, 240), rr);
    dl->AddRect(a, b, hover ? kRedLight : IM_COL32(150, 22, 30, 200), rr, 0, 1.2f);
    const ImVec2 is = ImGui::CalcTextSize(icon);
    const float ix = b.x - is.x - 10.0f * s;
    dl->AddText(ImVec2(ix, (a.y + b.y - is.y) * 0.5f), IM_COL32(255, 90, 95, 230), icon);
    const bool empty = (buf[0] == '\0');
    const char* txt = empty ? (placeholder ? placeholder : "") : buf;
    ImGui::PushStyleColor(ImGuiCol_Text, empty ? ColMuted() : ColText());
    ImGui::RenderTextClipped(ImVec2(a.x + 12.0f * s, a.y), ImVec2(ix - 6.0f * s, b.y), txt, NULL, NULL, ImVec2(0.0f, 0.5f), NULL);
    ImGui::PopStyleColor();
    if (clicked) ActivateKeyboard(buf, bufSize);
    return clicked;
}

// Barre de recherche : loupe + texte ; la croix (a droite) efface sans ouvrir le clavier.
inline void Search(const char* id, char* buf, size_t bufSize, float width = -1.0f, const char* placeholder = nullptr) {
    const float s = S();
    const float h = ImGui::GetFrameHeight() + 6.0f * s;
    const ImVec2 sz = ImGui::CalcItemSize(ImVec2(width, h), 220.0f * s, h);
    const bool clicked = ImGui::InvisibleButton(id, sz);
    const bool hover = ImGui::IsItemHovered();
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = (b.y - a.y) * 0.5f;
    dl->AddRectFilled(a, b, hover ? IM_COL32(48, 14, 22, 245) : IM_COL32(26, 10, 15, 240), rr);
    dl->AddRect(a, b, hover ? kRedLight : IM_COL32(150, 22, 30, 200), rr, 0, 1.2f);
    const ImVec2 ms = ImGui::CalcTextSize(ICON_FA_MAGNIFYING_GLASS);
    dl->AddText(ImVec2(a.x + 14.0f * s, (a.y + b.y - ms.y) * 0.5f), IM_COL32(255, 90, 95, 230), ICON_FA_MAGNIFYING_GLASS);
    const bool empty = (buf[0] == '\0');
    const float clearW = empty ? 0.0f : (h + 4.0f * s);
    if (!empty) {
        const ImVec2 xs = ImGui::CalcTextSize(ICON_FA_XMARK);
        dl->AddText(ImVec2(b.x - clearW * 0.5f - xs.x * 0.5f, (a.y + b.y - xs.y) * 0.5f), kMuted, ICON_FA_XMARK);
    }
    const char* txt = empty ? (placeholder ? placeholder : TR(bp_search)) : buf;
    ImGui::PushStyleColor(ImGuiCol_Text, empty ? ColMuted() : ColText());
    ImGui::RenderTextClipped(ImVec2(a.x + 22.0f * s + ms.x, a.y), ImVec2(b.x - clearW - 6.0f * s, b.y),
                             txt, NULL, NULL, ImVec2(0.0f, 0.5f), NULL);
    ImGui::PopStyleColor();
    if (clicked) {
        if (!empty && ImGui::GetIO().MousePos.x >= b.x - clearW) buf[0] = '\0';
        else ActivateKeyboard(buf, bufSize);
    }
}

// Ligne : libelle .......... [switch anime]. Toute la ligne est tactile.
// Retourne true si la valeur a change. Libelle rendu par RenderTextClipped
// (clip par parametre, pas de PushClipRect sur la draw-list).
inline bool RowToggle(const char* id_str, const char* label, bool* v) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;
    ImGuiContext& g = *GImGui;
    const float s = S();
    const float row_h = ImMax(34.0f * s, g.FontSize + 12.0f * s);
    const ImVec2 pos = window->DC.CursorPos;
    const float w = ImGui::GetContentRegionAvail().x;
    ImDrawList* dl = window->DrawList;

    const float tg_h = ImMax(22.0f * s, g.FontSize * 1.35f);
    const float tg_w = tg_h * 1.82f;
    const ImRect row(pos, ImVec2(pos.x + w, pos.y + row_h));
    const ImRect tg(ImVec2(pos.x + w - tg_w, pos.y + (row_h - tg_h) * 0.5f),
                    ImVec2(pos.x + w,        pos.y + (row_h + tg_h) * 0.5f));

    const ImGuiID id = window->GetID(id_str);
    ImGui::ItemSize(row, 0.0f);
    if (!ImGui::ItemAdd(row, id)) return false;

    bool hovered = false, held = false;
    const bool pressed = ImGui::ButtonBehavior(row, id, &hovered, &held);
    if (pressed) { *v = !*v; ImGui::MarkItemEdited(id); }

    if (hovered || held)
        dl->AddRectFilled(row.Min, row.Max, IM_COL32(70, 20, 28, held ? 110 : 60), 8.0f * s);

    const ImVec2 textMax(tg.Min.x - 10.0f * s, row.Max.y);
    ImGui::RenderTextClipped(ImVec2(row.Min.x + 4.0f * s, row.Min.y), textMax,
                             label, NULL, NULL, ImVec2(0.0f, 0.5f), NULL);

    const float anim  = Ease(id, *v ? 1.0f : 0.0f, 18.0f);
    const float thumb = ImClamp(Spring(id ^ 0x91A7u, *v ? 1.0f : 0.0f, 300.0f, 22.0f), -0.06f, 1.06f);
    const float hov   = Ease(id ^ 0x91A8u, hovered ? 1.0f : 0.0f, 20.0f);
    const float r = tg_h * 0.5f;
    dl->AddRectFilled(tg.Min, tg.Max, LerpCol(kTrackOff, kRed, anim), r);
    dl->AddRect(tg.Min, tg.Max, *v ? kRedLight : kBorder, r, 0, 1.0f + hov * 0.5f);
    const float thumb_r = tg_h * 0.37f + hov * 0.35f;
    const ImVec2 tp(ImLerp(tg.Min.x + r, tg.Max.x - r, thumb), (tg.Min.y + tg.Max.y) * 0.5f);
    dl->AddCircleFilled(tp, thumb_r + 1.5f, IM_COL32(0, 0, 0, 56), 18);
    dl->AddCircleFilled(tp, thumb_r, IM_COL32(245, 240, 241, 255), 18);
    return pressed;
}

// Ligne : libelle ... valeur [===o----]. Retourne true pendant l'edition.
inline bool RowSlider(const char* id_str, const char* label, float* v, float v_min, float v_max,
                      const char* fmt = "%.1f") {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;
    ImGuiContext& g = *GImGui;
    const float s = S();
    const float row_h = ImMax(32.0f * s, g.FontSize + 10.0f * s);
    const ImVec2 pos = window->DC.CursorPos;
    const float w = ImGui::GetContentRegionAvail().x;
    ImDrawList* dl = window->DrawList;

    const ImRect total(pos, ImVec2(pos.x + w, pos.y + row_h));
    ImGui::ItemSize(total, 0.0f);
    const ImGuiID id = window->GetID(id_str);
    const float slider_w = w * 0.48f;
    const ImRect bb(ImVec2(pos.x + w - slider_w, pos.y), total.Max);
    if (!ImGui::ItemAdd(bb, id)) return false;

    const float reserve = ImGui::CalcTextSize("0000.0").x + 10.0f * s;
    const ImRect track(ImVec2(bb.Min.x + reserve, pos.y + row_h * 0.5f - 3.0f * s),
                       ImVec2(bb.Max.x - 8.0f * s, pos.y + row_h * 0.5f + 3.0f * s));

    bool hovered = false, held = false;
    ImGui::ButtonBehavior(bb, id, &hovered, &held);
    ZukeInput::System().KeepActiveDrag(id);
    bool changed = false;
    if (held && track.Max.x > track.Min.x && v_max > v_min) {
        const float t = ImClamp((g.IO.MousePos.x - track.Min.x) / (track.Max.x - track.Min.x), 0.0f, 1.0f);
        const float nv = v_min + (v_max - v_min) * t;
        if (nv != *v) { *v = nv; changed = true; ImGui::MarkItemEdited(id); }
    }
    const float frac = (v_max > v_min) ? ImClamp((Ease(id, *v, 20.0f) - v_min) / (v_max - v_min), 0.0f, 1.0f) : 0.0f;

    ImGui::RenderTextClipped(ImVec2(pos.x + 4.0f * s, pos.y), ImVec2(bb.Min.x - 6.0f * s, total.Max.y),
                             label, NULL, NULL, ImVec2(0.0f, 0.5f), NULL);
    char vbuf[32];
    snprintf(vbuf, sizeof(vbuf), fmt, *v);
    const ImVec2 vsz = ImGui::CalcTextSize(vbuf);
    dl->AddText(ImVec2(track.Min.x - vsz.x - 8.0f * s, pos.y + (row_h - g.FontSize) * 0.5f), kText, vbuf);

    dl->AddRectFilled(track.Min, track.Max, kTrack, 3.0f * s);
    const float fx = track.Min.x + (track.Max.x - track.Min.x) * frac;
    if (frac > 0.001f) dl->AddRectFilled(track.Min, ImVec2(fx, track.Max.y), kRed, 3.0f * s);
    dl->AddRect(track.Min, track.Max, IM_COL32(214, 24, 33, 160), 3.0f * s);
    const float gr = (held ? 9.0f : 7.0f) * s;
    const ImVec2 gc(fx, (track.Min.y + track.Max.y) * 0.5f);
    dl->AddCircleFilled(gc, gr + 3.0f * s, IM_COL32(237, 20, 35, 63), 20);
    dl->AddCircleFilled(gc, gr, IM_COL32(255, 245, 245, 255), 20);
    dl->AddCircle(gc, gr, kRedLight, 20, 2.0f * s);
    return changed || held;
}

inline void RowSeparator() {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return;
    const float s = S();
    const ImVec2 p = window->DC.CursorPos;
    const float w = ImGui::GetContentRegionAvail().x;
    window->DrawList->AddLine(ImVec2(p.x, p.y + 3.0f * s), ImVec2(p.x + w, p.y + 3.0f * s), kLineSoft, 1.0f);
    ImGui::Dummy(ImVec2(w, 7.0f * s));
}

// Pastilles de selection de page (retour a la ligne auto). L'etat "sel" de chaque
// pastille est FIGE avant le bouton : aucun Push/Pop ne depend du clic.
inline void PagePills(const int* ids, const char* const* icons, const char* const* labels, int n, int* cur) {
    const float s = S();
    const float h = 40.0f * s, gap = 8.0f * s;
    const float avail = ImGui::GetContentRegionAvail().x;
    float x = 0.0f;
    for (int i = 0; i < n; i++) {
        char text[128];
        snprintf(text, sizeof(text), "%s  %s", icons[i], labels[i]);
        const float bw = ImGui::CalcTextSize(text).x + 30.0f * s;
        if (i > 0) {
            if (x + gap + bw <= avail) { ImGui::SameLine(0.0f, gap); x += gap; }
            else x = 0.0f;
        }
        const bool sel = (*cur == ids[i]);
        char id[32];
        snprintf(id, sizeof(id), "##zk_pill_%d", ids[i]);
        if (RedButton(id, text, ImVec2(bw, h), sel)) *cur = ids[i];
        x += bw;
    }
    ImGui::Dummy(ImVec2(0.0f, 4.0f * s));
}

} // namespace ZukeBR
