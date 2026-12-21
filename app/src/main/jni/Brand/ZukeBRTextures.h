#pragma once
// =====================================================================
//  ZukeBRTextures.h — logo et fond ZUKE BR (PNG embarques par .incbin,
//  cf. Brand/ZukeBRAssets.S) convertis en textures GLES a la demande.
//
//  A appeler UNIQUEMENT sur le thread GL (rendu ImGui). Si Android perd le
//  contexte GL, glIsTexture() repasse a false et la texture est recreee.
//  Un PNG qui ne se decode pas est marque en echec : pas de re-decodage
//  d'1 Mo a chaque frame (lag), l'UI utilise alors son fond de secours.
// =====================================================================

#include "../DMZCoreAPI.h"

extern "C" {
extern const unsigned char zuke_logo_png_start[];
extern const unsigned char zuke_logo_png_end[];
extern const unsigned char zuke_bg_png_start[];
extern const unsigned char zuke_bg_png_end[];
}

namespace ZukeBR {

struct EmbeddedTex {
    GLuint tex    = 0;
    bool   failed = false;
};

inline GLuint EmbeddedTexture(EmbeddedTex& t, const unsigned char* begin, const unsigned char* end) {
    if (t.tex && glIsTexture(t.tex)) return t.tex;
    t.tex = 0;
    if (t.failed) return 0;

    const uintptr_t a = reinterpret_cast<uintptr_t>(begin);
    const uintptr_t b = reinterpret_cast<uintptr_t>(end);
    // Garde-fou : symboles .incbin absents / incoherents (PNG > 32 Mo = impossible ici).
    if (b <= a || (b - a) < 64 || (b - a) > 32u * 1024u * 1024u) { t.failed = true; return 0; }

    int w = 0, h = 0, comp = 0;
    stbi_uc* px = stbi_load_from_memory(begin, (int)(b - a), &w, &h, &comp, STBI_rgb_alpha);
    if (!px || w < 1 || h < 1) {
        if (px) stbi_image_free(px);
        t.failed = true;
        return 0;
    }

    GLint prevTex = 0, prevAlign = 4;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &prevAlign);
    glGenTextures(1, &t.tex);
    if (t.tex) {
        glBindTexture(GL_TEXTURE_2D, t.tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    } else {
        t.failed = true;
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, prevAlign);
    glBindTexture(GL_TEXTURE_2D, (GLuint)prevTex);
    stbi_image_free(px);
    return t.tex;
}

inline GLuint LogoTexture() {
    static EmbeddedTex t;
    return EmbeddedTexture(t, zuke_logo_png_start, zuke_logo_png_end);
}

inline GLuint BackgroundTexture() {
    static EmbeddedTex t;
    return EmbeddedTexture(t, zuke_bg_png_start, zuke_bg_png_end);
}

// Original credits banner, stored in libDMZCore.so.
inline EmbeddedTex& DmzLogoState() { static EmbeddedTex texture; return texture; }
inline GLuint DmzLogoTexture() {
    size_t length = 0;
    const unsigned char* png = dmz_core_logo_png(&length);
    if (!png || length < 64 || length > 32u * 1024u * 1024u) return 0;
    return EmbeddedTexture(DmzLogoState(), png, png + length);
}
inline void ResetDmzLogoTexture(bool release = false) {
    EmbeddedTex& texture = DmzLogoState();
    if (release && texture.tex && glIsTexture(texture.tex)) glDeleteTextures(1, &texture.tex);
    texture = EmbeddedTex{};
}

inline ImTextureID AsImTex(GLuint tex) { return (ImTextureID)(intptr_t)tex; }

} // namespace ZukeBR
