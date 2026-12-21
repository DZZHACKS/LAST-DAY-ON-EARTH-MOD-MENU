#pragma once
// =====================================================================
//  ZukeBRCredits.h — page "Credits" du Game Manager (DZZHACKS).
//
//  Aucun scan du jeu :
//    gauche : banniere DMZ (PNG embarque, ZukeBRTextures.h), "CREATED BY",
//             DZZHACKS, carte "abonnes YouTube" (compteur en ligne) + Like /
//             Commenter / S'abonner / Partager ;
//    droite : About · Liens (YouTube, Discord, Telegram, Modsfire) ·
//             Soutien · Version.
//
//  Application.OpenURL est un appel Unity : le rendu ne fait que poser la
//  demande, CreditsGameTick (thread du jeu, new_GameManagerUpdate) l'execute.
//  A inclure apres Toast.h / Keyboard.h / ZukeBRItems.h, avant ZukeBRMenu.h.
// =====================================================================

#include "../DMZCoreAPI.h"
#include <atomic>
#include <mutex>
#include <string_view>

// Liens de DZZHACKS : UN seul endroit a changer.
static const char* const kCreditsAuthor   = "DZZHACKS";
static const char* const kCreditsChannel  = dmz_core_social_url(0);
static const char* const kCreditsDiscord  = dmz_core_social_url(2);
static const char* const kCreditsTelegram = dmz_core_social_url(1);
static const char* const kCreditsModsfire = "https://modsfire.com/authors/dzzhacks";
static const char* const kCreditsVersion  = "1.0.0";
static const char* const kZukeBRSupport   = "https://t.me/+aiel8kpuGtVjMWU5";
static const char* const kZukeBRKoFi      = "https://ko-fi.com/dmzstore";

// ── File d'ouverture d'URL (rendu -> thread du jeu) ──────────────────
static std::mutex        g_crUrlMtx;
static std::string       g_crUrlPend;
static std::atomic<bool> g_crUrlHas{ false };

static void CreditsRequestURL(const std::string& url) {
    std::lock_guard<std::mutex> lk(g_crUrlMtx);
    g_crUrlPend = url;
    g_crUrlHas = true;
}

// ── Compteur d'abonnes YouTube (thread du jeu) ───────────────────────
//  La page publique de la chaine est telechargee par UnityWebRequest (le
//  reseau du jeu, aucune cle d'API), puis "1.23K subscribers" est extrait du
//  JSON de la page (?hl=en : texte anglais quelle que soit la langue). Si
//  YouTube change sa page ou exige un consentement : compteur "--" et la
//  carte ouvre quand meme la chaine. La requete est gardee en vie par un
//  GC handle (seul le natif la reference entre deux frames).
enum { YT_IDLE = 0, YT_RUN, YT_OK, YT_FAIL };
static std::atomic<int>  g_ytState{ YT_IDLE };
static std::atomic<bool> g_ytWant{ false };
static std::mutex        g_ytMtx;
static std::string       g_ytCount;           // ex. "1.23K"
static void*             g_ytReq = nullptr;
static uint32_t          g_ytGc = 0;
static long long         g_ytT0 = 0, g_ytOkAt = 0;
static int               g_ytPoll = 0;

static void* CrStr(const char* s) { return (void*)Il2CppString::Create(s); }

static void CrYtEnd(int state) {
    if (g_ytReq) {
        bool ok = false;
        Il2CppInvokeSafeRet(g_ytReq, "Dispose", 0, nullptr, &ok);
        g_ytReq = nullptr;
    }
    if (g_ytGc) { Il2CppGcHandleFree(g_ytGc); g_ytGc = 0; }
    g_ytState = state;
}

// Toutes les occurrences de '"<x> subscribers"' : garde la plus courte
// contenant un chiffre ("1.23K" plutot que "1.23 thousand").
static std::string CrParseSubs(const char* d, size_t n) {
    const std::string_view h(d, n);
    static const char* const keys[] = { " subscribers\"", " subscriber\"" };
    std::string best;
    for (const char* k : keys) {
        size_t pos = 0;
        int guard = 0;
        while ((pos = h.find(k, pos)) != std::string_view::npos && guard++ < 40) {
            const size_t q = h.rfind('"', pos);
            if (q != std::string_view::npos && pos > q + 1 && pos - q <= 24) {
                const std::string v(h.substr(q + 1, pos - q - 1));
                bool digit = false, clean = true;
                for (char c : v) {
                    if (c >= '0' && c <= '9') digit = true;
                    if (c == '\\' || c == '{' || c == ':' || c == '<') clean = false;
                }
                if (digit && clean && (best.empty() || v.size() < best.size())) best = v;
            }
            pos++;
        }
        if (!best.empty()) break;
    }
    return best;
}

