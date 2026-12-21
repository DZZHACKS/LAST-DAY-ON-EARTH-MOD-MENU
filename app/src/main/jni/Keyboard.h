
#include <cstring>
#include <cctype>
#include <cstdio>
#include <string>

// =====================================================================
//  ETAT DU CLAVIER DU MENU (dessin : Brand/ZukeBRKeyboard.h, style ZUKE BR)
//  currentTargetBuffer = buffer edite (UTF-8). g_kbCaret = position du curseur
//  en OCTETS, toujours sur une frontiere de caractere UTF-8.
// =====================================================================
bool showVirtualKeyboard = false;
bool focusKeyboard = false;
char* currentTargetBuffer = nullptr;
size_t currentTargetSize = 0;
bool capsLock = false; // Controla se o teclado está em maiúsculo ou minúsculo
size_t g_kbCaret = 0;   // curseur (octet) dans currentTargetBuffer

void DrawVirtualKeyboard();

// ── UTF-8 ────────────────────────────────────────────────────────────
// Copie src dans dst (taille dstSize) sans couper un caractere multi-octets.
static void Utf8CopyTrunc(char* dst, size_t dstSize, const char* src) {
    if (!dst || dstSize == 0) return;
    size_t n = src ? strlen(src) : 0;
    if (n > dstSize - 1) {
        n = dstSize - 1;
        while (n > 0 && ((unsigned char)src[n] & 0xC0) == 0x80) n--;   // recule au debut du caractere
    }
    if (n) memcpy(dst, src, n);
    dst[n] = '\0';
}

// JNI NewStringUTF attend du "Modified UTF-8" : une sequence de 4 octets
// (emoji) peut faire avorter la VM. On la remplace par '?' avant l'appel.
static std::string Utf8ForJni(const char* s) {
    std::string out;
    if (!s) return out;
    for (size_t i = 0; s[i]; ) {
        const unsigned char c = (unsigned char)s[i];
        if (c >= 0xF0) {                                   // 4 octets -> '?'
            out += '?';
            i++;
            while (s[i] && ((unsigned char)s[i] & 0xC0) == 0x80) i++;
        } else {
            out += (char)c;
            i++;
        }
    }
    return out;
}

// =====================================================================
//  CLAVIER NATIF ANDROID (Setting > Teclado)
//  Ouvre un AlertDialog + EditText (GLES3JNIView.showInputDialog) : le clavier
//  systeme du telephone remplace le clavier du menu. Non bloquant :
//  OpenNativeKeyboard() lance le dialogue, PollNativeKeyboard() (chaque frame,
//  thread GL) recopie le texte valide dans le buffer cible.
//
//  La classe Java est liee dans GLES3JNIView.init (KeyboardBindClass) : on
//  reutilise le jclass recu par JNI -> pas de FindClass depuis un thread natif
//  (mauvais classloader). Si le GLES3JNIView injecte est ANCIEN (sans ces
//  methodes), GetStaticMethodID echoue -> repli automatique sur le clavier du menu.
// =====================================================================
// Par defaut, le clavier integre est plus fiable avec l'overlay. Le clavier
// natif reste disponible dans Settings pour les utilisateurs qui le preferent.
bool g_UseNativeKeyboard = false;  // Setting : clavier natif (true) / clavier du menu (false)

static jclass        g_kbCls      = nullptr;
static jmethodID     g_kbShow     = nullptr;
static jmethodID     g_kbIsDone   = nullptr;
static jmethodID     g_kbResult   = nullptr;
static jmethodID     g_kbClipSet  = nullptr;   // GLES3JNIView.setClipboardText(String)
static jmethodID     g_kbClipGet  = nullptr;   // GLES3JNIView.getClipboardText()
static jmethodID     g_kbInlineOpen = nullptr;
static jmethodID     g_kbInlineText = nullptr;
static jmethodID     g_kbInlineRev = nullptr;
static jmethodID     g_kbInlineDone = nullptr;
static bool          g_kbInlineActive = false;
static int           g_kbInlineLastRev = -1;
static bool          g_kbOpen     = false;   // dialogue affiche (thread GL uniquement)
static char*         g_kbDst      = nullptr;
static size_t        g_kbDstSize  = 0;

