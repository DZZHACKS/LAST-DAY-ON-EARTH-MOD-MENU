#pragma once
// =====================================================================
//  ZukeBRItems.h — pages d'items du Game Manager (Inbox, Sac) au style ZUKE BR.
//
//  Mise en page "deux panneaux" (maquettes ZUKE BR) :
//    gauche : grand titre + compteur, recherche / filtre / tri, barre de
//             selection (tout cocher, Remplacer, Supprimer), liste d'items
//             (case, icone du jeu, nom, quantite, expiration ou case), pied.
//    droite : fiche de l'item (grande icone, quantite, description du jeu)
//             + actions, OU panneau "Remplacer", OU panneau "Ajouter".
//  Ecran etroit : les deux panneaux s'empilent.
//
//  UI SEULEMENT (thread de rendu) : les pages (InboxAddItem.h,
//  BackpackManager.h) fournissent les lignes et executent les actions sur le
//  thread du jeu, comme avant. Tout texte passe par TR().
//  Inclure APRES ItemIcons.h et ZukeBRStyle.h, AVANT InboxAddItem.h.
// =====================================================================

#include <string>
#include <vector>
#include <algorithm>
#include <unordered_set>
#include <unordered_map>

namespace ZukeBR {

static const int ITEM_QTY_MAX = 999999;

// ── Ligne generique (une par item affiche, quelle que soit la page) ──
struct ItemRow {
    void*       key = nullptr;    // identifiant STABLE (ShopInboxItem* / case d'inventaire)
    std::string id;               // id d'item du jeu
    int         qty = 0;
    // Type lisible de l'item (Material, Consumable, Weapon...). L'Inbox le
    // remplit depuis InventoryStackDescription ; les autres pages peuvent le
    // laisser vide sans modifier leur logique.
    std::string category;
    std::string categoryDisplay; // libelle localise, categorie canonique conservee pour les couleurs
    std::string sub;              // 3e colonne : expiration / case
    ImVec4      subCol = ImVec4(0.61f, 0.57f, 0.59f, 1.0f);
    int         group = 0;        // groupe du filtre (defini par la page)
    double      sortKey = 0.0;    // tri propre a la page (expiration / case)
};

enum { IP_PANEL_DETAIL = 0, IP_PANEL_REPLACE, IP_PANEL_ADD };
enum { IP_SORT_GAME = 0, IP_SORT_NAME, IP_SORT_QTY, IP_SORT_PAGE };

// Etat d'UNE page (Inbox ou Sac).
struct ItemsPage {
    char  search[64] = "";
    int   sort   = IP_SORT_GAME;
    int   filter = -1;                      // -1 = tout ; sinon un groupe
    void* focus  = nullptr;                 // ligne ouverte dans la fiche
    std::vector<void*>        checked;      // lignes cochees (ordre de coche)
    std::unordered_set<void*> checkedSet;
    int   panel = IP_PANEL_DETAIL;
    char  qty[16] = "1";                    // quantite de la fiche (Set Qty)
    void* qtyFor = nullptr;                 // ligne qui a pre-rempli qty
    char  repId[64]  = "";
    char  repQty[16] = "1";
    bool  repKeep = false;                  // true = chaque item garde sa quantite
    bool  repPick = true;                   // picker de remplacement ouvert
    // Cache de l'ordre affiche : recalcule seulement si quelque chose change.
    std::vector<int> order;
    int   cRowsVer = -1, cRowsN = -1, cNameVer = -1, cSort = -1, cFilter = -2;
    char  cSearch[64] = "\x01";
};

inline bool IpIsChecked(const ItemsPage& p, void* k) { return p.checkedSet.count(k) != 0; }
inline void IpSetChecked(ItemsPage& p, void* k, bool on) {
    if (!k) return;
    if (on) { if (p.checkedSet.insert(k).second) p.checked.push_back(k); return; }
    if (!p.checkedSet.erase(k)) return;
    for (size_t i = 0; i < p.checked.size(); i++)
        if (p.checked[i] == k) { p.checked.erase(p.checked.begin() + i); return; }
}
inline void IpClearChecked(ItemsPage& p) { p.checked.clear(); p.checkedSet.clear(); }

// Retire ce qui n'existe plus (snapshot rafraichi) : jamais d'action sur un
// pointeur perime, compteurs toujours justes.
inline void IpPurge(ItemsPage& p, const std::vector<ItemRow>& rows) {
    std::unordered_set<void*> live;
    live.reserve(rows.size() * 2 + 1);
    for (const ItemRow& r : rows) live.insert(r.key);
    if (p.focus && !live.count(p.focus)) p.focus = nullptr;
    for (size_t i = 0; i < p.checked.size(); ) {
        if (!live.count(p.checked[i])) { p.checkedSet.erase(p.checked[i]); p.checked.erase(p.checked.begin() + i); }
        else i++;
    }
}
// Cibles d'une action : les lignes cochees, sinon la ligne ouverte.
inline std::vector<void*> IpTargets(const ItemsPage& p) {
    if (!p.checked.empty()) return p.checked;
    std::vector<void*> v;
    if (p.focus) v.push_back(p.focus);
    return v;
}
inline const ItemRow* IpFind(const std::vector<ItemRow>& rows, void* k) {
    if (!k) return nullptr;
    for (const ItemRow& r : rows) if (r.key == k) return &r;
    return nullptr;
}

// ── Petits outils ────────────────────────────────────────────────────
inline bool IpContainsCI(const std::string& hay, const char* needle) {
    if (!needle || !needle[0]) return true;
    const size_t nl = strlen(needle);
    if (nl > hay.size()) return false;
    for (size_t k = 0; k + nl <= hay.size(); k++) {
        size_t j = 0;
        for (; j < nl; j++) {
            char a = hay[k + j], b = needle[j];
            if (a >= 'A' && a <= 'Z') a += 32;
            if (b >= 'A' && b <= 'Z') b += 32;
            if (a != b) break;
        }
        if (j == nl) return true;
    }
    return false;
}
inline std::string IpLower(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }

// Temps restant compact, sans mot a traduire : "2d 14h", "5h 07m", "12m 30s".
inline void FmtLeftShort(double sec, char* out, size_t n) {
    long t = (long)(sec < 0.0 ? 0.0 : sec);
    const long d = t / 86400, h = (t % 86400) / 3600, m = (t % 3600) / 60, s2 = t % 60;
    if (d > 0)      snprintf(out, n, "%ldd %ldh", d, h);
    else if (h > 0) snprintf(out, n, "%ldh %02ldm", h, m);
    else            snprintf(out, n, "%ldm %02lds", m, s2);
}

// Texte coupe proprement ("...") pour tenir dans maxW (UTF-8 respecte).
inline std::string Ellipsize(const char* t, float maxW, float scale = 1.0f) {
    if (!t) return "";
    ImFont* f = ImGui::GetFont();
    const float fs = ImGui::GetFontSize() * scale;
    if (maxW <= 0.0f) return "";
    if (f->CalcTextSizeA(fs, FLT_MAX, 0.0f, t).x <= maxW) return t;
    const float dots = f->CalcTextSizeA(fs, FLT_MAX, 0.0f, "...").x;
    std::string s(t);
    while (!s.empty()) {
        size_t n = s.size() - 1;
        while (n > 0 && ((unsigned char)s[n] & 0xC0) == 0x80) n--;   // debut du dernier caractere
        s.resize(n);
        if (f->CalcTextSizeA(fs, FLT_MAX, 0.0f, s.c_str()).x + dots <= maxW) break;
    }
    return s + "...";
}
// Texte pose sur la draw-list (pas d'item ImGui), coupe a maxX.
inline void TextAt(ImDrawList* dl, ImVec2 pos, ImU32 col, const char* t, float maxX, float scale = 1.0f) {
    const std::string e = Ellipsize(t, maxX - pos.x, scale);
    dl->AddText(ImGui::GetFont(), ImGui::GetFontSize() * scale, pos, col, e.c_str());
}

// Icone d'item du jeu dans un rectangle de la draw-list (placeholder anime sinon).
inline void ItemIconAt(ImDrawList* dl, const std::string& id, ImVec2 a, float sz) {
    if (id.empty()) { IcnPlaceholderAt(dl, a, ImVec2(sz, sz), true); return; }
    int st = ICN_NONE;
    const unsigned int gl = IcnTextureForKey(id, &st);
    if (gl) dl->AddImage((ImTextureID)(intptr_t)gl, a, ImVec2(a.x + sz, a.y + sz));
    else    IcnPlaceholderAt(dl, a, ImVec2(sz, sz), st == ICN_FAILED);
}
// Icone dans un cadre ZUKE BR (fond sombre + bordure rouge, halo si accent).
inline void FramedIconAt(ImDrawList* dl, const std::string& id, ImVec2 a, float sz, bool accent) {
    const float s = S();
    const float rr = ImMin(12.0f * s, sz * 0.18f);
    const ImVec2 b(a.x + sz, a.y + sz);
    if (accent) dl->AddRectFilled(ImVec2(a.x - 3.0f, a.y - 3.0f), ImVec2(b.x + 3.0f, b.y + 3.0f), IM_COL32(255, 20, 35, 46), rr + 3.0f);
    dl->AddRectFilled(a, b, IM_COL32(26, 7, 11, 240), rr);
    dl->AddRect(a, b, accent ? kRedLight : IM_COL32(120, 20, 28, 210), rr, 0, accent ? 1.6f : 1.0f);
    const float in = ImMax(3.0f, sz * 0.09f);
    ItemIconAt(dl, id, ImVec2(a.x + in, a.y + in), sz - in * 2.0f);
}

// Pastille de type, compacte et coloree. Elle donne un repere immediat dans
// les longues listes sans imposer de lire l'identifiant technique de l'item.
inline ImU32 ItemTypeColor(const std::string& type) {
    std::string t = type;
    for (char& c : t) if (c >= 'A' && c <= 'Z') c += 32;
    if (t.find("consum") != std::string::npos || t.find("food") != std::string::npos || t.find("medical") != std::string::npos)
        return IM_COL32(26, 142, 80, 245);
    if (t.find("material") != std::string::npos || t.find("build") != std::string::npos)
        return IM_COL32(145, 76, 18, 245);
    if (t.find("component") != std::string::npos || t.find("part") != std::string::npos)
        return IM_COL32(89, 49, 178, 245);
    if (t.find("weapon") != std::string::npos || t.find("gun") != std::string::npos)
        return IM_COL32(155, 30, 39, 245);
    if (t.find("armor") != std::string::npos || t.find("equip") != std::string::npos)
        return IM_COL32(25, 114, 157, 245);
    return IM_COL32(24, 105, 166, 245); // Resource / autre
}
inline void ItemTypePillAt(ImDrawList* dl, const std::string& type, ImVec2 a, float w, float h, const char* translated = nullptr) {
    if (type.empty() || w <= 8.0f) return;
    const float s = S(), rr = ImMin(h * 0.30f, 7.0f * s);
    const ImU32 fill = ItemTypeColor(type);
    const ImVec2 b(a.x + w, a.y + h);
    dl->AddRectFilled(a, b, fill, rr);
    dl->AddRect(a, b, IM_COL32(255, 255, 255, 60), rr, 0, 1.0f);
    const std::string label = Ellipsize(translated ? translated : type.c_str(), w - 12.0f * s, 0.82f);
    const float fs = ImGui::GetFontSize() * 0.82f;
    const ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(fs, FLT_MAX, 0.0f, label.c_str());
    dl->AddText(ImGui::GetFont(), fs, ImVec2(a.x + (w - ts.x) * 0.5f, a.y + (h - ts.y) * 0.5f), kText, label.c_str());
}

// ── Boite a fond arrondi qui s'adapte a son contenu ─────────────────
//  Le fond est dessine AVANT le contenu avec la hauteur mesuree a la frame
//  precedente (1 frame de retard a l'ouverture seulement). La zone de contenu
//  est retrecie a droite de la marge (les widgets "pleine largeur" restent
//  dans la boite) puis restauree a l'identique dans EndBox.
//  style : 0 = normal, 1 = accent rouge.
struct BoxState { ImGuiID id; ImVec2 p0; float w, pad, crMax, wrMax; };
inline std::vector<BoxState>& Boxes() { static std::vector<BoxState> v; return v; }
inline std::unordered_map<ImGuiID, float>& BoxHeights() { static std::unordered_map<ImGuiID, float> m; return m; }

inline void BeginBox(const char* id, int style = 0, float pad = 12.0f) {
    const float s = S();
    ImGuiWindow* win = ImGui::GetCurrentWindow();
    BoxState st;
    st.id  = win->GetID(id);
    st.p0  = win->DC.CursorPos;
    st.w   = ImMax(ImGui::GetContentRegionAvail().x, 1.0f);
    st.pad = pad * s;
    const float h = BoxHeights()[st.id];
    if (h > 0.0f) {
        ImDrawList* dl = win->DrawList;
        const ImVec2 p1(st.p0.x + st.w, st.p0.y + h);
        const float rr = 12.0f * s;
        dl->AddRectFilled(st.p0, p1, style == 1 ? IM_COL32(52, 9, 16, g_OpaqueBg ? 250 : 215)
                                                : IM_COL32(16, 7, 11, g_OpaqueBg ? 250 : 200), rr);
        dl->AddRect(st.p0, p1, style == 1 ? IM_COL32(255, 77, 80, 210) : kBorder, rr, 0, style == 1 ? 1.4f : 1.0f);
        dl->AddLine(ImVec2(st.p0.x + rr, st.p0.y + 1.5f), ImVec2(p1.x - rr, st.p0.y + 1.5f), IM_COL32(255, 110, 115, style == 1 ? 70 : 30), 1.0f);
    }
    st.crMax = win->ContentRegionRect.Max.x;
    st.wrMax = win->WorkRect.Max.x;
    const float inner = st.p0.x + st.w - st.pad;
    win->ContentRegionRect.Max.x = ImMin(win->ContentRegionRect.Max.x, inner);
    win->WorkRect.Max.x          = ImMin(win->WorkRect.Max.x, inner);
    Boxes().push_back(st);
    ImGui::SetCursorScreenPos(ImVec2(st.p0.x + st.pad, st.p0.y + st.pad));
    ImGui::BeginGroup();
}
inline void EndBox() {
    ImGui::EndGroup();
    if (Boxes().empty()) return;
    const BoxState st = Boxes().back();
    Boxes().pop_back();
    ImGuiWindow* win = ImGui::GetCurrentWindow();
    win->ContentRegionRect.Max.x = st.crMax;
    win->WorkRect.Max.x          = st.wrMax;
    const float bottom = ImGui::GetItemRectMax().y + st.pad;
    BoxHeights()[st.id] = bottom - st.p0.y;
    ImGui::SetCursorScreenPos(ImVec2(st.p0.x, bottom));
    ImGui::Dummy(ImVec2(st.w, 0.0f));
}

// ── Widgets ──────────────────────────────────────────────────────────
// Visuel de case a cocher (carre arrondi ; rouge plein + coche si cochee,
// tiret si "en partie").
inline void CheckVisual(ImDrawList* dl, ImVec2 a, float sz, bool on, bool mixed, bool hover) {
    const float s = S();
    const ImVec2 b(a.x + sz, a.y + sz);
    const float rr = 6.0f * s;
    if (on || mixed) {
        dl->AddRectFilled(a, b, IM_COL32(205, 22, 34, 255), rr);
        dl->AddRect(a, b, kRedLight, rr, 0, 1.4f);
        if (on) ImGui::RenderCheckMark(dl, ImVec2(a.x + sz * 0.2f, a.y + sz * 0.2f), kText, sz * 0.6f);
        else    dl->AddLine(ImVec2(a.x + sz * 0.25f, a.y + sz * 0.5f), ImVec2(b.x - sz * 0.25f, a.y + sz * 0.5f), kText, 2.4f * s);
    } else {
        dl->AddRectFilled(a, b, IM_COL32(18, 8, 12, 235), rr);
        dl->AddRect(a, b, hover ? kRedLight : IM_COL32(160, 26, 34, 215), rr, 0, 1.4f);
    }
}
// Case a cocher autonome. Retourne le clic.
inline bool CheckSquare(const char* id, bool on, bool mixed = false) {
    const float sz = 26.0f * S();
    const bool clicked = ImGui::InvisibleButton(id, ImVec2(sz, sz));
    CheckVisual(ImGui::GetWindowDrawList(), ImGui::GetItemRectMin(), sz, on, mixed, ImGui::IsItemHovered());
    return clicked;
}

// Grand titre de panneau : icone rouge + titre (+ compteur).
inline void PaneTitle(const char* icon, const char* title, int count = -1, float scale = 1.28f) {
    const float s = S();
    ImGui::SetWindowFontScale(scale);
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kRed), "%s", icon);
    ImGui::SameLine(0.0f, 10.0f * s);
    ImGui::TextColored(ColText(), "%s", title);
    ImGui::SetWindowFontScale(1.0f);
    if (count >= 0) {
        char b[16]; snprintf(b, sizeof(b), "%d", count);
        ImGui::SameLine(0.0f, 10.0f * s);
        Badge(b, true);
    }
}

