#pragma once
// =====================================================================
//  ZukeBRKeyboard.h — clavier du menu au style ZUKE BR.
//
//  Affiche quand le clavier natif est desactive (Settings > Teclado) ou
//  indisponible (ancien GLES3JNIView injecte). Etat dans Keyboard.h :
//  showVirtualKeyboard / currentTargetBuffer / currentTargetSize / capsLock /
//  g_kbCaret (curseur, en octets, sur une frontiere UTF-8).
//
//  - Disposition qui SUIT LA LANGUE du menu : cyrillique (RU), ç (PT-BR),
//    ñ (ES) ; la couche "?123" donne les accents de la langue + symboles.
//  - Curseur : ◀ ▶ (repetition au maintien) ou tap dans le texte.
//  - Effacer au curseur (repetition au maintien), tout effacer, copier, coller
//    (presse-papiers Android, repli interne).
//  Texte en UTF-8 : insertion / effacement par CARACTERE, jamais par octet.
// =====================================================================

namespace ZukeBR {

enum { KEY_NORMAL = 0, KEY_ACCENT = 1, KEY_DANGER = 2 };

// Une touche : rendu ZUKE BR, flash rouge a l'appui. Retourne le clic.
inline bool KeyCap(const char* label_id, const ImVec2& size, int kind = KEY_NORMAL) {
    const float s = S();
    const bool clicked = ImGui::InvisibleButton(label_id, size);
    const bool hover = ImGui::IsItemHovered();
    const bool held  = ImGui::IsItemActive();
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = ImMin(10.0f * s, (b.y - a.y) * 0.3f);
    ImU32 fill, border;
    if (kind == KEY_ACCENT) {
        fill   = held ? IM_COL32(225, 32, 44, 255) : hover ? IM_COL32(190, 22, 34, 250) : IM_COL32(150, 16, 26, 245);
        border = kRedLight;
    } else if (kind == KEY_DANGER) {
        fill   = held ? IM_COL32(200, 20, 28, 255) : hover ? IM_COL32(140, 14, 20, 250) : IM_COL32(80, 9, 13, 245);
        border = IM_COL32(255, 95, 95, 220);
    } else {
        fill   = held ? IM_COL32(170, 18, 30, 255) : hover ? IM_COL32(58, 16, 23, 250) : IM_COL32(30, 14, 19, 245);
        border = hover ? kRedLight : IM_COL32(140, 20, 28, 220);
    }
    dl->AddRectFilled(ImVec2(a.x, a.y + 2.0f * s), ImVec2(b.x, b.y + 2.0f * s), IM_COL32(0, 0, 0, 90), rr);   // ombre
    dl->AddRectFilled(a, b, fill, rr);
    dl->AddRect(a, b, border, rr, 0, 1.2f);
    dl->AddLine(ImVec2(a.x + rr, a.y + 1.5f), ImVec2(b.x - rr, a.y + 1.5f), IM_COL32(255, 120, 125, held ? 120 : 40), 1.0f);
    const char* end = ImGui::FindRenderedTextEnd(label_id);
    const ImVec2 ts = ImGui::CalcTextSize(label_id, end);
    dl->AddText(ImVec2((a.x + b.x - ts.x) * 0.5f, (a.y + b.y - ts.y) * 0.5f), kText, label_id, end);
    return clicked;
}

// Repetition au maintien (Effacer, fleches) : appeler JUSTE apres la touche.
// Le 1er effet vient du clic ; ensuite toutes les 50 ms apres 0,45 s d'appui.
struct KeyRepeat { double held = -1.0, last = 0.0; };
inline bool Repeat(KeyRepeat& r) {
    const double now = ImGui::GetTime();
    if (!ImGui::IsItemActive()) { r.held = -1.0; return false; }
    if (r.held < 0.0) { r.held = now; r.last = now; return false; }
    if (now - r.held > 0.45 && now - r.last > 0.05) { r.last = now; return true; }
    return false;
}

// ── UTF-8 (caracteres du plan de base : latin, accents, cyrillique) ──
inline int Utf8Encode(unsigned int cp, char* out) {
    if (cp < 0x80)  { out[0] = (char)cp; return 1; }
    if (cp < 0x800) { out[0] = (char)(0xC0 | (cp >> 6)); out[1] = (char)(0x80 | (cp & 0x3F)); return 2; }
    out[0] = (char)(0xE0 | (cp >> 12)); out[1] = (char)(0x80 | ((cp >> 6) & 0x3F)); out[2] = (char)(0x80 | (cp & 0x3F));
    return 3;
}
// Decode le caractere a s[*i] et avance *i. Sequence invalide -> '?'.
inline unsigned int Utf8Decode(const char* s, size_t* i) {
    const unsigned char c = (unsigned char)s[*i];
    if (c < 0x80) { (*i)++; return c; }
    int n = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : (c >= 0xC0) ? 1 : 0;
    unsigned int cp = (n == 3) ? (c & 0x07) : (n == 2) ? (c & 0x0F) : (c & 0x1F);
    (*i)++;
    if (n == 0) return '?';
    for (int k = 0; k < n; k++) {
        const unsigned char cc = (unsigned char)s[*i];
        if ((cc & 0xC0) != 0x80) return '?';
        cp = (cp << 6) | (cc & 0x3F);
        (*i)++;
    }
    return cp;
}
inline size_t Utf8Prev(const char* s, size_t i) {
    if (i == 0) return 0;
    i--;
    while (i > 0 && ((unsigned char)s[i] & 0xC0) == 0x80) i--;
    return i;
}
inline size_t Utf8Next(const char* s, size_t i, size_t len) {
    if (i >= len) return len;
    i++;
    while (i < len && ((unsigned char)s[i] & 0xC0) == 0x80) i++;
    return i;
}
// Majuscule : ASCII, latin-1 (à..þ), cyrillique (а..я, ё).
inline unsigned int CpUpper(unsigned int c) {
    if (c >= 'a' && c <= 'z') return c - 32;
    if (c >= 0xE0 && c <= 0xFE && c != 0xF7) return c - 0x20;
    if (c >= 0x430 && c <= 0x44F) return c - 0x20;
    if (c == 0x451) return 0x401;
    return c;
}
inline int Utf8Count(const char* s) {
    int n = 0;
    for (size_t i = 0; s[i]; ) { Utf8Decode(s, &i); n++; }
    return n;
}

// ── Edition au curseur (buffer cible + g_kbCaret) ──
inline void KbClampCaret() {
    if (!currentTargetBuffer) { g_kbCaret = 0; return; }
    const size_t len = strlen(currentTargetBuffer);
    if (g_kbCaret > len) g_kbCaret = len;
    while (g_kbCaret > 0 && ((unsigned char)currentTargetBuffer[g_kbCaret] & 0xC0) == 0x80) g_kbCaret--;
}
inline bool KbInsertUtf8(const char* u, size_t n) {
    char* buf = currentTargetBuffer;
    if (!buf || currentTargetSize < 2 || n == 0) return false;
    const size_t len = strlen(buf);
    if (len + n + 1 > currentTargetSize) return false;   // plus de place
    memmove(buf + g_kbCaret + n, buf + g_kbCaret, len - g_kbCaret + 1);
    memcpy(buf + g_kbCaret, u, n);
    g_kbCaret += n;
    return true;
}
inline void KbInsertCp(unsigned int cp) { char u[4]; const int n = Utf8Encode(cp, u); KbInsertUtf8(u, (size_t)n); }
inline void KbBackspace() {
    char* buf = currentTargetBuffer;
    if (!buf || g_kbCaret == 0) return;
    const size_t p = Utf8Prev(buf, g_kbCaret);
    const size_t len = strlen(buf);
    memmove(buf + p, buf + g_kbCaret, len - g_kbCaret + 1);
    g_kbCaret = p;
}
inline void KbLeft()  { if (currentTargetBuffer) g_kbCaret = Utf8Prev(currentTargetBuffer, g_kbCaret); }
inline void KbRight() { if (currentTargetBuffer) g_kbCaret = Utf8Next(currentTargetBuffer, g_kbCaret, strlen(currentTargetBuffer)); }
inline void KbClear() { if (currentTargetBuffer) { currentTargetBuffer[0] = '\0'; g_kbCaret = 0; } }
inline void KbPaste() {
    char tmp[512];
    ClipboardGet(tmp, sizeof(tmp));
    for (char* p = tmp; *p; p++) if (*p == '\n' || *p == '\r' || *p == '\t') *p = ' ';   // une seule ligne
    const size_t n = strlen(tmp);
    for (size_t i = 0; i < n; ) {                          // caractere par caractere : jamais coupe
        const size_t j = Utf8Next(tmp, i, n);
        if (!KbInsertUtf8(tmp + i, j - i)) break;          // buffer plein
        i = j;
    }
}

// ── Dispositions (UTF-8) selon la langue du menu ──
struct KbRows { const char* r2; const char* r3; const char* r4; };
inline KbRows KbLetters(int lang) {
    switch (lang) {
        case LANG_RU:   return { "йцукенгшщзх", "фывапролджэ", "ячсмитьбю" };
        case LANG_PTBR: return { "qwertyuiop", "asdfghjklç", "zxcvbnm" };
        case LANG_FR:   return { "azertyuiop", "qsdfghjklm", "wxcvbn" };
        case LANG_ES:   return { "qwertyuiop", "asdfghjklñ", "zxcvbnm" };
        default:        return { "qwertyuiop", "asdfghjkl",  "zxcvbnm" };   // EN, IT, ID
    }
}
inline KbRows KbSymbols(int lang) {
    const char* acc;
    switch (lang) {
        case LANG_PTBR: acc = "áâãàéêíóôõú"; break;
        case LANG_ES:   acc = "áéíóúüñ¿¡";   break;
        case LANG_IT:   acc = "àèéìíòóùú";   break;
        case LANG_FR:   acc = "àâçéèêëîïôùûüÿœæ"; break;
        case LANG_RU:   acc = "ёъ-_.,<>[]";  break;
        default:        acc = "-_.,~^<>[]";  break;
    }
    return { acc, "@#$%&*()+=", "!?;:'\"/\\" };
}

// Ligne de touches caracteres. kw = largeur de reference (grille de 10) ; une
// ligne plus longue se resserre, une plus courte se centre.
inline void KbCharRow(const char* row, int rowId, float rowW, float kw, float kh, float gap, bool upper) {
    const int n = Utf8Count(row);
    if (n <= 0) return;
    float w = kw;
    if (n * kw + (n - 1) * gap > rowW) w = (rowW - (n - 1) * gap) / (float)n;
    const float used = n * w + (n - 1) * gap;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (rowW - used) * 0.5f);
    size_t i = 0;
    for (int k = 0; k < n; k++) {
        unsigned int cp = Utf8Decode(row, &i);
        if (upper) cp = CpUpper(cp);
        char u[4]; const int ul = Utf8Encode(cp, u);
        char lbl[32]; snprintf(lbl, sizeof(lbl), "%.*s###k%d_%d", ul, u, rowId, k);
        if (k) ImGui::SameLine(0.0f, gap);
        if (KeyCap(lbl, ImVec2(w, kh))) KbInsertCp(cp);
    }
}

} // namespace ZukeBR