static void CrYtStart() {
    static void* miGet = nullptr;
    static bool tried = false;
    if (!tried) {   // Get(string) et pas Get(Uri) : surcharge choisie par type
        tried = true;
        char* args[1] = { (char*)"System.String" };
        miGet = Il2CppGetMethodTyped("UnityEngine.UnityWebRequestModule.dll", "UnityEngine.Networking",
                                     "UnityWebRequest", "Get", args, 1);
    }
    if (!miGet) { g_ytState = YT_FAIL; return; }
    const std::string url = std::string(kCreditsChannel) + "?hl=en&gl=US";
    void* p1[1] = { CrStr(url.c_str()) };
    bool ok = false;
    void* req = Il2CppInvokeSafeMi(nullptr, miGet, p1, &ok);
    if (!ok || !req) { g_ytState = YT_FAIL; return; }
    g_ytReq = req;
    g_ytGc = Il2CppGcHandleNew(req, false);
    static const char* const hdr[][2] = {
        { "User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/124.0 Safari/537.36" },
        { "Accept-Language", "en-US,en;q=0.9" },
        { "Cookie", "CONSENT=YES+1; SOCS=CAI" },   // evite la page de consentement (UE)
    };
    for (const auto& hd : hdr) {
        void* p2[2] = { CrStr(hd[0]), CrStr(hd[1]) };
        bool hok = false;
        Il2CppInvokeSafeRet(req, "SetRequestHeader", 2, p2, &hok);   // en-tete refuse : on continue
    }
    Il2CppInvokeSafeIntArg(req, "set_timeout", 15);
    bool sok = false;
    Il2CppInvokeSafeRet(req, "SendWebRequest", 0, nullptr, &sok);
    if (!sok) { CrYtEnd(YT_FAIL); return; }
    g_ytT0 = CamNowMs();
    g_ytPoll = 0;
    g_ytState = YT_RUN;
}

static void CrYtPoll() {
    if ((++g_ytPoll % 6) != 0) return;                // toutes les 6 frames suffit
    bool ok = false;
    void* done = Il2CppInvokeSafeRet(g_ytReq, "get_isDone", 0, nullptr, &ok);
    if (!ok || !done) { CrYtEnd(YT_FAIL); return; }
    if (!*(bool*)((char*)done + 0x10)) {               // bool boxe
        if (CamNowMs() - g_ytT0 > 20000) {
            bool a = false;
            Il2CppInvokeSafeRet(g_ytReq, "Abort", 0, nullptr, &a);
            CrYtEnd(YT_FAIL);
        }
        return;
    }
    void* rc = Il2CppInvokeSafeRet(g_ytReq, "get_responseCode", 0, nullptr, &ok);
    const long long code = (ok && rc) ? *(long long*)((char*)rc + 0x10) : 0;
    std::string count;
    if (code == 200) {
        void* dh = Il2CppInvokeSafeRet(g_ytReq, "get_downloadHandler", 0, nullptr, &ok);
        void* arr = (ok && dh) ? Il2CppInvokeSafeRet(dh, "get_data", 0, nullptr, &ok) : nullptr;
        if (ok && arr && (uintptr_t)arr > 0x10000) {
            const int n = *(int*)((char*)arr + 0x18);   // byte[] : longueur @0x18, octets @0x20
            if (n > 0 && n < 16 * 1024 * 1024) count = CrParseSubs((const char*)arr + 0x20, (size_t)n);
        }
    }
    if (!count.empty()) {
        { std::lock_guard<std::mutex> lk(g_ytMtx); g_ytCount = count; }
        g_ytOkAt = CamNowMs();
        CrYtEnd(YT_OK);
    } else {
        CrYtEnd(YT_FAIL);
    }
}

// Thread du jeu, chaque frame : no-op tant que rien n'est demande.
void CreditsGameTick() {
    if (g_crUrlHas.load()) {
        std::string u;
        {
            std::lock_guard<std::mutex> lk(g_crUrlMtx);
            u.swap(g_crUrlPend);
            g_crUrlHas = false;
        }
        if (!u.empty()) OpenURL(u.c_str());
    }
    if (g_ytState.load() == YT_RUN) CrYtPoll();
    else if (g_ytWant.exchange(false)) CrYtStart();
}