// [-] [champ] [+] (+ MAX). Le champ ouvre le clavier ; -/+ ajustent la valeur.
inline void QtyStepper(const char* id, char* buf, size_t sz, int lo, int hi, bool showMax) {
    const float s = S();
    ImGui::PushID(id);
    const float bh = ImGui::GetFrameHeight() + 6.0f * s;
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    const float maxW = showMax ? ImGui::CalcTextSize("MAX").x + 34.0f * s : 0.0f;
    int v = atoi(buf);

    // Sur les petits ecrans le champ ne doit jamais pousser les boutons hors
    // de la carte. On bascule alors en controles simples sur deux lignes.
    const float avail = ImGui::GetContentRegionAvail().x;
    const float inlineMin = 3.0f * bh + 70.0f * s + 2.0f * sp + (showMax ? maxW + sp : 0.0f);
    if (avail < inlineMin) {
        Field("###f", buf, sz, -1.0f, "0");
        const float w = (ImGui::GetContentRegionAvail().x - (showMax ? 2.0f * sp : sp)) / (showMax ? 3.0f : 2.0f);
        if (Btn(ICON_FA_MINUS "###m", ImVec2(w, bh), BTN_SECONDARY, v > lo)) { v = ImMax(lo, v - 1); snprintf(buf, sz, "%d", v); }
        ImGui::SameLine();
        if (Btn(ICON_FA_PLUS "###p", ImVec2(w, bh), BTN_PRIMARY, v < hi)) { v = ImClamp(v + 1, lo, hi); snprintf(buf, sz, "%d", v); }
        if (showMax) {
            ImGui::SameLine();
            if (Btn("MAX###x", ImVec2(-1.0f, bh))) snprintf(buf, sz, "%d", hi);
        }
        ImGui::PopID();
        return;
    }
    if (Btn(ICON_FA_MINUS "###m", ImVec2(bh, bh), BTN_SECONDARY, v > lo)) { v = ImMax(lo, v - 1); snprintf(buf, sz, "%d", v); }
    ImGui::SameLine();
    const float fw = ImMax(70.0f * s, ImGui::GetContentRegionAvail().x - bh - sp - (showMax ? maxW + sp : 0.0f));
    Field("###f", buf, sz, fw, "0");
    ImGui::SameLine();
    if (Btn(ICON_FA_PLUS "###p", ImVec2(bh, bh), BTN_PRIMARY, v < hi)) { v = ImClamp(v + 1, lo, hi); snprintf(buf, sz, "%d", v); }
    if (showMax) {
        ImGui::SameLine();
        if (Btn("MAX###x", ImVec2(maxW, bh))) snprintf(buf, sz, "%d", hi);
    }
    ImGui::PopID();
}