void DrawVirtualKeyboard() {
    if (!showVirtualKeyboard || g_MenuFullscreen || g_UseNativeKeyboard || g_kbInlineActive || g_kbOpen) {
        showVirtualKeyboard = false;
        return;
    }
    using namespace ZukeBR;
    const float s = S();
    const ImGuiIO& io = ImGui::GetIO();
    KbClampCaret();   // le buffer a pu changer ailleurs (ex. croix d'une recherche)

    // Borne physique de l'ecran. La fenetre reste toujours dans le viewport,
    // meme sur un petit telephone, en mode paysage ou avec taille a 250%.
    const float safe = 6.0f;
    const float usableW = ImMax(160.0f, io.DisplaySize.x - 2.0f * safe);
    const float usableH = ImMax(110.0f, io.DisplaySize.y - 2.0f * safe);
    float pad = ImMin(14.0f * s, usableW * 0.035f);
    float gap = ImMin(6.0f * s, usableW * 0.012f);
    float kw = ImMin(62.0f * s, (usableW - 2.0f * pad - 9.0f * gap) / 10.0f);
    kw = ImMax(8.0f, kw);
    float kh = ImMax(kw * 0.82f, ImGui::GetFontSize() + 12.0f * s);
    const float estH = 2.0f * pad + 7.2f * kh + 7.0f * gap;
    const float factor = ImClamp(usableH / ImMax(1.0f, estH), 0.40f, 1.0f);
    pad *= factor; gap *= factor; kw *= factor; kh *= factor;
    const float rowW = kw * 10.0f + gap * 9.0f;
    const float winW = ImMin(usableW, rowW + pad * 2.0f);
    const float winH = ImMin(usableH, 2.0f * pad + 7.4f * kh + 8.0f * gap);

    static bool       s_symbols = false;   // couche ?123 (accents + symboles)
    static float      s_scroll  = 0.0f;    // defilement horizontal de l'apercu
    static double     s_lastEdit = 0.0;    // curseur fixe juste apres une saisie
    static KeyRepeat  s_repBs, s_repL, s_repR;
    const size_t before = currentTargetBuffer ? strlen(currentTargetBuffer) : 0;
    const size_t caretBefore = g_kbCaret;

    if (!g_KeyboardMovable)
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y - safe), ImGuiCond_Always, ImVec2(0.5f, 1.0f));
    else
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y - safe), ImGuiCond_FirstUseEver, ImVec2(0.5f, 1.0f));
    ImGui::SetNextWindowSize(ImVec2(winW, winH), ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pad, pad));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 18.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(gap, gap));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.045f, 0.016f, 0.028f, 0.98f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.83f, 0.12f, 0.16f, 0.92f));
    ImGui::PushStyleColor(ImGuiCol_Text, ColText());

    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                   (g_KeyboardMovable ? 0 : ImGuiWindowFlags_NoMove) | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings;
    if (ImGui::Begin("##zk_keyboard", nullptr, flags)) {
        // Garder le clavier au premier plan, y compris lorsque le menu occupe tout l'ecran.
        // Do not steal focus from text fields every frame.
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 wp = ImGui::GetWindowPos();
        dl->AddLine(ImVec2(wp.x + 26.0f * s, wp.y + 2.0f), ImVec2(wp.x + winW - 26.0f * s, wp.y + 2.0f), IM_COL32(242, 45, 55, 150), 1.4f);

        // En-tete : titre (ou "Copie !" juste apres une copie) + coller / copier /
        // tout effacer / fermer.
        static double s_copiedAt = -10.0;
        ImGui::AlignTextToFramePadding();
        if (ImGui::GetTime() - s_copiedAt < 1.2)
            ImGui::TextColored(ColGood(), ICON_FA_COPY "  %s", TR(pet_copied));
        else
            ImGui::TextColored(ColTitle(), ICON_FA_KEYBOARD "  %s", TR(zk_sec_keyboard));
        const float cb = ImGui::GetFrameHeight() + 4.0f * s;
        ImGui::SameLine(ImGui::GetContentRegionMax().x - (cb * 4.0f + gap * 3.0f));
        if (KeyCap(ICON_FA_PASTE "###zkkb_paste", ImVec2(cb, cb))) KbPaste();
        ImGui::SameLine(0.0f, gap);
        if (KeyCap(ICON_FA_COPY "###zkkb_copy", ImVec2(cb, cb)) && currentTargetBuffer && currentTargetBuffer[0]) {
            ClipboardSet(currentTargetBuffer);
            s_copiedAt = ImGui::GetTime();
        }
        ImGui::SameLine(0.0f, gap);
        if (KeyCap(ICON_FA_ERASER "###zkkb_clear", ImVec2(cb, cb), KEY_DANGER)) KbClear();
        ImGui::SameLine(0.0f, gap);
        if (KeyCap(ICON_FA_XMARK "###zkkb_close", ImVec2(cb, cb))) showVirtualKeyboard = false;

        // Apercu du texte : curseur visible, defilement horizontal, tap = placer le curseur.
        {
            const float ph = kh * 0.95f;
            const ImVec2 a = ImGui::GetCursorScreenPos();
            const ImVec2 b(a.x + rowW, a.y + ph);
            const bool tapped = ImGui::InvisibleButton("##zkkb_preview", ImVec2(rowW, ph));
            dl->AddRectFilled(a, b, IM_COL32(20, 8, 12, 250), 10.0f * s);
            dl->AddRect(a, b, ImGui::IsItemHovered() ? kRedLight : IM_COL32(150, 22, 30, 220), 10.0f * s, 0, 1.2f);

            const char* txt = currentTargetBuffer ? currentTargetBuffer : "";
            const ImVec2 ts = ImGui::CalcTextSize(txt);
            const float x0 = a.x + 12.0f * s, x1 = b.x - 14.0f * s, viewW = x1 - x0;
            const float caretX = ImGui::CalcTextSize(txt, txt + g_kbCaret).x;
            if (ts.x <= viewW) s_scroll = 0.0f;
            else {
                if (caretX - s_scroll > viewW) s_scroll = caretX - viewW;
                if (caretX - s_scroll < 0.0f)  s_scroll = caretX;
                s_scroll = ImClamp(s_scroll, 0.0f, ts.x - viewW);
            }
            if (tapped && currentTargetBuffer) {
                // Frontiere de caractere la plus proche du doigt.
                const float mx = io.MousePos.x - (x0 - s_scroll);
                const size_t len = strlen(txt);
                size_t best = 0, i = 0; float bestD = 1e9f;
                for (;;) {
                    const float d = fabsf(ImGui::CalcTextSize(txt, txt + i).x - mx);
                    if (d < bestD) { bestD = d; best = i; }
                    if (i >= len) break;
                    i = Utf8Next(txt, i, len);
                }
                g_kbCaret = best;
                s_lastEdit = ImGui::GetTime();
            }
            const ImRect clip(ImVec2(x0 - 1.0f, a.y), ImVec2(x1 + 4.0f * s, b.y));
            ImGui::RenderTextClipped(ImVec2(x0 - s_scroll, a.y), ImVec2(x0 - s_scroll + ts.x + 1.0f, b.y),
                                     txt, NULL, &ts, ImVec2(0.0f, 0.5f), &clip);
            const double now = ImGui::GetTime();
            if (now - s_lastEdit < 0.6 || fmodf((float)now, 1.0f) < 0.55f) {
                const float cx = x0 - s_scroll + caretX + 1.0f * s;
                const float ty = (a.y + b.y - ImGui::GetFontSize()) * 0.5f;
                dl->AddLine(ImVec2(cx, ty), ImVec2(cx, ty + ImGui::GetFontSize()), kRedLight, 2.0f * s);
            }
        }

        const int lang = selectedLanguage;
        const KbRows rows = s_symbols ? KbSymbols(lang) : KbLetters(lang);
        const bool upper = capsLock && !s_symbols;

        // Ligne 1 : chiffres. Lignes 2-3 : lettres (ou accents / symboles).
        KbCharRow("1234567890", 1, rowW, kw, kh, gap, false);
        KbCharRow(rows.r2, 2, rowW, kw, kh, gap, upper);
        KbCharRow(rows.r3, 3, rowW, kw, kh, gap, upper);

        // Ligne 4 : Maj + caracteres + Effacer (au curseur, repetition au maintien).
        {
            const int n = Utf8Count(rows.r4);
            const float unit = (rowW - (n + 1) * gap) / ((float)n + 2.8f);
            const float kwc = ImMin(unit, kw);
            const float wide = (rowW - n * kwc - (n + 1) * gap) * 0.5f;
            if (KeyCap(ICON_FA_UP_LONG "###kcaps", ImVec2(wide, kh), capsLock ? KEY_ACCENT : KEY_NORMAL)) capsLock = !capsLock;
            size_t i = 0;
            for (int k = 0; k < n; k++) {
                unsigned int cp = Utf8Decode(rows.r4, &i);
                if (upper) cp = CpUpper(cp);
                char u[4]; const int ul = Utf8Encode(cp, u);
                char lbl[32]; snprintf(lbl, sizeof(lbl), "%.*s###k4_%d", ul, u, k);
                ImGui::SameLine(0.0f, gap);
                if (KeyCap(lbl, ImVec2(kwc, kh))) KbInsertCp(cp);
            }
            ImGui::SameLine(0.0f, gap);
            if (KeyCap(ICON_FA_DELETE_LEFT "###kbs", ImVec2(wide, kh), KEY_DANGER)) KbBackspace();
            if (Repeat(s_repBs)) KbBackspace();
        }

        // Ligne 5 : ?123/ABC | ◀ | espace | ▶ | OK.
        {
            const float u = kw;
            const float toggleW = u * 1.5f, arrowW = u, okW = u * 2.0f;
            const float spaceW = rowW - toggleW - 2.0f * arrowW - okW - 4.0f * gap;
            const char* layer = s_symbols ? (lang == LANG_RU ? "\xD0\x90\xD0\x91\xD0\x92###klayer" : "ABC###klayer") : "?123###klayer";
            if (KeyCap(layer, ImVec2(toggleW, kh), s_symbols ? KEY_ACCENT : KEY_NORMAL)) s_symbols = !s_symbols;
            ImGui::SameLine(0.0f, gap);
            if (KeyCap(ICON_FA_CHEVRON_LEFT "###kleft", ImVec2(arrowW, kh))) { KbLeft(); s_lastEdit = ImGui::GetTime(); }
            if (Repeat(s_repL)) { KbLeft(); s_lastEdit = ImGui::GetTime(); }
            ImGui::SameLine(0.0f, gap);
            if (KeyCap("###kspace", ImVec2(spaceW, kh))) KbInsertCp(' ');
            ImGui::SameLine(0.0f, gap);
            if (KeyCap(ICON_FA_CHEVRON_RIGHT "###kright", ImVec2(arrowW, kh))) { KbRight(); s_lastEdit = ImGui::GetTime(); }
            if (Repeat(s_repR)) { KbRight(); s_lastEdit = ImGui::GetTime(); }
            ImGui::SameLine(0.0f, gap);
            if (KeyCap(ICON_FA_CHECK "###kok", ImVec2(okW, kh), KEY_ACCENT)) showVirtualKeyboard = false;
        }
    }
    ImGui::End();
    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar(4);

    // Toute saisie / suppression : curseur fixe un instant (lisible pendant la frappe).
    const size_t after = currentTargetBuffer ? strlen(currentTargetBuffer) : 0;
    if (after != before || g_kbCaret != caretBefore) s_lastEdit = ImGui::GetTime();
}