namespace ZukeBR {

// "https://www.youtube.com/@X" -> "youtube.com/@X" (sous-titres, toasts).
inline std::string CrShortUrl(const char* url) {
    std::string u = url ? url : "";
    if (u.compare(0, 8, "https://") == 0) u.erase(0, 8);
    else if (u.compare(0, 7, "http://") == 0) u.erase(0, 7);
    if (u.compare(0, 4, "www.") == 0) u.erase(0, 4);
    return u;
}

// title : titre du toast (nullptr = "Ouverture de YouTube...").
inline void CrOpen(const std::string& url, const char* title = nullptr) {
    CreditsRequestURL(url);
    ShowToastInfo(title ? title : TR(cr_opening), CrShortUrl(url.c_str()).c_str());
}

// Logo YouTube dessine (la police n'a pas les icones "brands").
// inverse : pastille blanche + triangle rouge (sur fond rouge).
inline void CrYouTubeMark(ImDrawList* dl, ImVec2 c, float h, bool inverse) {
    const float w = h * 1.42f;
    dl->AddRectFilled(ImVec2(c.x - w * 0.5f, c.y - h * 0.5f), ImVec2(c.x + w * 0.5f, c.y + h * 0.5f),
                      inverse ? IM_COL32(255, 255, 255, 255) : IM_COL32(255, 0, 0, 255), h * 0.28f);
    const float t = h * 0.42f;
    dl->AddTriangleFilled(ImVec2(c.x - t * 0.42f, c.y - t * 0.55f), ImVec2(c.x - t * 0.42f, c.y + t * 0.55f),
                          ImVec2(c.x + t * 0.62f, c.y), inverse ? IM_COL32(230, 20, 30, 255) : IM_COL32(255, 255, 255, 255));
}

// Texte centre sur la largeur dispo (item ImGui = Dummy). lines : filets de part
// et d'autre ("—— CREATED BY ——"). glow : halo rouge.
inline void CrCenterText(const char* t, ImU32 col, float scale, bool lines = false, bool glow = false) {
    const float s = S();
    ImFont* f = ImGui::GetFont();
    const float fs = ImGui::GetFontSize() * scale;
    const float w = ImGui::GetContentRegionAvail().x;
    const std::string e = Ellipsize(t, w, scale);
    const ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.0f, e.c_str());
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(w, ts.y));
    const ImVec2 at(p.x + (w - ts.x) * 0.5f, p.y);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (lines) {
        const float y = p.y + ts.y * 0.5f, g = 12.0f * s, len = ImMin(90.0f * s, (w - ts.x) * 0.5f - g);
        if (len > 4.0f) {
            dl->AddLine(ImVec2(at.x - g - len, y), ImVec2(at.x - g, y), kBorder, 1.0f);
            dl->AddLine(ImVec2(at.x + ts.x + g, y), ImVec2(at.x + ts.x + g + len, y), kBorder, 1.0f);
        }
    }
    if (glow) {
        const float r = 2.5f * s;
        for (int i = 0; i < 8; i++) {
            const float an = (float)i * 0.785398f;
            dl->AddText(f, fs, ImVec2(at.x + cosf(an) * r, at.y + sinf(an) * r), IM_COL32(255, 20, 35, 46), e.c_str());
        }
    }
    dl->AddText(f, fs, at, col, e.c_str());
}

// Banniere : logo DMZ (1000 x 390) centre sur fond noir, cadre rouge.
inline void CrBanner(float w) {
    const float s = S();
    const float ratio = 390.0f / 1000.0f;
    const float h = ImMin(w * ratio, 240.0f * s);
    const ImVec2 a = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(w, h));
    const ImVec2 b(a.x + w, a.y + h);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = 12.0f * s;
    dl->AddRectFilled(ImVec2(a.x - 3.0f, a.y - 3.0f), ImVec2(b.x + 3.0f, b.y + 3.0f), IM_COL32(255, 20, 35, 40), rr + 3.0f);
    dl->AddRectFilled(a, b, IM_COL32(0, 0, 0, 255), rr);
    const GLuint tex = DmzLogoTexture();
    if (tex) {
        float iw = w, ih = w * ratio;
        if (ih > h) { ih = h; iw = h / ratio; }
        const ImVec2 ia(a.x + (w - iw) * 0.5f, a.y + (h - ih) * 0.5f);
        dl->AddImageRounded(AsImTex(tex), ia, ImVec2(ia.x + iw, ia.y + ih), ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f),
                            IM_COL32_WHITE, rr);
    } else {
        // PNG absent / non decode : le nom a la place, la page reste propre.
        ImFont* f = ImGui::GetFont();
        const float fs = ImGui::GetFontSize() * 2.6f;
        const ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.0f, "DMZ");
        dl->AddText(f, fs, ImVec2((a.x + b.x - ts.x) * 0.5f, (a.y + b.y - ts.y) * 0.5f), kRedLight, "DMZ");
    }
    dl->AddRect(a, b, kRedLight, rr, 0, 1.4f);
}