// Carte d'option radio (titre + sous-titre). Retourne le clic.
inline bool RadioCard(const char* id, const char* title, const char* sub, bool on, float w) {
    const float s = S();
    const float h = 62.0f * s;
    const bool clicked = ImGui::InvisibleButton(id, ImVec2(w, h));
    const bool hover = ImGui::IsItemHovered();
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = 10.0f * s;
    dl->AddRectFilled(a, b, on ? IM_COL32(78, 10, 18, 240) : hover ? IM_COL32(40, 12, 19, 235) : IM_COL32(18, 8, 12, 225), rr);
    dl->AddRect(a, b, on ? kRedLight : IM_COL32(110, 18, 26, 200), rr, 0, on ? 1.6f : 1.0f);
    const ImVec2 c(a.x + 22.0f * s, (a.y + b.y) * 0.5f);
    dl->AddCircle(c, 10.0f * s, on ? kRedLight : IM_COL32(170, 150, 155, 220), 24, 1.6f);
    if (on) dl->AddCircleFilled(c, 5.5f * s, IM_COL32(244, 34, 43, 255), 20);
    const float tx = a.x + 42.0f * s;
    const float fs = ImGui::GetFontSize();
    TextAt(dl, ImVec2(tx, a.y + 10.0f * s), kText, title, b.x - 8.0f * s);
    TextAt(dl, ImVec2(tx, a.y + 14.0f * s + fs), kMuted, sub, b.x - 8.0f * s, 0.82f);
    return clicked;
}

// Tuile d'item (grille "Items selected") : icone + nom + type + quantite.
inline void ItemTile(const std::string& id, int qty, float w, const std::string& type = "") {
    const float s = S();
    const float h = w + 4.0f * s;
    ImGui::Dummy(ImVec2(w, h));
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = 10.0f * s;
    dl->AddRectFilled(a, b, IM_COL32(22, 9, 13, 235), rr);
    dl->AddRect(a, b, IM_COL32(120, 20, 28, 200), rr, 0, 1.0f);
    const float ic = w * 0.46f;
    ItemIconAt(dl, id, ImVec2(a.x + (w - ic) * 0.5f, a.y + 8.0f * s), ic);
    const std::string nm = Ellipsize(IcnItemLabel(id).c_str(), w - 10.0f * s, 0.82f);
    const float fs = ImGui::GetFontSize();
    const float nw = ImGui::GetFont()->CalcTextSizeA(fs * 0.82f, FLT_MAX, 0.0f, nm.c_str()).x;
    dl->AddText(ImGui::GetFont(), fs * 0.82f, ImVec2(a.x + (w - nw) * 0.5f, a.y + 12.0f * s + ic), kText, nm.c_str());
    char q[64];
    if (type.empty()) snprintf(q, sizeof(q), "x%d", qty);
    else              snprintf(q, sizeof(q), "%s  x%d", Ellipsize(type.c_str(), w * 0.54f, 0.64f).c_str(), qty);
    const float qfs = type.empty() ? fs : fs * 0.64f;
    const float qw = ImGui::GetFont()->CalcTextSizeA(qfs, FLT_MAX, 0.0f, q).x;
    dl->AddText(ImGui::GetFont(), qfs, ImVec2(a.x + (w - qw) * 0.5f, b.y - qfs - 6.0f * s), type.empty() ? kText : ItemTypeColor(type), q);
}

// Disposition : deux panneaux cote a cote (large) ou empiles (etroit).
struct Split { bool wide; float leftW, rightW, leftH, rightH; };
// Les pages ne demandent pas toutes la meme place pour la fiche de droite.
// L'inbox profite d'une table plus large (comme l'ecran Game Manager), alors
// que le sac conserve son partage equilibre par defaut.
inline Split SplitPanes(float leftRatio = 0.55f) {
    const float s = S();
    const ImVec2 av = ImGui::GetContentRegionAvail();
    const float sx = ImGui::GetStyle().ItemSpacing.x;
    Split sp;
    sp.wide = av.x >= 700.0f * s;
    if (sp.wide) {
        const float ratio = ImClamp(leftRatio, 0.43f, 0.72f);
        sp.leftW  = floorf((av.x - sx) * ratio);
        sp.rightW = av.x - sx - sp.leftW;
        sp.leftH  = ImMax(av.y - 2.0f, 400.0f * s);
        sp.rightH = sp.leftH;
    } else {
        sp.leftW = sp.rightW = av.x;
        sp.leftH  = 440.0f * s;
        sp.rightH = 540.0f * s;
    }
    return sp;
}

// Colonne de largeur fixe (cote a cote via SameLine) : la zone de contenu est
// bornee a w le temps de la colonne (meme mecanisme que BeginBox), donc les
// widgets "pleine largeur" et les boites restent dans la colonne.
struct ColState { float crMax, wrMax; };
inline std::vector<ColState>& Cols() { static std::vector<ColState> v; return v; }
inline void BeginColumn(float w) {
    ImGuiWindow* win = ImGui::GetCurrentWindow();
    const ColState c = { win->ContentRegionRect.Max.x, win->WorkRect.Max.x };
    Cols().push_back(c);
    const float r = win->DC.CursorPos.x + ImMax(w, 1.0f);
    win->ContentRegionRect.Max.x = ImMin(c.crMax, r);
    win->WorkRect.Max.x          = ImMin(c.wrMax, r);
    ImGui::BeginGroup();
}
inline void EndColumn() {
    ImGui::EndGroup();
    if (Cols().empty()) return;
    const ColState c = Cols().back();
    Cols().pop_back();
    ImGuiWindow* win = ImGui::GetCurrentWindow();
    win->ContentRegionRect.Max.x = c.crMax;
    win->WorkRect.Max.x          = c.wrMax;
}

