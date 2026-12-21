// =====================================================================
//  Toast.h — notifications ZUKE BR en HAUT A DROITE (maquette) :
//  carte sombre, bord + barre d'accent colores, icone ronde (check / croix /
//  info), titre + sous-titre, etiquette ON/OFF pour les interrupteurs, croix
//  de fermeture. Entree en glissant depuis la droite, sortie en fondu.
//
//    ShowToastToggle(nom, on)   -> interrupteur : vert "ON" / rouge "OFF"
//    ShowToast(message, ok)     -> resultat d'action : vert (reussi) / rouge
//    ShowToastInfo(titre, sous) -> information (bleu cyan), ex. "Config salva"
//    RenderToasts()             -> chaque frame (apres DrawMenu), ForegroundDrawList
//
//  Thread de rendu uniquement (pas de mutex). Inclure APRES Languages.h (TR)
//  et Globals.h (g_MenuScale).
// =====================================================================
#pragma once

#include <vector>
#include <string>

enum { TOAST_ON = 0, TOAST_OFF, TOAST_OK, TOAST_ERR, TOAST_INFO };

struct ToastItem {
    std::string title, sub;
    int    kind;
    double t0;           // ImGui::GetTime() a la creation
    double closeT;       // > 0 : fermeture demandee (croix) a cet instant
};
static std::vector<ToastItem> g_toasts;

// Empile un toast. Anti-spam : un meme titre re-poste dans les 0,25 s est
// rafraichi au lieu d'etre duplique (un interrupteur bascule vite ON/OFF).
static void PushToast(int kind, const char* title, const char* sub) {
    if (!title) title = "";
    if (!sub) sub = "";
    const double now = ImGui::GetTime();
    for (auto& t : g_toasts)
        if (t.title == title && (now - t.t0) < 0.25) { t.kind = kind; t.sub = sub; t.t0 = now; t.closeT = 0.0; return; }
    if (g_toasts.size() >= (size_t)5) g_toasts.erase(g_toasts.begin());
    ToastItem it; it.title = title; it.sub = sub; it.kind = kind; it.t0 = now; it.closeT = 0.0;
    g_toasts.push_back(it);
}
static void ShowToastToggle(const char* name, bool on) {
    PushToast(on ? TOAST_ON : TOAST_OFF, name, on ? TR(toast_on_sub) : TR(toast_off_sub));
}
static void ShowToast(const char* message, bool ok) {
    PushToast(ok ? TOAST_OK : TOAST_ERR, message, ok ? TR(toast_ok_sub) : TR(toast_err_sub));
}
static void ShowToastInfo(const char* title, const char* sub) { PushToast(TOAST_INFO, title, sub); }

static inline float ToastEaseOut(float x) { if (x < 0) x = 0; if (x > 1) x = 1; float a = 1.0f - x; return 1.0f - a*a*a; }

// Texte coupe ("...") pour tenir dans maxW (UTF-8 respecte).
static std::string ToastFit(ImFont* f, float size, const std::string& s, float maxW) {
    if (f->CalcTextSizeA(size, FLT_MAX, 0.0f, s.c_str()).x <= maxW) return s;
    const float dots = f->CalcTextSizeA(size, FLT_MAX, 0.0f, "...").x;
    std::string r = s;
    while (!r.empty()) {
        size_t n = r.size() - 1;
        while (n > 0 && ((unsigned char)r[n] & 0xC0) == 0x80) n--;
        r.resize(n);
        if (f->CalcTextSizeA(size, FLT_MAX, 0.0f, r.c_str()).x + dots <= maxW) break;
    }
    return r + "...";
}