// Logos des liens, dessines (la police n'a pas les icones "brands").
enum { CR_YT = 0, CR_DISCORD, CR_TELEGRAM, CR_MODSFIRE, CR_KOFI };
inline float CrMarkWidth(int brand, float h) { return brand == CR_YT ? h * 1.42f : h; }
inline void CrBrandMark(ImDrawList* dl, ImVec2 c, float h, int brand) {
    const ImU32 white = IM_COL32(255, 255, 255, 255);
    const float u = h;
    switch (brand) {
        case CR_DISCORD: {   // pastille "blurple" + manette / visage blanc
            const ImU32 blurple = IM_COL32(88, 101, 242, 255);
            dl->AddRectFilled(ImVec2(c.x - u * 0.5f, c.y - u * 0.5f), ImVec2(c.x + u * 0.5f, c.y + u * 0.5f), blurple, u * 0.26f);
            dl->AddRectFilled(ImVec2(c.x - u * 0.30f, c.y - u * 0.17f), ImVec2(c.x + u * 0.30f, c.y + u * 0.17f), white, u * 0.15f);
            dl->AddCircleFilled(ImVec2(c.x - u * 0.22f, c.y - u * 0.13f), u * 0.08f, white, 12);
            dl->AddCircleFilled(ImVec2(c.x + u * 0.22f, c.y - u * 0.13f), u * 0.08f, white, 12);
            dl->AddCircleFilled(ImVec2(c.x - u * 0.25f, c.y + u * 0.15f), u * 0.07f, white, 12);
            dl->AddCircleFilled(ImVec2(c.x + u * 0.25f, c.y + u * 0.15f), u * 0.07f, white, 12);
            dl->AddCircleFilled(ImVec2(c.x - u * 0.11f, c.y + u * 0.01f), u * 0.055f, blurple, 12);
            dl->AddCircleFilled(ImVec2(c.x + u * 0.11f, c.y + u * 0.01f), u * 0.055f, blurple, 12);
            break;
        }
        case CR_TELEGRAM: {  // rond bleu + avion en papier
            const float r = u * 0.5f;
            dl->AddCircleFilled(c, r, IM_COL32(36, 161, 222, 255), 24);
            dl->AddTriangleFilled(ImVec2(c.x - r * 0.52f, c.y + r * 0.02f), ImVec2(c.x + r * 0.48f, c.y - r * 0.42f),
                                  ImVec2(c.x + r * 0.24f, c.y + r * 0.46f), white);
            dl->AddTriangleFilled(ImVec2(c.x + r * 0.48f, c.y - r * 0.42f), ImVec2(c.x - r * 0.06f, c.y + r * 0.16f),
                                  ImVec2(c.x + r * 0.02f, c.y + r * 0.40f), IM_COL32(200, 226, 242, 255));
            break;
        }
        case CR_KOFI: {  // petit pictogramme tasse Ko-fi
            dl->AddRectFilled(ImVec2(c.x - u * 0.50f, c.y - u * 0.50f), ImVec2(c.x + u * 0.50f, c.y + u * 0.50f),
                              IM_COL32(28, 166, 230, 255), u * 0.22f);
            dl->AddRectFilled(ImVec2(c.x - u * 0.32f, c.y - u * 0.18f), ImVec2(c.x + u * 0.22f, c.y + u * 0.22f), white, u * 0.06f);
            dl->AddCircle(ImVec2(c.x + u * 0.26f, c.y), u * 0.16f, white, 0, 2.5f);
            break;
        }
        case CR_MODSFIRE: {  // carre orange + flamme
            dl->AddRectFilled(ImVec2(c.x - u * 0.5f, c.y - u * 0.5f), ImVec2(c.x + u * 0.5f, c.y + u * 0.5f),
                              IM_COL32(255, 96, 18, 255), u * 0.26f);
            ImFont* f = ImGui::GetFont();
            const float is = u * 0.66f;
            const ImVec2 isz = f->CalcTextSizeA(is, FLT_MAX, 0.0f, ICON_FA_FIRE);
            dl->AddText(f, is, ImVec2(c.x - isz.x * 0.5f, c.y - isz.y * 0.5f), white, ICON_FA_FIRE);
            break;
        }
        default: CrYouTubeMark(dl, c, h, false); break;
    }
}