// Carte de mode / categorie : grande icone + TITRE + sous-titre ; rouge pleine
// si active. Le sous-titre disparait si la carte est trop etroite.
inline bool ModeCard(const char* id, const char* icon, const char* title, const char* sub, ImVec2 size, bool active) {
    const float s = S();
    const bool clicked = ImGui::InvisibleButton(id, size);
    const bool hover = ImGui::IsItemHovered();
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = 12.0f * s;
    if (active) dl->AddRectFilled(ImVec2(a.x - 3.0f, a.y - 3.0f), ImVec2(b.x + 3.0f, b.y + 3.0f), IM_COL32(255, 20, 35, 48), rr + 3.0f);
    dl->AddRectFilled(a, b, active ? IM_COL32(150, 16, 26, 245) : hover ? IM_COL32(46, 13, 21, 236) : IM_COL32(20, 9, 13, 222), rr);
    dl->AddRect(a, b, active ? kRedLight : IM_COL32(110, 18, 26, 200), rr, 0, active ? 1.8f : 1.0f);
    const float fs = ImGui::GetFontSize();
    const float is = fs * 1.45f;
    ImFont* f = ImGui::GetFont();
    const ImVec2 isz = f->CalcTextSizeA(is, FLT_MAX, 0.0f, icon);
    const float ix = a.x + 16.0f * s;
    dl->AddText(f, is, ImVec2(ix, (a.y + b.y - isz.y) * 0.5f), active ? kText : kRedLight, icon);
    const float tx = ix + ImMax(isz.x, is) + 14.0f * s;
    const bool showSub = sub && sub[0] && (b.x - tx) > 90.0f * s;
    if (showSub) {
        TextAt(dl, ImVec2(tx, (a.y + b.y) * 0.5f - fs - 1.0f * s), kText, title, b.x - 8.0f * s);
        TextAt(dl, ImVec2(tx, (a.y + b.y) * 0.5f + 2.0f * s), active ? IM_COL32(255, 215, 218, 230) : kMuted, sub, b.x - 8.0f * s, 0.85f);
    } else {
        TextAt(dl, ImVec2(tx, (a.y + b.y - fs) * 0.5f), kText, title, b.x - 8.0f * s);
    }
    return clicked;
}

// Gros bouton d'action a 2 lignes (titre + sous-titre). kind = BTN_*.
inline bool ActionBtn(const char* id, const char* icon, const char* title, const char* sub, ImVec2 size,
                      int kind = BTN_SECONDARY, bool enabled = true) {
    const float s = S();
    if (!enabled) ImGui::BeginDisabled();
    const bool clicked = ImGui::InvisibleButton(id, size);
    const bool hover = enabled && ImGui::IsItemHovered();
    const bool held  = enabled && ImGui::IsItemActive();
    if (!enabled) ImGui::EndDisabled();
    ImU32 fill, border, text = kText;
    if (kind == BTN_PRIMARY) {
        fill = held ? IM_COL32(220, 30, 42, 255) : hover ? IM_COL32(190, 22, 34, 250) : IM_COL32(160, 16, 26, 245);
        border = kRedLight;
    } else if (kind == BTN_DANGER) {
        fill = held ? IM_COL32(150, 14, 20, 255) : hover ? IM_COL32(110, 12, 18, 250) : IM_COL32(64, 8, 12, 240);
        border = IM_COL32(255, 95, 95, 210);
        text = IM_COL32(255, 120, 120, 255);
    } else {
        fill = held ? IM_COL32(70, 16, 24, 250) : hover ? IM_COL32(46, 13, 21, 244) : IM_COL32(22, 12, 16, 230);
        border = hover ? kRedLight : IM_COL32(150, 22, 30, 200);
    }
    const float al = enabled ? 1.0f : 0.38f;
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = 11.0f * s;
    if (kind == BTN_PRIMARY && enabled)
        dl->AddRectFilled(ImVec2(a.x - 2.0f, a.y - 2.0f), ImVec2(b.x + 2.0f, b.y + 2.0f), IM_COL32(255, 20, 35, 40), rr + 2.0f);
    dl->AddRectFilled(a, b, WithAlpha(fill, al), rr);
    dl->AddRect(a, b, WithAlpha(border, al), rr, 0, 1.4f);
    const float fs = ImGui::GetFontSize();
    ImFont* f = ImGui::GetFont();
    const float is = fs * 1.2f;
    const ImVec2 isz = f->CalcTextSizeA(is, FLT_MAX, 0.0f, icon);
    const bool two = sub && sub[0];
    const float tw = ImMax(f->CalcTextSizeA(fs, FLT_MAX, 0.0f, title).x,
                           two ? f->CalcTextSizeA(fs * 0.8f, FLT_MAX, 0.0f, sub).x : 0.0f);
    const float gap = 12.0f * s;
    float x = (a.x + b.x - (isz.x + gap + tw)) * 0.5f;
    x = ImMax(x, a.x + 10.0f * s);
    dl->AddText(f, is, ImVec2(x, (a.y + b.y - isz.y) * 0.5f), WithAlpha(text, al), icon);
    const float tx = x + isz.x + gap;
    if (two) {
        TextAt(dl, ImVec2(tx, (a.y + b.y) * 0.5f - fs), WithAlpha(text, al), title, b.x - 8.0f * s);
        TextAt(dl, ImVec2(tx, (a.y + b.y) * 0.5f + 1.0f * s), WithAlpha(kind == BTN_SECONDARY ? kMuted : IM_COL32(255, 210, 212, 230), al),
               sub, b.x - 8.0f * s, 0.8f);
    } else {
        TextAt(dl, ImVec2(tx, (a.y + b.y - fs) * 0.5f), WithAlpha(text, al), title, b.x - 8.0f * s);
    }
    return clicked && enabled;
}

// ── Panneau GAUCHE : liste d'items ───────────────────────────────────
struct ListSpec {
    const char*        icon  = ICON_FA_BOX_OPEN;
    const char*        title = "";
    bool               canRemoveAll = false;
    const char* const* filterNames  = nullptr;   // nom de chaque groupe
    int                filterCount  = 0;
    const char*        pageSortName = nullptr;   // tri "page" (expiration / case)
    const char*        emptyNote    = nullptr;
    bool               showType     = false;     // colonne Material / Consumable / ...
    // Hauteur logique d'une ligne ; la page peut etre compactee sans reduire
    // la taille des textes ni les zones tactiles des autres pages.
    float              rowHeight    = 48.0f;
    // Pied : par defaut, affiche la somme des quantites. Certaines pages
    // (Inbox) preferent montrer le nombre de types d'items visibles.
    bool               footerCountItems = false;
};
struct ListActions { bool refresh = false, add = false, removeAll = false, replace = false, del = false; };

// Ordre affiche (filtre + recherche + tri), recalcule seulement si besoin.
inline void IpBuildOrder(ItemsPage& p, const std::vector<ItemRow>& rows, int rowsVer) {
    const int nv = IcnNameVersion();
    if (p.cRowsVer == rowsVer && p.cRowsN == (int)rows.size() && p.cNameVer == nv && p.cSort == p.sort &&
        p.cFilter == p.filter && strcmp(p.cSearch, p.search) == 0) return;
    p.cRowsVer = rowsVer; p.cRowsN = (int)rows.size(); p.cNameVer = nv; p.cSort = p.sort; p.cFilter = p.filter;
    snprintf(p.cSearch, sizeof(p.cSearch), "%s", p.search);
    std::vector<std::string> names(rows.size());
    p.order.clear();
    for (int i = 0; i < (int)rows.size(); i++) {
        const ItemRow& r = rows[i];
        if (p.filter >= 0 && r.group != p.filter) continue;
        names[i] = IcnItemNamePeek(r.id);
        if (p.search[0] && !IpContainsCI(r.id, p.search) && !IpContainsCI(names[i], p.search)) continue;
        p.order.push_back(i);
    }
    if (p.sort == IP_SORT_NAME) {
        std::vector<std::string> low(rows.size());
        for (int i : p.order) low[i] = IpLower(names[i].empty() ? rows[i].id : names[i]);
        std::stable_sort(p.order.begin(), p.order.end(), [&](int a, int b) { return low[a] < low[b]; });
    } else if (p.sort == IP_SORT_QTY) {
        std::stable_sort(p.order.begin(), p.order.end(), [&](int a, int b) { return rows[a].qty > rows[b].qty; });
    } else if (p.sort == IP_SORT_PAGE) {
        std::stable_sort(p.order.begin(), p.order.end(), [&](int a, int b) { return rows[a].sortKey < rows[b].sortKey; });
    }
}