static void RenderToasts() {
    if (g_toasts.empty()) return;
    const double now = ImGui::GetTime();
    const float IN = 0.30f, HOLD = 2.8f, OUT = 0.40f;
    const ImGuiIO& io = ImGui::GetIO();
    if (io.DisplaySize.x <= 1.0f || io.DisplaySize.y <= 1.0f) return;
    const float nominalScale = (g_MenuScale > 0.1f) ? g_MenuScale : 1.0f;
    const float sc = ImMin(nominalScale, ImMax(0.58f, ImMin(io.DisplaySize.x / 700.0f, io.DisplaySize.y / 380.0f)));
    const float M = ImClamp(g_ToastMargin * sc, 5.0f, ImMin(io.DisplaySize.x, io.DisplaySize.y) * 0.18f);
    const float W = ImMax(1.0f, ImMin(360.0f * sc, io.DisplaySize.x - 2.0f * M));
    const float H = ImMax(1.0f, ImMin(70.0f * sc, io.DisplaySize.y - 2.0f * M));
    const float GAP = 8.0f * sc;
    int mode = ImClamp((int)(g_ToastAnchor + 0.5f), 0, 5);
    if (mode == 0) mode = g_MenuFullscreen ? 5 : 1;
    const bool bottom = (mode == 3 || mode == 4 || mode == 5);
    const bool left = (mode == 2 || mode == 4);
    const float targetX = (mode == 5) ? (io.DisplaySize.x - W) * 0.5f : (left ? M : io.DisplaySize.x - M - W);
    int maxShown = (int)((io.DisplaySize.y - 2.0f * M + GAP) / (H + GAP));
    maxShown = ImClamp(maxShown, 1, 5);
    const int count = ImMin((int)g_toasts.size(), maxShown);
    const int first = (int)g_toasts.size() - count;
    const float stackHeight = (float)count * H + (float)ImMax(0, count - 1) * GAP;
    const float firstY = bottom ? io.DisplaySize.y - M - stackHeight : M;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImFont* font = ImGui::GetFont();
    const float titleSz = 17.0f * sc, subSz = 13.0f * sc, tagSz = 12.5f * sc;
    // Garantit que les toasts et leurs animations restent sur l'ecran.
    dl->PushClipRect(ImVec2(0.0f, 0.0f), io.DisplaySize, true);
    for (int i = 0; i < (int)g_toasts.size(); ) {
        ToastItem& t = g_toasts[i];
        const float age = (float)(now - t.t0);
        float outAge = age - (IN + HOLD);
        if (t.closeT > 0.0) outAge = ImMax(outAge, (float)(now - t.closeT) * 1.6f);
        if (outAge >= OUT) { g_toasts.erase(g_toasts.begin() + i); continue; }
        if (i < first) { ++i; continue; }
        float a = 1.0f;
        if (age < IN) a = ToastEaseOut(age / IN);
        if (outAge > 0.0f) a *= 1.0f - ToastEaseOut(outAge / OUT);
        const float slide = (1.0f - a) * ImMin(32.0f * sc, W * 0.15f);
        const float dx = left ? -slide : slide;
        const float x = ImClamp(targetX + dx, M, io.DisplaySize.x - M - W);
        const float y = ImClamp(firstY + (float)(i - first) * (H + GAP), M, io.DisplaySize.y - M - H);
        const ImVec2 p0(x, y), p1(x + W, y + H);
        const float rr = 12.0f * sc;
        const int A = (int)(a * 255.0f + 0.5f);

        ImU32 acc; int ar, ag, ab;
        switch (t.kind) {
            case TOAST_ON: case TOAST_OK: ar = 40;  ag = 200; ab = 90;  break;   // vert
            case TOAST_INFO:              ar = 40;  ag = 190; ab = 230; break;   // cyan
            default:                      ar = 240; ag = 50;  ab = 60;  break;   // rouge
        }
        acc = IM_COL32(ar, ag, ab, A);
        const ImU32 accSoft = IM_COL32(ar, ag, ab, (int)(a * 40.0f));

        // ombre + halo de la couleur d'accent
        for (int s = 4; s >= 1; --s) {
            const float e = (float)s * 2.5f * sc;
            dl->AddRectFilled(ImVec2(p0.x - e, p0.y - e + 3.0f * sc), ImVec2(p1.x + e, p1.y + e + 3.0f * sc),
                              IM_COL32(0, 0, 0, (int)(a * 12.0f)), rr + e);
        }
        dl->AddRectFilled(ImVec2(p0.x - 2.0f, p0.y - 2.0f), ImVec2(p1.x + 2.0f, p1.y + 2.0f), accSoft, rr + 2.0f);
        // carte
        dl->AddRectFilled(p0, p1, IM_COL32(14, 15, 18, (int)(a * 240.0f)), rr);
        dl->AddRectFilledMultiColor(ImVec2(p0.x + 4.0f * sc, p0.y + 1.0f), ImVec2(p0.x + W * 0.45f, p1.y - 1.0f),
                                    IM_COL32(ar, ag, ab, (int)(a * 34.0f)), IM_COL32(ar, ag, ab, 0),
                                    IM_COL32(ar, ag, ab, 0), IM_COL32(ar, ag, ab, (int)(a * 34.0f)));
        dl->AddRect(p0, p1, IM_COL32(ar, ag, ab, (int)(a * 200.0f)), rr, 0, 1.5f * sc);
        // barre d'accent a gauche
        dl->AddRectFilled(p0, ImVec2(p0.x + 5.0f * sc, p1.y), acc, rr, ImDrawFlags_RoundCornersLeft);

        // icone ronde : check / croix / i
        const float icx = p0.x + 38.0f * sc, icy = (p0.y + p1.y) * 0.5f, icr = 15.0f * sc;
        dl->AddCircle(ImVec2(icx, icy), icr, acc, 32, 2.2f * sc);
        const ImU32 mk = acc;
        if (t.kind == TOAST_ON || t.kind == TOAST_OK) {
            dl->AddLine(ImVec2(icx - 6.5f * sc, icy + 0.5f * sc), ImVec2(icx - 2.0f * sc, icy + 5.0f * sc), mk, 2.6f * sc);
            dl->AddLine(ImVec2(icx - 2.0f * sc, icy + 5.0f * sc), ImVec2(icx + 6.5f * sc, icy - 5.0f * sc), mk, 2.6f * sc);
        } else if (t.kind == TOAST_INFO) {
            dl->AddCircleFilled(ImVec2(icx, icy - 6.0f * sc), 2.0f * sc, mk, 12);
            dl->AddLine(ImVec2(icx, icy - 1.5f * sc), ImVec2(icx, icy + 7.0f * sc), mk, 2.8f * sc);
        } else {
            dl->AddLine(ImVec2(icx - 5.5f * sc, icy - 5.5f * sc), ImVec2(icx + 5.5f * sc, icy + 5.5f * sc), mk, 2.6f * sc);
            dl->AddLine(ImVec2(icx - 5.5f * sc, icy + 5.5f * sc), ImVec2(icx + 5.5f * sc, icy - 5.5f * sc), mk, 2.6f * sc);
        }

        // croix de fermeture (haut droite) : touche = fermer
        const ImVec2 xc(p1.x - 16.0f * sc, p0.y + 16.0f * sc);
        const float xr = 5.0f * sc;
        dl->AddLine(ImVec2(xc.x - xr, xc.y - xr), ImVec2(xc.x + xr, xc.y + xr), IM_COL32(200, 200, 205, (int)(a * 200.0f)), 1.6f * sc);
        dl->AddLine(ImVec2(xc.x - xr, xc.y + xr), ImVec2(xc.x + xr, xc.y - xr), IM_COL32(200, 200, 205, (int)(a * 200.0f)), 1.6f * sc);
        if (t.closeT <= 0.0 && io.MouseClicked[0]) {
            const ImVec2 m = io.MousePos;
            if (m.x >= xc.x - 18.0f * sc && m.x <= xc.x + 18.0f * sc && m.y >= xc.y - 18.0f * sc && m.y <= xc.y + 18.0f * sc)
                t.closeT = now;
        }

        // textes
        const float tx = p0.x + 66.0f * sc;
        const float maxX = p1.x - 34.0f * sc;
        const std::string tl = ToastFit(font, titleSz, t.title, maxX - tx);
        dl->AddText(font, titleSz, ImVec2(tx, p0.y + 13.0f * sc), IM_COL32(255, 255, 255, A), tl.c_str());
        // etiquette ON / OFF (interrupteurs) en bas a droite
        float subMax = maxX;
        if (t.kind == TOAST_ON || t.kind == TOAST_OFF) {
            const char* tag = (t.kind == TOAST_ON) ? "ON" : "OFF";
            const ImVec2 ts = font->CalcTextSizeA(tagSz, FLT_MAX, 0.0f, tag);
            dl->AddText(font, tagSz, ImVec2(p1.x - 14.0f * sc - ts.x, p1.y - 10.0f * sc - ts.y), acc, tag);
            subMax = p1.x - 22.0f * sc - ts.x;
        }
        if (!t.sub.empty()) {
            const std::string sl = ToastFit(font, subSz, t.sub, subMax - tx);
            dl->AddText(font, subSz, ImVec2(tx, p0.y + 17.0f * sc + titleSz), IM_COL32(190, 190, 198, (int)(a * 230.0f)), sl.c_str());
        }

        ++i;
    }
    dl->PopClipRect();
}