// Carte "abonnes YouTube" (a la place du bouton "Visit my YouTube Channel") :
// logo + nombre d'abonnes + libelle. Toucher = ouvrir la chaine (et relancer
// le compteur s'il a echoue).
inline bool CrSubsCard(const char* id, ImVec2 size) {
    const float s = S();
    const bool clicked = ImGui::InvisibleButton(id, size);
    const bool hover = ImGui::IsItemHovered();
    const bool held  = ImGui::IsItemActive();
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = 12.0f * s;
    dl->AddRectFilled(ImVec2(a.x - 3.0f, a.y - 3.0f), ImVec2(b.x + 3.0f, b.y + 3.0f), IM_COL32(255, 20, 35, hover ? 70 : 42), rr + 3.0f);
    dl->AddRectFilled(a, b, held ? IM_COL32(220, 30, 42, 255) : hover ? IM_COL32(195, 22, 34, 252) : IM_COL32(165, 16, 26, 248), rr);
    dl->AddRect(a, b, kRedLight, rr, 0, 1.5f);
    dl->AddLine(ImVec2(a.x + rr, a.y + 2.0f), ImVec2(b.x - rr, a.y + 2.0f), IM_COL32(255, 130, 135, 110), 1.0f);

    std::string cnt;
    { std::lock_guard<std::mutex> lk(g_ytMtx); cnt = g_ytCount; }
    const int st = g_ytState.load();
    char dots[8] = ".";
    const char* big = cnt.c_str();
    const char* label = TR(cr_subs);
    if (cnt.empty()) {
        if (st == YT_FAIL) { big = "--"; label = TR(cr_subs_fail); }
        else {
            const int n = 1 + ((int)(ImGui::GetTime() * 3.0) % 3);
            snprintf(dots, sizeof(dots), "%.*s", n, "...");
            big = dots;
            label = TR(cr_subs_loading);
        }
    }

    ImFont* f = ImGui::GetFont();
    const float fs = ImGui::GetFontSize();
    const float my = (a.y + b.y) * 0.5f;
    const float lh = fs * 1.4f, lw = lh * 1.42f;
    const float arrowW = f->CalcTextSizeA(fs, FLT_MAX, 0.0f, ICON_FA_ARROW_UP_RIGHT_FROM_SQUARE).x;
    const float maxX = b.x - arrowW - 26.0f * s;
    const float x = a.x + 18.0f * s;
    CrYouTubeMark(dl, ImVec2(x + lw * 0.5f, my), lh, true);
    const float bs = fs * 1.9f;
    const ImVec2 bsz = f->CalcTextSizeA(bs, FLT_MAX, 0.0f, big);
    const float cx = x + lw + 16.0f * s;
    for (int i = 0; i < 6; i++) {   // halo discret sous le nombre
        const float an = (float)i * 1.0472f;
        dl->AddText(f, bs, ImVec2(cx + cosf(an) * 1.5f * s, my - bsz.y * 0.5f + sinf(an) * 1.5f * s), IM_COL32(90, 0, 8, 90), big);
    }
    dl->AddText(f, bs, ImVec2(cx, my - bsz.y * 0.5f), kText, big);
    const float tx = cx + bsz.x + 14.0f * s;
    if (tx < maxX - 20.0f * s) {
        TextAt(dl, ImVec2(tx, my - fs * 0.95f), kText, label, maxX, 0.95f);
        TextAt(dl, ImVec2(tx, my + 2.0f * s), IM_COL32(255, 215, 218, 235), CrShortUrl(kCreditsChannel).c_str(), maxX, 0.78f);
    }
    dl->AddText(f, fs, ImVec2(b.x - arrowW - 16.0f * s, my - fs * 0.5f), kText, ICON_FA_ARROW_UP_RIGHT_FROM_SQUARE);
    return clicked;
}