// Ligne de la liste : [case] [icone] nom ..... xQte   sous-texte  >
// Deux zones tactiles cote a cote (case | reste) : aucun chevauchement.
// Retour : 1 = ligne touchee (ouvrir la fiche), 2 = case touchee.
inline int ItemListRow(const ItemRow& r, bool checked, bool focused, float h, float qW, float sW, float typeW) {
    const float s = S();
    ImGuiWindow* win = ImGui::GetCurrentWindow();
    const ImVec2 a = win->DC.CursorPos;
    const float w = ImMax(ImGui::GetContentRegionAvail().x, 60.0f * s);
    const float chkW = 46.0f * s;
    const bool cClick = ImGui::InvisibleButton("##c", ImVec2(chkW, h));
    const bool cHover = ImGui::IsItemHovered();
    ImGui::SameLine(0.0f, 0.0f);
    const bool rClick = ImGui::InvisibleButton("##r", ImVec2(w - chkW, h));
    const bool rHover = ImGui::IsItemHovered();
    const ImVec2 b(a.x + w, a.y + h);
    ImDrawList* dl = win->DrawList;
    const float rr = 10.0f * s;
    if (focused) dl->AddRectFilled(ImVec2(a.x - 2.0f, a.y - 2.0f), ImVec2(b.x + 2.0f, b.y + 2.0f), IM_COL32(255, 20, 35, 42), rr + 2.0f);
    dl->AddRectFilled(a, b, checked ? IM_COL32(88, 11, 19, 238) : (rHover || cHover) ? IM_COL32(46, 13, 21, 236) : IM_COL32(19, 9, 13, 218), rr);
    dl->AddRect(a, b, checked ? kRedLight : focused ? IM_COL32(255, 90, 95, 210) : IM_COL32(86, 16, 22, 175), rr, 0,
                (checked || focused) ? 1.6f : 1.0f);
    const float cs = 24.0f * s;
    CheckVisual(dl, ImVec2(a.x + (chkW - cs) * 0.5f + 2.0f * s, a.y + (h - cs) * 0.5f), cs, checked, false, cHover);
    const float ih = h - 12.0f * s;
    const ImVec2 ip(a.x + chkW + 2.0f * s, a.y + 6.0f * s);
    dl->AddRectFilled(ip, ImVec2(ip.x + ih, ip.y + ih), IM_COL32(8, 3, 6, 170), 8.0f * s);
    ItemIconAt(dl, r.id, ImVec2(ip.x + 2.0f * s, ip.y + 2.0f * s), ih - 4.0f * s);
    const float fs = ImGui::GetFontSize();
    const float ty = a.y + (h - fs) * 0.5f;
    const float chevW = 22.0f * s;
    const float xSub = b.x - chevW - sW;
    const float xQty = xSub - qW;
    const float xType = xQty - typeW;
    const std::string nm = IcnItemLabel(r.id);
    TextAt(dl, ImVec2(ip.x + ih + 12.0f * s, ty), kText, nm.c_str(), xType - 8.0f * s);
    if (typeW > 0.0f)
        ItemTypePillAt(dl, r.category.empty() ? "Item" : r.category,
                       ImVec2(xType + 4.0f * s, a.y + (h - 23.0f * s) * 0.5f),
                       typeW - 8.0f * s, 23.0f * s, r.categoryDisplay.empty() ? nullptr : r.categoryDisplay.c_str());
    char q[24]; snprintf(q, sizeof(q), "x%d", r.qty);
    const float qw = ImGui::CalcTextSize(q).x;
    dl->AddText(ImVec2(xQty + (qW - qw) * 0.5f, ty), kText, q);
    const std::string sb = Ellipsize(r.sub.c_str(), sW - 6.0f * s);
    const float sbw = ImGui::CalcTextSize(sb.c_str()).x;
    dl->AddText(ImVec2(xSub + (sW - sbw) * 0.5f, ty), ImGui::ColorConvertFloat4ToU32(r.subCol), sb.c_str());
    const ImVec2 cv = ImGui::CalcTextSize(ICON_FA_CHEVRON_RIGHT);
    dl->AddText(ImVec2(b.x - chevW * 0.5f - cv.x * 0.5f - 2.0f * s, a.y + (h - cv.y) * 0.5f),
                (focused || rHover) ? kRedLight : kMuted, ICON_FA_CHEVRON_RIGHT);
    if (cClick) return 2;
    if (rClick) return 1;
    return 0;
}