static JNIEnv* KbEnv() {
    if (!javaVM) return nullptr;
    JNIEnv* env = nullptr;
    if (javaVM->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK) return nullptr;   // thread GL = thread Java
    return env;
}

static jmethodID KbStaticMethod(JNIEnv* env, const char* name, const char* sig) {
    jmethodID m = env->GetStaticMethodID(g_kbCls, name, sig);
    if (env->ExceptionCheck()) { env->ExceptionClear(); m = nullptr; }   // ancien Java injecte
    return m;
}

void KeyboardBindClass(JNIEnv* env, jclass cls) {
    if (!env || !cls || g_kbCls) return;
    g_kbCls = (jclass)env->NewGlobalRef(cls);
    if (!g_kbCls) return;
    g_kbShow    = KbStaticMethod(env, "showInputDialog", "(Ljava/lang/String;Ljava/lang/String;)V");
    g_kbIsDone  = KbStaticMethod(env, "isInputDone", "()Z");
    g_kbResult  = KbStaticMethod(env, "getInputResult", "()Ljava/lang/String;");
    g_kbInlineOpen = KbStaticMethod(env, "openInlineKeyboard", "(Ljava/lang/String;)V");
    g_kbInlineText = KbStaticMethod(env, "getInlineKeyboardText", "()Ljava/lang/String;");
    g_kbInlineRev = KbStaticMethod(env, "getInlineKeyboardRevision", "()I");
    g_kbInlineDone = KbStaticMethod(env, "isInlineKeyboardDone", "()Z");
    g_kbClipSet = KbStaticMethod(env, "setClipboardText", "(Ljava/lang/String;)V");
    g_kbClipGet = KbStaticMethod(env, "getClipboardText", "()Ljava/lang/String;");
}

bool NativeKeyboardAvailable() { return g_kbCls && g_kbShow && g_kbIsDone && g_kbResult; }

static bool OpenNativeKeyboard(char* dst, size_t dstSize, const char* hint) {
    if (g_kbOpen || !dst || dstSize < 2 || !NativeKeyboardAvailable()) return false;
    JNIEnv* env = KbEnv();
    if (!env) return false;
    const std::string init = Utf8ForJni(dst);
    jstring jInit = env->NewStringUTF(init.c_str());
    jstring jHint = env->NewStringUTF(hint ? hint : "");
    env->CallStaticVoidMethod(g_kbCls, g_kbShow, jInit, jHint);
    const bool failed = env->ExceptionCheck();
    if (failed) env->ExceptionClear();
    if (jInit) env->DeleteLocalRef(jInit);
    if (jHint) env->DeleteLocalRef(jHint);
    if (failed) return false;
    g_kbDst = dst; g_kbDstSize = dstSize; g_kbOpen = true;
    return true;
}

// Chaque frame (thread GL, ImGuiJava.h step). Ne fait un appel JNI que si un
// dialogue est ouvert.
void PollNativeKeyboard() {
    if (g_kbInlineActive) {
        JNIEnv* env = KbEnv();
        if (!env) return;
        jint revision = env->CallStaticIntMethod(g_kbCls, g_kbInlineRev);
        if (env->ExceptionCheck()) { env->ExceptionClear(); g_kbInlineActive = false; return; }
        if (revision != g_kbInlineLastRev) {
            g_kbInlineLastRev = revision;
            jstring js = (jstring)env->CallStaticObjectMethod(g_kbCls, g_kbInlineText);
            if (env->ExceptionCheck()) { env->ExceptionClear(); js = nullptr; }
            if (js) {
                const char* c = env->GetStringUTFChars(js, nullptr);
                if (c && g_kbDst && g_kbDstSize > 1) Utf8CopyTrunc(g_kbDst, g_kbDstSize, c);
                if (c) env->ReleaseStringUTFChars(js, c);
                env->DeleteLocalRef(js);
            }
        }
        jboolean done = env->CallStaticBooleanMethod(g_kbCls, g_kbInlineDone);
        if (env->ExceptionCheck()) { env->ExceptionClear(); done = true; }
        if (done) { g_kbInlineActive = false; g_kbDst = nullptr; }
        return;
    }
    if (!g_kbOpen) return;
    JNIEnv* env = KbEnv();
    if (!env) return;
    const jboolean done = env->CallStaticBooleanMethod(g_kbCls, g_kbIsDone);
    if (env->ExceptionCheck()) { env->ExceptionClear(); g_kbOpen = false; g_kbDst = nullptr; return; }
    if (!done) return;
    jstring js = (jstring)env->CallStaticObjectMethod(g_kbCls, g_kbResult);
    if (env->ExceptionCheck()) { env->ExceptionClear(); js = nullptr; }
    if (js) {
        const char* c = env->GetStringUTFChars(js, nullptr);
        if (c && g_kbDst && g_kbDstSize > 1) Utf8CopyTrunc(g_kbDst, g_kbDstSize, c);
        if (c) env->ReleaseStringUTFChars(js, c);
        env->DeleteLocalRef(js);
    }
    g_kbOpen = false;
    g_kbDst = nullptr;
}