// Tuile carree : icone en haut, libelle en dessous (Like / Commenter...).
inline bool CrTile(const char* id, const char* icon, const char* label, ImVec2 size, bool accent) {
    const float s = S();
    const bool clicked = ImGui::InvisibleButton(id, size);
    const bool hover = ImGui::IsItemHovered();
    const bool held  = ImGui::IsItemActive();
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = 11.0f * s;
    ImU32 fill = held ? IM_COL32(70, 16, 24, 250) : hover ? IM_COL32(46, 13, 21, 244) : IM_COL32(22, 12, 16, 232);
    if (accent) fill = held ? IM_COL32(220, 30, 42, 255) : hover ? IM_COL32(190, 22, 34, 250) : IM_COL32(150, 16, 26, 245);
    dl->AddRectFilled(a, b, fill, rr);
    dl->AddRect(a, b, (hover || accent) ? kRedLight : IM_COL32(150, 22, 30, 200), rr, 0, 1.3f);
    ImFont* f = ImGui::GetFont();
    const float fs = ImGui::GetFontSize();
    const float is = fs * 1.35f;
    const ImVec2 isz = f->CalcTextSizeA(is, FLT_MAX, 0.0f, icon);
    const float total = isz.y + 6.0f * s + fs * 0.9f;
    const float y0 = (a.y + b.y - total) * 0.5f;
    dl->AddText(f, is, ImVec2((a.x + b.x - isz.x) * 0.5f, y0), accent ? kText : kRedLight, icon);
    const std::string e = Ellipsize(label, (b.x - a.x) - 12.0f * s, 0.9f);
    const float lw = f->CalcTextSizeA(fs * 0.9f, FLT_MAX, 0.0f, e.c_str()).x;
    dl->AddText(f, fs * 0.9f, ImVec2((a.x + b.x - lw) * 0.5f, y0 + isz.y + 6.0f * s), kText, e.c_str());
    return clicked;
}

// Ligne cle -> valeur (bloc Version) : cle grise a gauche, valeur a droite.
inline void CrKV(const char* k, const char* v, ImU32 vcol) {
    const float s = S();
    const float w = ImGui::GetContentRegionAvail().x;
    const float h = ImGui::GetTextLineHeight();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(w, h + 8.0f * s));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float kw = ImGui::CalcTextSize(k).x;
    dl->AddText(ImVec2(p.x, p.y + 4.0f * s), kMuted, k);
    const std::string e = Ellipsize(v, w - kw - 16.0f * s);
    const float vw = ImGui::CalcTextSize(e.c_str()).x;
    dl->AddText(ImVec2(p.x + w - vw, p.y + 4.0f * s), vcol, e.c_str());
    dl->AddLine(ImVec2(p.x, p.y + h + 7.5f * s), ImVec2(p.x + w, p.y + h + 7.5f * s), kLineSoft, 1.0f);
}

// Ligne de lien cliquable : logo (YouTube, Discord...) + titre + adresse + "ouvrir".
inline bool CrLinkRow(const char* id, int brand, const char* title, const char* sub) {
    const float s = S();
    const float w = ImGui::GetContentRegionAvail().x;
    const float h = 58.0f * s;
    const bool clicked = ImGui::InvisibleButton(id, ImVec2(w, h));
    const bool hover = ImGui::IsItemHovered();
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = 10.0f * s;
    dl->AddRectFilled(a, b, hover ? IM_COL32(46, 13, 21, 244) : IM_COL32(22, 12, 16, 232), rr);
    dl->AddRect(a, b, hover ? kRedLight : IM_COL32(120, 20, 28, 210), rr, 0, 1.0f);
    ImFont* f = ImGui::GetFont();
    const float fs = ImGui::GetFontSize();
    const float my = (a.y + b.y) * 0.5f;
    const float lh = brand == CR_YT ? fs * 1.1f : fs * 1.45f;
    const float lw = fmaxf(CrMarkWidth(brand, lh), fs * 1.56f);   // colonne de logos alignee
    CrBrandMark(dl, ImVec2(a.x + 14.0f * s + lw * 0.5f, my), lh, brand);
    const float arrowW = f->CalcTextSizeA(fs, FLT_MAX, 0.0f, ICON_FA_ARROW_UP_RIGHT_FROM_SQUARE).x;
    const float tx = a.x + 14.0f * s + lw + 12.0f * s;
    const float maxX = b.x - arrowW - 22.0f * s;
    TextAt(dl, ImVec2(tx, my - fs), kText, title, maxX);
    TextAt(dl, ImVec2(tx, my + 1.0f * s), kMuted, sub, maxX, 0.8f);
    dl->AddText(f, fs, ImVec2(b.x - arrowW - 12.0f * s, my - fs * 0.5f), hover ? kText : kRedLight, ICON_FA_ARROW_UP_RIGHT_FROM_SQUARE);
    return clicked;
}