inline ListActions DrawItemList(ItemsPage& p, const std::vector<ItemRow>& rows, int rowsVer,
                                const ListSpec& spec, float w, float h, bool busy) {
    ListActions act;
    const float s = S();
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    IpBuildOrder(p, rows, rowsVer);

    BeginCard("##ip_left", ImVec2(w, h));

    // ── Titre + boutons a icone (Ajouter, Tout supprimer, Rafraichir) ──
    PaneTitle(spec.icon, spec.title, (int)rows.size());
    {
        const float ib = ImGui::GetFrameHeight() + 6.0f * s;
        const int nb = spec.canRemoveAll ? 3 : 2;
        const float tw = nb * ib + (nb - 1) * sp;
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - tw));
        if (IconBtn(ICON_FA_PLUS "###ip_add", BTN_PRIMARY)) act.add = true;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR(it_add_items));
        if (spec.canRemoveAll) {
            ImGui::SameLine();
            if (IconBtn(ICON_FA_TRASH_CAN "###ip_remall", BTN_DANGER, !rows.empty() && !busy)) act.removeAll = true;
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", TR(ib_remove_all));
        }
        ImGui::SameLine();
        if (IconBtn(ICON_FA_ARROWS_ROTATE "###ip_refresh")) act.refresh = true;
    }
    ImGui::Dummy(ImVec2(0.0f, 2.0f * s));

    // ── Recherche + Filtre + Tri ──
    {
        char fl[64]; snprintf(fl, sizeof(fl), ICON_FA_FILTER "  %s###ip_flt", TR(it_filter));
        char so[64]; snprintf(so, sizeof(so), ICON_FA_ARROW_DOWN_WIDE_SHORT "  %s###ip_srt", TR(it_sort));
        const float fw = ImGui::CalcTextSize(fl, ImGui::FindRenderedTextEnd(fl)).x + 30.0f * s;
        const float sw = ImGui::CalcTextSize(so, ImGui::FindRenderedTextEnd(so)).x + 30.0f * s;
        Search("###ip_search", p.search, sizeof(p.search), -(fw + sw + 2.0f * sp));
        ImGui::SameLine();
        if (Btn(fl, ImVec2(fw, 0.0f), p.filter >= 0 ? BTN_PRIMARY : BTN_SECONDARY)) ImGui::OpenPopup("##ip_fltpop");
        ImGui::SameLine();
        if (Btn(so, ImVec2(sw, 0.0f), p.sort != IP_SORT_GAME ? BTN_PRIMARY : BTN_SECONDARY)) ImGui::OpenPopup("##ip_srtpop");

        const float rowH = 36.0f * s;
        ImGui::SetNextWindowSizeConstraints(ImVec2(230.0f * s, 0.0f), ImVec2(FLT_MAX, FLT_MAX));
        if (ImGui::BeginPopup("##ip_fltpop")) {
            ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, ImVec2(0.0f, 0.5f));
            if (ImGui::Selectable(TR(it_all), p.filter < 0, ImGuiSelectableFlags_None, ImVec2(0.0f, rowH))) p.filter = -1;
            for (int g = 0; g < spec.filterCount; g++) {
                char lb[128]; snprintf(lb, sizeof(lb), "%s##f%d", spec.filterNames[g] ? spec.filterNames[g] : "?", g);
                if (ImGui::Selectable(lb, p.filter == g, ImGuiSelectableFlags_None, ImVec2(0.0f, rowH))) p.filter = g;
            }
            ImGui::PopStyleVar();
            ImGui::EndPopup();
        }
        ImGui::SetNextWindowSizeConstraints(ImVec2(230.0f * s, 0.0f), ImVec2(FLT_MAX, FLT_MAX));
        if (ImGui::BeginPopup("##ip_srtpop")) {
            ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, ImVec2(0.0f, 0.5f));
            if (ImGui::Selectable(TR(it_sort_game), p.sort == IP_SORT_GAME, ImGuiSelectableFlags_None, ImVec2(0.0f, rowH))) p.sort = IP_SORT_GAME;
            if (ImGui::Selectable(TR(it_sort_name), p.sort == IP_SORT_NAME, ImGuiSelectableFlags_None, ImVec2(0.0f, rowH))) p.sort = IP_SORT_NAME;
            if (ImGui::Selectable(TR(it_sort_qty),  p.sort == IP_SORT_QTY,  ImGuiSelectableFlags_None, ImVec2(0.0f, rowH))) p.sort = IP_SORT_QTY;
            if (spec.pageSortName &&
                ImGui::Selectable(spec.pageSortName, p.sort == IP_SORT_PAGE, ImGuiSelectableFlags_None, ImVec2(0.0f, rowH))) p.sort = IP_SORT_PAGE;
            ImGui::PopStyleVar();
            ImGui::EndPopup();
        }
    }

    // ── Barre de selection : [tout] Selecionados: N itens | Remplacer | Supprimer ──
    {
        ImGuiWindow* win = ImGui::GetCurrentWindow();
        ImDrawList* dl = win->DrawList;
        const ImVec2 p0 = win->DC.CursorPos;
        const float W = ImGui::GetContentRegionAvail().x;
        const float bh = ImGui::GetFrameHeight() + 6.0f * s;
        const float padX = 10.0f * s, padY = 7.0f * s;
        const int nT = (int)IpTargets(p).size();
        const int nChk = (int)p.checked.size();
        char rl[96]; snprintf(rl, sizeof(rl), ICON_FA_RIGHT_LEFT "  %s###ip_rep", TR(it_replace_items));
        char dlb[96]; snprintf(dlb, sizeof(dlb), ICON_FA_TRASH_CAN "  %s###ip_del", TR(it_delete_sel));
        const float rw = ImGui::CalcTextSize(rl, ImGui::FindRenderedTextEnd(rl)).x + 30.0f * s;
        const float dw = ImGui::CalcTextSize(dlb, ImGui::FindRenderedTextEnd(dlb)).x + 30.0f * s;
        char cnt[48]; snprintf(cnt, sizeof(cnt), "%d %s", nChk, TR(it_items));
        const float cs = 26.0f * s;
        const float lw = cs + 10.0f * s + ImGui::CalcTextSize(TR(it_selected)).x + 6.0f * s + ImGui::CalcTextSize(cnt).x + 14.0f * s;
        const bool oneLine = (lw + rw + dw + sp + 2.0f * padX) <= W;
        // Ecran etroit : les 2 boutons passent dessous et se partagent la largeur.
        const float rwB = oneLine ? rw : ImMax(60.0f * s, (W - 2.0f * padX - sp) * 0.5f);
        const float dwB = oneLine ? dw : rwB;
        const float barH = oneLine ? bh + 2.0f * padY : 2.0f * bh + 3.0f * padY;
        dl->AddRectFilled(p0, ImVec2(p0.x + W, p0.y + barH), IM_COL32(20, 8, 12, g_OpaqueBg ? 245 : 210), 10.0f * s);
        dl->AddRect(p0, ImVec2(p0.x + W, p0.y + barH), kBorder, 10.0f * s, 0, 1.0f);

        // tout cocher / decocher (lignes VISIBLES)
        int visChk = 0;
        for (int i : p.order) if (IpIsChecked(p, rows[i].key)) visChk++;
        const bool allOn = !p.order.empty() && visChk == (int)p.order.size();
        ImGui::SetCursorScreenPos(ImVec2(p0.x + padX, p0.y + padY + (bh - cs) * 0.5f));
        if (CheckSquare("##ip_all", allOn, !allOn && visChk > 0)) {
            if (allOn) { for (int i : p.order) IpSetChecked(p, rows[i].key, false); }
            else       { for (int i : p.order) IpSetChecked(p, rows[i].key, true);  }
        }
        const float fs = ImGui::GetFontSize();
        const float ty = p0.y + padY + (bh - fs) * 0.5f;
        float tx = p0.x + padX + cs + 10.0f * s;
        dl->AddText(ImVec2(tx, ty), kMuted, TR(it_selected));
        tx += ImGui::CalcTextSize(TR(it_selected)).x + 6.0f * s;
        dl->AddText(ImVec2(tx, ty), nChk > 0 ? kText : kMuted, cnt);

        const float by = oneLine ? p0.y + padY : p0.y + 2.0f * padY + bh;
        const float bx = oneLine ? p0.x + W - padX - rw - dw - sp : p0.x + padX;
        ImGui::SetCursorScreenPos(ImVec2(bx, by));
        if (Btn(rl, ImVec2(rwB, bh), BTN_PRIMARY, nT > 0 && !busy)) act.replace = true;
        ImGui::SameLine();
        if (Btn(dlb, ImVec2(dwB, bh), BTN_DANGER, nT > 0 && !busy)) act.del = true;
        ImGui::SetCursorScreenPos(ImVec2(p0.x, p0.y + barH));
        ImGui::Dummy(ImVec2(W, 0.0f));
    }

    // ── Liste (clipper : seules les lignes visibles coutent) ──
    const float footH = ImGui::GetFrameHeight() + 10.0f * s;
    const float listW = ImGui::GetContentRegionAvail().x;
    const float qW = ImClamp(listW * 0.15f, 54.0f * s, 90.0f * s);
    const float sW = ImClamp(listW * 0.25f, 78.0f * s, 150.0f * s);
    const float typeW = spec.showType ? ImClamp(listW * 0.18f, 76.0f * s, 118.0f * s) : 0.0f;
    const float colH = spec.showType ? 24.0f * s : 0.0f;
    if (spec.showType) {
        const ImVec2 hp = ImGui::GetCursorScreenPos();
        ImGui::Dummy(ImVec2(listW, colH));
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float hs = ImGui::GetFontSize() * 0.82f;
        const float iconW = 46.0f * s + ImClamp(spec.rowHeight, 40.0f, 56.0f) * s - 12.0f * s + 14.0f * s;
        dl->AddText(ImGui::GetFont(), hs, ImVec2(hp.x + iconW, hp.y + 3.0f * s), kMuted, "Item");
        dl->AddText(ImGui::GetFont(), hs, ImVec2(hp.x + listW - 22.0f * s - sW - qW - typeW + 4.0f * s, hp.y + 3.0f * s), kMuted, "Type");
        dl->AddText(ImGui::GetFont(), hs, ImVec2(hp.x + listW - 22.0f * s - sW - qW + 4.0f * s, hp.y + 3.0f * s), kMuted, "Qty");
        dl->AddText(ImGui::GetFont(), hs, ImVec2(hp.x + listW - 22.0f * s - sW + 4.0f * s, hp.y + 3.0f * s), kMuted, "Status");
    }
    const float listH = ImMax(ImGui::GetContentRegionAvail().y - footH - colH - ImGui::GetStyle().ItemSpacing.y, 120.0f * s);
    BeginList("##ip_rows", ImVec2(0.0f, listH));
    {
        const float rowH = ImClamp(spec.rowHeight, 40.0f, 56.0f) * s;
        ImGuiListClipper clip;
        clip.Begin((int)p.order.size());
        while (clip.Step())
            for (int n = clip.DisplayStart; n < clip.DisplayEnd; n++) {
                const ItemRow& r = rows[p.order[n]];
                ImGui::PushID(r.key);
                const int hit = ItemListRow(r, IpIsChecked(p, r.key), r.key == p.focus, rowH, qW, sW, typeW);
                if (hit == 2) IpSetChecked(p, r.key, !IpIsChecked(p, r.key));
                else if (hit == 1) {
                    p.focus = r.key;
                    if (p.panel == IP_PANEL_ADD) p.panel = IP_PANEL_DETAIL;
                }
                ImGui::PopID();
            }
        if (p.order.empty()) Note(rows.empty() ? (spec.emptyNote ? spec.emptyNote : "") : TR(bp_none));
    }
    EndList();

    // ── Pied : total (cases cochees, sinon lignes affichees) ──
    {
        char b[72];
        if (spec.footerCountItems) {
            const long long tot = !p.checked.empty() ? (long long)p.checked.size() : (long long)p.order.size();
            snprintf(b, sizeof(b), "%s : %lld %s", TR(it_total), tot, TR(it_items));
        } else {
            long long tot = 0;
            if (!p.checked.empty()) { for (const ItemRow& r : rows) if (IpIsChecked(p, r.key)) tot += r.qty; }
            else                    { for (int i : p.order) tot += rows[i].qty; }
            snprintf(b, sizeof(b), "%s x%lld", TR(it_total), tot);
        }
        Badge(b, !p.checked.empty());
        if (busy) {
            ImGui::SameLine(0.0f, 14.0f * s);
            ImGui::AlignTextToFramePadding();
            ImGui::TextColored(ColWarn(), "%s", TR(bp_processing));
        }
    }
    EndCard();
    return act;
}

// ── Panneau DROIT : fiche de l'item ──────────────────────────────────
struct DetailActions { bool setQty = false, del = false, add = false; };

// Fiche : grande icone encadree + nom + quantite + meta + description du jeu.
inline void ItemHero(const ItemRow& r, const char* metaIcon) {
    const float s = S();
    BeginBox("##ip_hero", 1);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float right = ImGui::GetContentRegionMaxAbs().x;
    const float availableW = right - p.x;
    const float big = availableW < 360.0f * s ? 72.0f * s : 96.0f * s;
    // filigrane ZUKE BR (discret, derriere le texte)
    const GLuint logo = LogoTexture();
    const float lg = 70.0f * s;
    if (logo && right - p.x > big + 300.0f * s)
        dl->AddImage((ImTextureID)(intptr_t)logo, ImVec2(right - lg, p.y), ImVec2(right, p.y + lg),
                     ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, 52));
    FramedIconAt(dl, r.id, p, big, true);
    ImGui::Dummy(ImVec2(big, big));
    ImGui::SameLine(0.0f, 10.0f * s);
    ImGui::BeginGroup();
    {
        const float maxX = right - 4.0f * s;
        ImGui::SetWindowFontScale(1.16f);
        const std::string nm = Ellipsize(IcnItemLabel(r.id).c_str(), maxX - ImGui::GetCursorScreenPos().x);
        ImGui::TextColored(ColText(), "%s", nm.c_str());
        ImGui::SetWindowFontScale(1.0f);
        char q[24]; snprintf(q, sizeof(q), "x%d", r.qty);
        Badge(q, true);
        if (!r.category.empty()) { ImGui::SameLine(); Badge(r.categoryDisplay.empty() ? r.category.c_str() : r.categoryDisplay.c_str()); }
        if (!r.sub.empty()) {
            ImGui::AlignTextToFramePadding();
            ImGui::TextColored(r.subCol, "%s  %s", metaIcon, r.sub.c_str());
        }
    }
    ImGui::EndGroup();
    const std::string desc = IcnItemDesc(r.id);
    // Certaines fiches du jeu retournent simplement le nom de l'item comme
    // "description" (ex. Gift). Ne l'affichons pas une seconde fois.
    if (!desc.empty() && IpLower(desc) != IpLower(IcnItemLabel(r.id))) {
        ImGui::Spacing();
        Note(desc.c_str());
    }
    EndBox();
}