// ── PRESSE-PAPIERS (copier / coller du clavier du menu) ──────────────
//  Presse-papiers Android via GLES3JNIView ; copie interne ImGui en repli
//  (ancien Java injecte) -> copier/coller marche toujours dans le menu.
void ClipboardSet(const char* text) {
    if (!text) return;
    ImGui::SetClipboardText(text);
    if (!g_kbCls || !g_kbClipSet) return;
    JNIEnv* env = KbEnv();
    if (!env) return;
    const std::string safe = Utf8ForJni(text);
    jstring js = env->NewStringUTF(safe.c_str());
    if (!js) { if (env->ExceptionCheck()) env->ExceptionClear(); return; }
    env->CallStaticVoidMethod(g_kbCls, g_kbClipSet, js);
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(js);
}

void ClipboardGet(char* out, size_t outSize) {
    if (!out || outSize == 0) return;
    out[0] = '\0';
    if (g_kbCls && g_kbClipGet) {
        JNIEnv* env = KbEnv();
        if (env) {
            jstring js = (jstring)env->CallStaticObjectMethod(g_kbCls, g_kbClipGet);
            if (env->ExceptionCheck()) { env->ExceptionClear(); js = nullptr; }
            if (js) {
                const char* c = env->GetStringUTFChars(js, nullptr);
                if (c) { Utf8CopyTrunc(out, outSize, c); env->ReleaseStringUTFChars(js, c); }
                env->DeleteLocalRef(js);
            }
        }
    }
    if (!out[0]) {
        const char* t = ImGui::GetClipboardText();
        if (t) Utf8CopyTrunc(out, outSize, t);
    }
}

// Etat du mode plein ecran defini dans Globals.h (inclus apres Keyboard.h).
extern bool g_MenuFullscreen;

// Point d'entree unique de TOUS les champs texte/numeriques du menu.
void ActivateKeyboard(char* buffer, size_t size) {
    if (!buffer || size < 2) return;
    const bool nativeMode = g_MenuFullscreen || g_UseNativeKeyboard;
    if (nativeMode) {
        // Never show the ImGui keyboard while Android owns the input session.
        showVirtualKeyboard = false;
        focusKeyboard = false;
        currentTargetBuffer = nullptr;
        currentTargetSize = 0;
        if (g_kbInlineActive || g_kbOpen) return;
        if (g_kbInlineOpen && g_kbInlineText && g_kbInlineRev && g_kbInlineDone && g_kbCls) {
            JNIEnv* env = KbEnv();
            if (env) {
                const std::string init = Utf8ForJni(buffer);
                jstring js = env->NewStringUTF(init.c_str());
                if (js) {
                    env->CallStaticVoidMethod(g_kbCls, g_kbInlineOpen, js);
                    const bool failed = env->ExceptionCheck();
                    if (failed) env->ExceptionClear();
                    env->DeleteLocalRef(js);
                    if (!failed) {
                        g_kbDst = buffer;
                        g_kbDstSize = size;
                        g_kbInlineLastRev = -1;
                        g_kbInlineActive = true;
                    }
                }
            }
        }
        // No popup and no custom keyboard fallback in native mode.
        return;
    }
    // A native input session must finish before switching to the custom keyboard.
    if (g_kbInlineActive || g_kbOpen) return;
    currentTargetBuffer = buffer;
    currentTargetSize = size;
    g_kbCaret = strlen(buffer);
    showVirtualKeyboard = true;
    focusKeyboard = true;
}