// ── Panneau gauche : banniere, createur, YouTube, actions ────────────
inline void CrMainPanel() {
    const float s = S();
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    const std::string shortUrl = CrShortUrl(kCreditsChannel);
    BeginBox("##cr_main", 1, 14.0f);
    CrBanner(ImGui::GetContentRegionAvail().x);
    ImGui::Dummy(ImVec2(0.0f, 10.0f * s));
    CrCenterText(TR(cr_created_by), kMuted, 0.85f, true);
    ImGui::Dummy(ImVec2(0.0f, 2.0f * s));
    CrCenterText(kCreditsAuthor, kRed, 2.4f, false, true);
    ImGui::Dummy(ImVec2(0.0f, 2.0f * s));
    CrCenterText(TR(cr_tags), kRedLight, 0.8f);
    ImGui::Dummy(ImVec2(0.0f, 14.0f * s));

    // Compteur d'abonnes : 1re demande a l'ouverture de la page, puis
    // rafraichi toutes les 10 min tant que la page est affichee.
    const int yst = g_ytState.load();
    if (yst == YT_IDLE || (yst == YT_OK && CamNowMs() - g_ytOkAt > 10LL * 60 * 1000)) g_ytWant = true;

    const float w = ImGui::GetContentRegionAvail().x;
    if (CrSubsCard("##cr_yt", ImVec2(w, 70.0f * s))) {
        if (g_ytState.load() == YT_FAIL) g_ytState = YT_IDLE;   // nouvel essai
        CrOpen(kCreditsChannel);
    }
    ImGui::Dummy(ImVec2(0.0f, 6.0f * s));

    // Like / Commenter / S'abonner / Partager : 4 colonnes, 2 x 2 si etroit.
    const int cols = (w >= 4.0f * 104.0f * s + 3.0f * sp) ? 4 : 2;
    const float tw = floorf((w - (float)(cols - 1) * sp) / (float)cols);
    const ImVec2 ts(tw, 76.0f * s);
    const std::string videos = std::string(kCreditsChannel) + "/videos";
    const std::string sub    = std::string(kCreditsChannel) + "?sub_confirmation=1";
    if (CrTile("##cr_like", ICON_FA_THUMBS_UP, TR(cr_like), ts, false)) CrOpen(videos);
    ImGui::SameLine(0.0f, sp);
    if (CrTile("##cr_comment", ICON_FA_COMMENT_DOTS, TR(cr_comment), ts, false)) CrOpen(videos);
    if (cols == 4) ImGui::SameLine(0.0f, sp);
    if (CrTile("##cr_subscribe", ICON_FA_BELL, TR(cr_subscribe), ts, true)) CrOpen(sub);
    ImGui::SameLine(0.0f, sp);
    if (CrTile("##cr_share", ICON_FA_SHARE_NODES, TR(cr_share), ts, false)) {
        ClipboardSet(kCreditsChannel);
        ShowToastInfo(TR(cr_copied), shortUrl.c_str());
    }
    EndBox();
}