inline DetailActions DrawItemDetail(ItemsPage& p, const std::vector<ItemRow>& rows, const char* metaIcon,
                                    int qtyLo, bool busy, const char* footNote) {
    DetailActions act;
    const float s = S();
    const ItemRow* hero = IpFind(rows, p.focus);
    if (!hero && !p.checked.empty()) hero = IpFind(rows, p.checked.front());

    if (!hero) {
        // Rien d'ouvert : invite + raccourci "Ajouter".
        ImGui::Dummy(ImVec2(0.0f, 40.0f * s));
        ImGui::SetWindowFontScale(2.4f);
        const float iw = ImGui::CalcTextSize(ICON_FA_BOX_OPEN).x;
        ImGui::SetCursorPosX(ImMax(0.0f, (ImGui::GetContentRegionMax().x - iw) * 0.5f));
        ImGui::TextColored(ImVec4(0.55f, 0.10f, 0.13f, 1.0f), "%s", ICON_FA_BOX_OPEN);
        ImGui::SetWindowFontScale(1.0f);
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, ColMuted());
        ImGui::TextWrapped("%s", TR(it_hint));
        ImGui::PopStyleColor();
        ImGui::Spacing();
        char ad[96]; snprintf(ad, sizeof(ad), ICON_FA_PLUS "  %s###ip_add2", TR(it_add_items));
        if (Btn(ad, ImVec2(-1.0f, 0.0f), BTN_PRIMARY)) act.add = true;
        if (footNote) { ImGui::Spacing(); Note(footNote); }
        return act;
    }

    // Pre-remplit la quantite quand on ouvre un autre item.
    if (p.qtyFor != hero->key) { p.qtyFor = hero->key; snprintf(p.qty, sizeof(p.qty), "%d", ImMax(hero->qty, qtyLo)); }

    ItemHero(*hero, metaIcon);
    ImGui::Spacing();

    const int nT = (int)IpTargets(p).size();
    BeginBox("##ip_actions");
    Header(ICON_FA_GEAR, TR(it_item_actions));
    if (!p.checked.empty()) {
        char b[16]; snprintf(b, sizeof(b), "%d", (int)p.checked.size());
        Label(TR(bp_checked)); ImGui::SameLine(); Badge(b, true);
    }
    Label(TR(bp_qty));
    QtyStepper("##ip_qty", p.qty, sizeof(p.qty), qtyLo, ITEM_QTY_MAX, true);
    {
        const float sp = ImGui::GetStyle().ItemSpacing.x;
        const float aw = ImGui::GetContentRegionAvail().x;
        const bool stack = aw < 410.0f * s;
        const float bw = stack ? -1.0f : (aw - sp) * 0.5f;
        char sq[96]; snprintf(sq, sizeof(sq), ICON_FA_PEN_TO_SQUARE "  %s###ip_setq", TR(it_set_qty));
        if (Btn(sq, ImVec2(bw, 0.0f), BTN_PRIMARY, nT > 0 && !busy)) act.setQty = true;
        if (!stack) ImGui::SameLine();
        char dq[96]; snprintf(dq, sizeof(dq), ICON_FA_TRASH_CAN "  %s###ip_delq", TR(bp_delete));
        if (Btn(dq, ImVec2(-1.0f, 0.0f), BTN_DANGER, nT > 0 && !busy)) act.del = true;
    }
    char uc[96]; snprintf(uc, sizeof(uc), ICON_FA_SQUARE "  %s###ip_unchk", TR(bp_uncheck_all));
    if (Btn(uc, ImVec2(-1.0f, 0.0f), BTN_SECONDARY, !p.checked.empty())) IpClearChecked(p);
    EndBox();
    if (footNote) { ImGui::Spacing(); Note(footNote); }
    return act;
}

// ── Panneau DROIT : remplacer les items selectionnes ─────────────────
typedef void (*ItemPickerFn)(const char* tag, char* outId, size_t outSz, float height, bool multi);
struct ReplaceActions { bool confirm = false, cancel = false; };