// ── Panneau droit : About · Liens · Soutien · Version ────────────────
inline void CrSidePanel() {
    const float s = S();
    char buf[160];

    // About : avatar rond (centre du logo DMZ) + nom + role + texte.
    BeginBox("##cr_about");
    SectionTitle(ICON_FA_CIRCLE_INFO, TR(cr_about));
    {
        const float av = 56.0f * s;
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::Dummy(ImVec2(av, av));
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 c(p.x + av * 0.5f, p.y + av * 0.5f);
        dl->AddCircleFilled(c, av * 0.5f + 3.0f, IM_COL32(255, 20, 35, 50), 32);
        dl->AddCircleFilled(c, av * 0.5f, IM_COL32(0, 0, 0, 255), 32);
        const GLuint tex = DmzLogoTexture();
        // carre central du PNG 1000 x 390 : u de 0.305 a 0.695
        if (tex) dl->AddImageRounded(AsImTex(tex), p, ImVec2(p.x + av, p.y + av), ImVec2(0.305f, 0.0f), ImVec2(0.695f, 1.0f),
                                     IM_COL32_WHITE, av * 0.5f);
        dl->AddCircle(c, av * 0.5f, kRedLight, 32, 1.4f);
        ImGui::SameLine(0.0f, 12.0f * s);
        ImGui::BeginGroup();
        ImGui::Dummy(ImVec2(0.0f, 4.0f * s));
        ImGui::SetWindowFontScale(1.3f);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kRed), "%s", kCreditsAuthor);
        ImGui::SetWindowFontScale(1.0f);
        ImGui::TextColored(ColMuted(), "%s", TR(cr_about_role));
        ImGui::EndGroup();
    }
    ImGui::Dummy(ImVec2(0.0f, 4.0f * s));
    ImGui::PushStyleColor(ImGuiCol_Text, ColText());
    ImGui::TextWrapped("%s", TR(cr_about_txt));
    ImGui::PopStyleColor();
    EndBox();
    ImGui::Dummy(ImVec2(0.0f, 4.0f * s));

    // Liens
    BeginBox("##cr_links");
    SectionTitle(ICON_FA_LINK, TR(cr_links));
    {
        struct CrLink { const char* id; int brand; const char* name; const char* url; };
        static const CrLink links[] = {
            { "##cr_link_yt", CR_YT,       "YouTube",  kCreditsChannel  },
            { "##cr_link_dc", CR_DISCORD,  "Discord",  kCreditsDiscord  },
            { "##cr_link_tg", CR_TELEGRAM, "Telegram", kCreditsTelegram },
            { "##cr_link_mf", CR_MODSFIRE, "Modsfire", kCreditsModsfire },
            { "##cr_link_kofi", CR_KOFI, "Ko-fi",   kZukeBRKoFi     },
        };
        for (const CrLink& l : links) {
            snprintf(buf, sizeof(buf), "%s - %s", l.brand == CR_KOFI ? "ZUKE BR" : kCreditsAuthor, l.name);
            if (CrLinkRow(l.id, l.brand, buf, CrShortUrl(l.url).c_str()))
                CrOpen(l.url, l.brand == CR_YT ? nullptr : TR(cr_opening_link));
        }
    }
    EndBox();
    ImGui::Dummy(ImVec2(0.0f, 4.0f * s));

    // Soutien
    BeginBox("##cr_support");
    SectionTitle(ICON_FA_HEART, TR(cr_support));
    Note(TR(cr_support_txt));
    ImGui::Dummy(ImVec2(0.0f, 2.0f * s));
    snprintf(buf, sizeof(buf), "%s  %s ZUKE BR###cr_sub2", ICON_FA_HEART, TR(cr_like));
    if (Btn(buf, ImVec2(-1.0f, 0.0f), BTN_PRIMARY))
        CrOpen(kZukeBRSupport);
    EndBox();
    ImGui::Dummy(ImVec2(0.0f, 4.0f * s));

    // Version
    BeginBox("##cr_version");
    SectionTitle(ICON_FA_CODE_BRANCH, TR(cr_version));
    snprintf(buf, sizeof(buf), "ZUKE BR - %s", TR(cr_edition));
    CrKV(TR(cr_menu), buf, kText);
    CrKV(TR(cr_developer), kCreditsAuthor, kRed);
    CrKV(TR(cr_version), kCreditsVersion, kText);
    CrKV(TR(cr_game), "Last Day on Earth", kText);
    EndBox();
}

} // namespace ZukeBR

// ── Page Credits (Game Manager) ──────────────────────────────────────
void DrawCreditsPage() {
    using namespace ZukeBR;
    ImGui::PushID("ldoe_credits");
    const float s = S();
    const float sp = ImGui::GetStyle().ItemSpacing.x;

    ImGui::SetWindowFontScale(1.6f);
    ImGui::TextColored(ColText(), "%s", TR(ctl_credits));
    ImGui::SetWindowFontScale(1.0f);
    ImGui::TextColored(ColMuted(), "%s", TR(cr_sub));
    ImGui::Dummy(ImVec2(0.0f, 6.0f * s));

    const ImVec2 av = ImGui::GetContentRegionAvail();
    const bool wide = av.x >= 760.0f * s;
    const float lw = wide ? floorf((av.x - sp) * 0.60f) : av.x;
    BeginColumn(lw);
    CrMainPanel();
    EndColumn();
    if (wide) ImGui::SameLine(0.0f, sp);
    else      ImGui::Dummy(ImVec2(0.0f, 4.0f * s));
    BeginColumn(wide ? av.x - lw - sp : av.x);
    CrSidePanel();
    EndColumn();
    ImGui::PopID();
}