inline ReplaceActions DrawReplacePanel(ItemsPage& p, const std::vector<ItemRow>& rows, ItemPickerFn picker, bool busy) {
    ReplaceActions act;
    const float s = S();
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    const std::vector<void*> tg = IpTargets(p);

    PaneTitle(ICON_FA_RIGHT_LEFT, TR(it_replace_items), -1, 1.18f);
    Note(TR(it_replace_sub));

    // Contenu defilant ; les boutons restent visibles en bas.
    const float footH = ImGui::GetFrameHeight() + 6.0f * s + ImGui::GetStyle().ItemSpacing.y + 2.0f;
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));   // pas de 2e voile sur la carte
    ImGui::BeginChild("##ip_repscroll", ImVec2(0.0f, ImMax(ImGui::GetContentRegionAvail().y - footH, 120.0f * s)), false);
    ImGui::PopStyleColor();

    // 1) items a remplacer
    BeginBox("##ip_from");
    Header(ICON_FA_LAYER_GROUP, TR(it_from_selected), (int)tg.size());
    if (tg.empty()) Note(TR(it_nothing_sel));
    else {
        const float tw = 98.0f * s;
        const int perRow = ImMax(1, (int)((ImGui::GetContentRegionAvail().x + sp) / (tw + sp)));
        const int shown = ImMin((int)tg.size(), perRow * 2);
        for (int i = 0; i < shown; i++) {
            const ItemRow* r = IpFind(rows, tg[i]);
            if (!r) continue;
            if (i % perRow != 0) ImGui::SameLine();
            if (i == shown - 1 && (int)tg.size() > shown) {
                ImGui::Dummy(ImVec2(tw, tw + 4.0f * s));     // tuile "+N"
                const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
                ImDrawList* dl = ImGui::GetWindowDrawList();
                dl->AddRectFilled(a, b, IM_COL32(52, 9, 16, 230), 10.0f * s);
                dl->AddRect(a, b, kRedLight, 10.0f * s);
                char more[16]; snprintf(more, sizeof(more), "+%d", (int)tg.size() - shown + 1);
                const ImVec2 ms = ImGui::CalcTextSize(more);
                dl->AddText(ImVec2((a.x + b.x - ms.x) * 0.5f, (a.y + b.y - ms.y) * 0.5f), kText, more);
            } else {
                ItemTile(r->id, r->qty, tw, r->category);
            }
        }
    }
    EndBox();
    {
        ImGui::SetWindowFontScale(1.4f);
        const float iw = ImGui::CalcTextSize(ICON_FA_ANGLES_DOWN).x;
        ImGui::SetCursorPosX(ImMax(0.0f, (ImGui::GetContentRegionMax().x - iw) * 0.5f));
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kRed), "%s", ICON_FA_ANGLES_DOWN);
        ImGui::SetWindowFontScale(1.0f);
    }

    // 2) item de remplacement
    BeginBox("##ip_with");
    {
        ImGui::SetWindowFontScale(1.12f);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ColText(), "%s", TR(it_replace_with));
        ImGui::SetWindowFontScale(1.0f);
        char ch[96]; snprintf(ch, sizeof(ch), ICON_FA_MAGNIFYING_GLASS "  %s###ip_choose", TR(it_choose_item));
        const float cw = ImGui::CalcTextSize(ch, ImGui::FindRenderedTextEnd(ch)).x + 30.0f * s;
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - cw));
        if (Btn(ch, ImVec2(cw, 0.0f), p.repPick ? BTN_SECONDARY : BTN_PRIMARY)) p.repPick = !p.repPick;
    }
    if (p.repId[0]) {
        const std::string rid = p.repId;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float big = 72.0f * s;
        FramedIconAt(dl, rid, ImGui::GetCursorScreenPos(), big, true);
        ImGui::Dummy(ImVec2(big, big));
        ImGui::SameLine(0.0f, 14.0f * s);
        ImGui::BeginGroup();
        const float maxX = ImGui::GetContentRegionMaxAbs().x;
        ImGui::SetWindowFontScale(1.15f);
        const std::string nm = Ellipsize(IcnItemLabel(rid).c_str(), maxX - ImGui::GetCursorScreenPos().x);
        ImGui::TextColored(ColText(), "%s", nm.c_str());
        ImGui::SetWindowFontScale(1.0f);
        const std::string idl = Ellipsize(rid.c_str(), maxX - ImGui::GetCursorScreenPos().x - 20.0f * s);
        Badge(idl.c_str());
        const std::string desc = IcnItemDesc(rid);
        if (!desc.empty()) {
            ImGui::PushTextWrapPos(0.0f);
            ImGui::PushStyleColor(ImGuiCol_Text, ColMuted());
            ImGui::TextWrapped("%s", desc.c_str());
            ImGui::PopStyleColor();
            ImGui::PopTextWrapPos();
        }
        ImGui::EndGroup();
    } else {
        Note(TR(bp_st_choose_replace));
    }
    if (p.repPick && picker) {
        char before[64]; snprintf(before, sizeof(before), "%s", p.repId);
        picker("ip_reppick", p.repId, sizeof(p.repId), 190.0f * s, false);
        if (p.repId[0] && strcmp(before, p.repId) != 0) p.repPick = false;   // choisi -> on replie
    }
    if (!p.repKeep) {
        Label(TR(it_target_qty));
        QtyStepper("##ip_repq", p.repQty, sizeof(p.repQty), 1, ITEM_QTY_MAX, true);
    }
    EndBox();
    ImGui::Spacing();

    // 3) mode
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ColText(), "%s", TR(it_replace_mode));
    {
        const float aw = ImGui::GetContentRegionAvail().x;
        const bool side = aw >= 420.0f * s;
        const float cw = side ? (aw - sp) * 0.5f : aw;
        if (RadioCard("##ip_mall", TR(it_mode_all), TR(it_mode_all_sub), !p.repKeep, cw)) p.repKeep = false;
        if (side) ImGui::SameLine();
        if (RadioCard("##ip_mkeep", TR(it_mode_keep), TR(it_mode_keep_sub), p.repKeep, cw)) p.repKeep = true;
    }
    ImGui::Spacing();

    // 4) apercu
    BeginBox("##ip_prev");
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ColText(), ICON_FA_EYE "  %s", TR(it_preview));
    {
        // Une rangee de hauteur "big" : petites icones, >>>, grande icone, texte.
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float ic = 38.0f * s, big = 48.0f * s;
        const float fs = ImGui::GetFontSize();
        const ImVec2 c0 = ImGui::GetCursorScreenPos();
        const float midY = c0.y + big * 0.5f;
        const int n = ImMin((int)tg.size(), 5);
        float x = c0.x;
        for (int i = 0; i < n; i++) {
            const ItemRow* r = IpFind(rows, tg[i]);
            FramedIconAt(dl, r ? r->id : std::string(), ImVec2(x, midY - ic * 0.5f), ic, false);
            x += ic + 6.0f * s;
        }
        if ((int)tg.size() > n) {
            char more[16]; snprintf(more, sizeof(more), "+%d", (int)tg.size() - n);
            dl->AddText(ImVec2(x, midY - fs * 0.5f), kMuted, more);
            x += ImGui::CalcTextSize(more).x + 8.0f * s;
        }
        const ImVec2 ar = ImGui::CalcTextSize(ICON_FA_ANGLES_RIGHT);
        dl->AddText(ImVec2(x + 4.0f * s, midY - ar.y * 0.5f), kRedLight, ICON_FA_ANGLES_RIGHT);
        x += ar.x + 14.0f * s;
        FramedIconAt(dl, p.repId, ImVec2(x, c0.y), big, true);
        x += big + 12.0f * s;
        const float maxX = ImGui::GetContentRegionMaxAbs().x;
        char tl[64]; snprintf(tl, sizeof(tl), "%s %d %s", TR(it_total), (int)tg.size(), TR(it_items));
        TextAt(dl, ImVec2(x, midY - fs - 2.0f * s), kText, tl, maxX);
        std::string to = std::string(ICON_FA_ARROW_RIGHT "  ") + (p.repId[0] ? IcnItemLabel(p.repId) : std::string("-"));
        if (!p.repKeep) { char qq[24]; snprintf(qq, sizeof(qq), "  x%d", ImClamp(atoi(p.repQty), 1, ITEM_QTY_MAX)); to += qq; }
        TextAt(dl, ImVec2(x, midY + 2.0f * s), kRedLight, to.c_str(), maxX);
        ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x, big));
    }
    EndBox();
    ImGui::EndChild();

    // Boutons fixes
    {
        const float cw = ImMax(110.0f * s, (ImGui::GetContentRegionAvail().x - sp) * 0.34f);
        char cl[64]; snprintf(cl, sizeof(cl), ICON_FA_XMARK "  %s###ip_repcancel", TR(bp_del_cancel));
        if (Btn(cl, ImVec2(cw, 0.0f))) act.cancel = true;
        ImGui::SameLine();
        char ok[96]; snprintf(ok, sizeof(ok), ICON_FA_RIGHT_LEFT "  %s (%d)###ip_repok", TR(it_replace_sel), (int)tg.size());
        if (Btn(ok, ImVec2(-1.0f, 0.0f), BTN_PRIMARY, !tg.empty() && p.repId[0] != '\0' && !busy)) act.confirm = true;
    }
    return act;
}

// ── Multi-ajout : items coches dans le picker, quantite par item ─────
template <class Req>
inline void SelectedQtyList(const char* tag, std::vector<Req>& sel, std::unordered_set<std::string>& set,
                            char* qtyAll, size_t qtyAllSz, float listH, bool spacious = false) {
    const float s = S();
    ImGui::PushID(tag);
    Header(ICON_FA_LAYER_GROUP, TR(bp_multi_title), (int)sel.size());
    Label(TR(bp_qty)); ImGui::SameLine();
    Field("###qall", qtyAll, qtyAllSz, 110.0f * s, "1");
    // En mode Inbox, les deux actions ont leur propre ligne. Elles ne
    // compriment plus le champ quantite et restent tactiles sur telephone.
    if (spacious) {
        ImGui::Spacing();
        const float gap = ImGui::GetStyle().ItemSpacing.x;
        const float half = (ImGui::GetContentRegionAvail().x - gap) * 0.5f;
        if (Btn(TR(bp_set_all), ImVec2(half, 0.0f)))
            for (Req& r : sel) snprintf(r.qty, sizeof(r.qty), "%s", qtyAll[0] ? qtyAll : "1");
        ImGui::SameLine(0.0f, gap);
        if (Btn(TR(bp_uncheck_all), ImVec2(-1.0f, 0.0f))) { sel.clear(); set.clear(); }
    } else {
        ImGui::SameLine();
        if (Btn(TR(bp_set_all)))
            for (Req& r : sel) snprintf(r.qty, sizeof(r.qty), "%s", qtyAll[0] ? qtyAll : "1");
        ImGui::SameLine();
        if (Btn(TR(bp_uncheck_all))) { sel.clear(); set.clear(); }
    }
    int drop = -1;
    BeginList("##sel", ImVec2(0.0f, listH));
    {
        const float ih = 32.0f * s;
        ImGuiListClipper clip;
        clip.Begin((int)sel.size());
        while (clip.Step())
            for (int k = clip.DisplayStart; k < clip.DisplayEnd; k++) {
                Req& r = sel[k];
                ImGui::PushID(r.id.c_str());
                ItemIconAt(ImGui::GetWindowDrawList(), r.id, ImGui::GetCursorScreenPos(), ih);
                ImGui::Dummy(ImVec2(ih, ih));
                ImGui::SameLine();
                const float qtyW = spacious ? ImClamp(ImGui::GetContentRegionAvail().x * 0.24f, 66.0f * s, 100.0f * s) : 110.0f * s;
                const float rw = qtyW + ImGui::GetFrameHeight() + 6.0f * s + 2.0f * ImGui::GetStyle().ItemSpacing.x;
                const std::string nm = Ellipsize(IcnItemLabel(r.id).c_str(), ImGui::GetContentRegionAvail().x - rw);
                ImGui::AlignTextToFramePadding();
                ImGui::TextUnformatted(nm.c_str());
                ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - rw + ImGui::GetStyle().ItemSpacing.x));
                Field("###q", r.qty, sizeof(r.qty), qtyW, "1");
                ImGui::SameLine();
                if (IconBtn(ICON_FA_XMARK "###drop", BTN_DANGER)) drop = k;
                ImGui::PopID();
            }
    }
    EndList();
    if (drop >= 0 && drop < (int)sel.size()) {
        set.erase(sel[drop].id);
        sel.erase(sel.begin() + drop);
    }
    ImGui::PopID();
}

} // namespace ZukeBR
