#pragma once

// =====================================================================
//  ItemIcons.h — icônes d'items RÉCUPÉRÉES DU JEU AU RUNTIME (aucun PNG
//  embarqué, aucun offset en dur). Pipeline (100% résolu par NOM) :
//
//    itemId ─► SyncInventoryItemViewDescription.Icon  (nom du sprite)
//           ─► GameManager.Instance.LoadManager.GetSprite(icon) ─► Sprite
//           ─► Sprite.texture (Texture2D = page d'atlas) + textureRect
//
//  IMPORTANT (constat sur ce build v1.50.5) : Texture.GetNativeTexturePtr
//  est STRIPPÉ (absent du dump) → impossible de réutiliser directement le
//  handle GL de la texture du jeu. On passe donc par un READBACK :
//    - si l'atlas est lisible (isReadable) : GetPixels32() direct ;
//    - sinon : Graphics.Blit(atlas -> RenderTexture temporaire) puis
//      Texture2D.ReadPixels + GetPixels32.
//  On lit l'atlas UNE fois (cache CPU, TTL), on DÉCOUPE le sous-rect de
//  chaque item dans une petite texture GL à nous, puis ImGui::Image.
//
//  THREADS :
//    - Tout l'IL2CPP/Unity (GetSprite, Blit, ReadPixels…) tourne sur le
//      THREAD DU JEU (ItemIconsGameTick, appelé depuis GameManager.Update
//      = main-thread Unity). Sortie = pixels RGBA CPU.
//    - L'upload GL + ImGui::Image se font sur le THREAD DE RENDU
//      (IcnDrawItemIcon, appelé pendant DrawMenu, contexte GL courant).
//      Exactement le pattern de l'avatar de login (upload GL paresseux).
//
//  ANTI-CRASH : tout pointeur vérifié, invocations via Il2CppInvokeSafeRet
//  (exceptions managées capturées), budget de readback limité par tick,
//  cap de retries si un atlas n'est pas encore chargé.
// =====================================================================

#include <string>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <ctime>

#include "AutoUpdate/Il2Cpp.h"
#include "AutoUpdate/Il2CppLiveness.h"

// ─────────────────────────────────────────────────────────────────────
//  Types / état
// ─────────────────────────────────────────────────────────────────────
enum IcnState : int {
    ICN_NONE = 0,   // jamais demandé
    ICN_PENDING,    // demandé (render) → à résoudre (jeu)
    ICN_CPUREADY,   // pixels RGBA prêts (jeu) → à uploader (render)
    ICN_GLREADY,    // texture GL prête → ImGui::Image
    ICN_FAILED      // introuvable / non résoluble (placeholder définitif)
};

struct IcnItem {
    std::string          name;            // nom affiche en jeu (traduit), "" si pas encore resolu
    bool                 nameDone = false;
    std::string          desc;            // description traduite (demandee a l'affichage de la fiche)
    bool                 descWant = false, descDone = false;
    int                  state = ICN_NONE;
    int                  tries = 0;      // tentatives GetSprite (atlas pas encore chargé)
    int                  nextTry = 0;    // tick global avant lequel on ne retente pas
    bool                 kicked = false; // GetSpriteAsync déjà déclenché (charge l'atlas lazy)
    unsigned int         gl    = 0;      // GLuint (render-thread only)
    int                  w = 0, h = 0;   // taille du crop
    std::vector<uint8_t> rgba;           // pixels RGBA top-down (libérés après upload GL)
};

// Cache CPU d'un atlas lu en retour (partagé entre items du même atlas).
struct IcnAtlasCpu {
    int                  w = 0, h = 0;
    std::vector<uint8_t> rgba;           // RGBA, orienté bas->haut (convention Unity)
    double               lastUse = 0.0;  // pour purge TTL
};

static std::mutex                                  g_icnMtx;
static std::unordered_map<std::string, IcnItem>    g_icnItem;      // id -> icône
static std::unordered_map<std::string, std::string> g_icnIdIcon;  // id -> nom de sprite
static std::unordered_map<void*, IcnAtlasCpu>      g_icnAtlas;     // atlasPtr -> pixels CPU (jeu)

static bool   g_icnMapReady   = false;   // id->iconName construit
static bool   g_icnResolved   = false;   // méthodes/offsets résolus
static void*  g_icnLoadMgr    = nullptr; // singleton LoadManager
static void*  g_icnRefs       = nullptr; // singleton References
static void*  g_icnViewDict   = nullptr; // Descriptions<SyncInventoryItemViewDescription>

// Réglages
// ATTENTION : le tick tourne à CHAQUE frame (GameManager.Update). Un compteur
// de retries "brut" expirait donc en <1 s — bien trop court pour un atlas lazy
// chargé en ASYNC. On espace les retries (ICN_RETRY_TICKS) et on plafonne à
// ICN_TRY_CAP essais, soit ~30 s de patience avant d'abandonner.
static const int    ICN_TRY_CAP        = 60;    // retries GetSprite (nom REEL) avant abandon
static const int    ICN_TRY_CAP_GUESS  = 3;     // retries quand le nom est devine (= id)
static const int    ICN_RETRY_TICKS    = 30;    // ~0.5 s entre deux essais d'un même item
static const int    ICN_READBACK_BUDGET= 2;     // atlas lus en retour par tick (coûteux)
static const int    ICN_SCAN_CAP       = 64;    // items PENDING examinés par tick
static const int    ICN_NAME_BUDGET    = 48;    // noms traduits par tick (léger, sans GPU)
static const double ICN_ATLAS_TTL      = 4.0;   // s : purge d'un buffer atlas inutilisé
static const int    ICN_MAX_ATLAS_DIM  = 4096;  // garde-fou taille atlas

// Cles "sprite direct" (icones pets / chats) : premier octet = marqueur, puis le
// NOM DU SPRITE. Ces octets ne peuvent pas apparaitre dans un id d'item.
//   ICN_KEY_SPRITE : nom lu dans les descriptions du jeu (patience : atlas lazy)
//   ICN_KEY_GUESS  : nom suppose (quelques essais puis abandon -> repli)
static const char ICN_KEY_SPRITE = '\x01';
static const char ICN_KEY_GUESS  = '\x02';
static inline bool IcnIsSpriteKey(const std::string& k) {
    return !k.empty() && (k[0] == ICN_KEY_SPRITE || k[0] == ICN_KEY_GUESS);
}

// Compteur de ticks global (game-thread) + diagnostics visibles dans l'UI.
static int g_icnTick = 0;
// Incremente des qu'un lot de noms est resolu : permet aux filtres de
// se recalculer quand les noms arrivent (ils sont asynchrones).
static std::atomic<int> g_icnNameVer{0};
static int g_icnDiagMap = 0, g_icnDiagSprNull = 0, g_icnDiagTexNull = 0,
           g_icnDiagReadFail = 0, g_icnDiagOk = 0, g_icnDiagNoName = 0;

// ─────────────────────────────────────────────────────────────────────
//  Helpers bas niveau
// ─────────────────────────────────────────────────────────────────────
// Lecture sûre d'une Il2CppString (borne la longueur). Local pour rester
// autonome (ne dépend pas de l'ordre d'inclusion d'InboxAddItem.h).
static std::string IcnReadStr(void* s) {
    if (!s || (uintptr_t)s < 0x10000) return "";
    int len = *(int*)((char*)s + 0x10);            // Il2CppString.length @0x10
    if (len <= 0 || len > 128) return "";
    const uint16_t* c = (const uint16_t*)((char*)s + 0x14); // start_char @0x14
    std::string out; out.reserve(len);
    for (int i = 0; i < len; i++) { uint16_t ch = c[i]; out += (ch >= 32 && ch < 127) ? (char)ch : '?'; }
    return out;
}

// Lecture d'une Il2CppString en UTF-8 REEL (les noms d'items sont traduits :
// "Bottes épaisses", "Ткань"... — un filtre ASCII les massacrerait en "?").
static std::string IcnReadStrU8(void* s) {
    if (!s || (uintptr_t)s < 0x10000) return "";
    int len = *(int*)((char*)s + 0x10);
    if (len <= 0 || len > 2048) return "";   // descriptions d'items : quelques centaines de caracteres
    const uint16_t* c = (const uint16_t*)((char*)s + 0x14);
    std::string out; out.reserve((size_t)len * 2);
    for (int i = 0; i < len; i++) {
        uint32_t cp = c[i];
        // Paire de substitution UTF-16 -> point de code complet.
        if (cp >= 0xD800 && cp <= 0xDBFF && (i + 1) < len) {
            uint32_t lo = c[i + 1];
            if (lo >= 0xDC00 && lo <= 0xDFFF) {
                cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                i++;
            }
        }
        if (cp < 0x80) out += (char)cp;
        else if (cp < 0x800) {
            out += (char)(0xC0 | (cp >> 6));
            out += (char)(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            out += (char)(0xE0 | (cp >> 12));
            out += (char)(0x80 | ((cp >> 6) & 0x3F));
            out += (char)(0x80 | (cp & 0x3F));
        } else {
            out += (char)(0xF0 | (cp >> 18));
            out += (char)(0x80 | ((cp >> 12) & 0x3F));
            out += (char)(0x80 | ((cp >> 6) & 0x3F));
            out += (char)(0x80 | (cp & 0x3F));
        }
    }
    return out;
}

// Valeur boxée renvoyée par Il2CppInvokeSafeRet : [klass][monitor][valeur@0x10].
static inline int   IcnUnboxInt(void* b)   { return b ? *(int*)  ((char*)b + 0x10) : 0; }
static inline bool  IcnUnboxBool(void* b)  { return b ? (*(uint8_t*)((char*)b + 0x10) != 0) : false; }

// Rect Unity (4 floats) boxé @0x10.
struct IcnRect { float x, y, w, h; };
static inline bool IcnUnboxRect(void* b, IcnRect* out) {
    if (!b || !out) return false;
    memcpy(out, (char*)b + 0x10, sizeof(IcnRect));
    return true;
}

// Offset de champ avec repli (borne de sécurité). L'image est passee en
// parametre : elle est resolue automatiquement (cf. IcnImageOf).
static size_t IcnFieldOff(const char* img, const char* ns, const char* cls, const char* field, size_t fb) {
    size_t o = Il2CppGetFieldOffset(img, ns, cls, field);
    return (o == (size_t)-1 || o < 0x8 || o > 0x400) ? fb : o;
}

// Méthodes Unity (statiques) résolues par nom : fn + MethodInfo.
static void*  g_icnImgU = nullptr;                    // nom image UnityEngine (string)
static void* (*mfn_getLoadMgr)(void*, void*) = nullptr; static void* mi_getLoadMgr = nullptr;
static void* (*mfn_getViewDescs)(void*, void*) = nullptr; static void* mi_getViewDescs = nullptr; // References.get_SyncInventoryItemViewDescriptions
// SOURCE PRINCIPALE (jeu solo) : References.InventoryStackViews
//   DebugDictionary<string, InventoryStackView> ; InventoryStackView.<Sprite> = nom du sprite.
// Le dictionnaire "Sync" ne couvre QUE les items coop/Metro (179 mesures au logcat).
static void* (*mfn_getStackViews)(void*, void*) = nullptr; static void* mi_getStackViews = nullptr;
static void*  g_icnStackDict     = nullptr;
static size_t g_icnOffStackSprite = 0x20;   // InventoryStackView.<Sprite>k__BackingField
static size_t g_icnOffStackName   = 0x30;   // InventoryStackView.<Name>k__BackingField (terme I2)
static size_t g_icnOffStackDesc   = 0x38;   // InventoryStackView.<Description>k__BackingField (terme I2)
// I2.Loc.LocalizationManager.GetTranslation(term, ...) : terme -> nom traduit.
// Methode STATIQUE a 8 parametres -> appel direct fn(args..., MethodInfo*).
static void* (*mfn_i2tr)(void*, bool, int, bool, bool, void*, void*, bool, void*) = nullptr;
static void*  mi_i2tr = nullptr;
static std::string g_icnImgI2;
// Langue : les noms d'items doivent suivre la langue du MENU (selectedLanguage),
// pas celle du jeu. On croise GetAllLanguages() et GetAllLanguagesCode() au
// runtime pour trouver le nom exact attendu par I2 (il varie selon les versions).
static void* (*mfn_i2langs)(bool, void*)        = nullptr; static void* mi_i2langs = nullptr;
static void* (*mfn_i2codes)(bool, bool, void*)  = nullptr; static void* mi_i2codes = nullptr;
static std::string g_icnLangName;      // nom de langue I2 a forcer ("" = langue du jeu)
static int         g_icnLangIdx = -1;  // selectedLanguage pour lequel il a ete calcule
static int         g_icnLastInvalidatedLang = -1; // empeche une invalidation a chaque frame
static std::string g_icnImgRefs;  // image de Client.Models.References.References
static void* (*mfn_getSprite)(void*, void*, void*) = nullptr; static void* mi_getSprite = nullptr; // GetSprite(string)
static void* (*mfn_getSpriteAsync)(void*, void*, void*) = nullptr; static void* mi_getSpriteAsync = nullptr; // GetSpriteAsync(string) : charge l'atlas lazy
static void* (*mfn_getTexture)(void*, void*) = nullptr; static void* mi_getTexture = nullptr;       // Sprite.get_texture
static void  (*sfn_blit)(void*, void*, void*) = nullptr; static void* mi_blit = nullptr;            // Graphics.Blit
static void* (*sfn_getTemp)(int, int, int, void*) = nullptr; static void* mi_getTemp = nullptr;     // RenderTexture.GetTemporary
static void  (*sfn_relTemp)(void*, void*) = nullptr; static void* mi_relTemp = nullptr;             // RenderTexture.ReleaseTemporary
static void* (*sfn_getActive)(void*) = nullptr; static void* mi_getActive = nullptr;                // RenderTexture.get_active
static void  (*sfn_setActive)(void*, void*) = nullptr; static void* mi_setActive = nullptr;         // RenderTexture.set_active
static void  (*mfn_tex2dCtor)(void*, int, int, void*) = nullptr; static void* mi_tex2dCtor = nullptr; // Texture2D..ctor(int,int)

static size_t g_icnOffDescId = 0x10;   // Description.<Id>k__BackingField
static size_t g_icnOffIcon   = 0x18;   // SyncInventoryItemViewDescription._icon

// Images (DLL) resolues AUTOMATIQUEMENT : coder "Client.dll" en dur fait
// echouer le heap-walk EN SILENCE si la classe vit ailleurs. On demande a
// l'IL2CPP dans quelle image se trouve chaque classe (repli = Client.dll).
static std::string g_icnImgMgr;   // image de Assets.Core.Manager.GameManager/LoadManager
static std::string g_icnImgSync;  // image de Assets.Core.Models.Sync.SyncInventoryItemViewDescription
static const char* IcnImageOf(const char* ns, const char* cls, std::string& cache) {
    if (cache.empty()) {
        const char* img = Il2CppFindImageOfClass(ns, cls);
        cache = img ? img : oxorany("Client.dll");
    }
    return cache.c_str();
}

// ─────────────────────────────────────────────────────────────────────
//  Résolution (thread du jeu)
// ─────────────────────────────────────────────────────────────────────
static void IcnResolve() {
    if (g_icnResolved) return;
    if (!Il2CppIsAssembliesLoaded()) return;   // trop tôt : on réessaiera
    g_icnResolved = true;

    // Image resolue par recherche (pas de DLL en dur).
    const char* CL = IcnImageOf(oxorany("Assets.Core.Manager"), oxorany("GameManager"), g_icnImgMgr);

    // Image UnityEngine (résolue automatiquement, pas de nom en dur).
    const char* iu = Il2CppFindImageOfClass(oxorany("UnityEngine"), oxorany("Sprite"));
    static std::string s_iu;
    s_iu = iu ? iu : "UnityEngine.CoreModule.dll";
    g_icnImgU = (void*)s_iu.c_str();
    const char* IU = s_iu.c_str();

    mfn_getLoadMgr = (void*(*)(void*,void*))     Il2CppGetMethodOffset(CL, oxorany("Assets.Core.Manager"), oxorany("GameManager"), oxorany("get_LoadManager"), 0);
    mi_getLoadMgr  =                             Il2CppGetMethod      (CL, oxorany("Assets.Core.Manager"), oxorany("GameManager"), oxorany("get_LoadManager"), 0);
    mfn_getSprite  = (void*(*)(void*,void*,void*))Il2CppGetMethodOffset(CL, oxorany("Assets.Core.Manager"), oxorany("LoadManager"), oxorany("GetSprite"), 1);
    mi_getSprite   =                             Il2CppGetMethod      (CL, oxorany("Assets.Core.Manager"), oxorany("LoadManager"), oxorany("GetSprite"), 1);
    // GetSpriteAsync : DECLENCHE le chargement d'un atlas "lazy". Sans ça,
    // GetSprite reste null a vie pour tout item dont l'atlas n'est pas deja
    // resident (cas normal quand l'inventaire du jeu n'a jamais ete ouvert).
    mfn_getSpriteAsync = (void*(*)(void*,void*,void*))Il2CppGetMethodOffset(CL, oxorany("Assets.Core.Manager"), oxorany("LoadManager"), oxorany("GetSpriteAsync"), 1);
    mi_getSpriteAsync  =                              Il2CppGetMethod      (CL, oxorany("Assets.Core.Manager"), oxorany("LoadManager"), oxorany("GetSpriteAsync"), 1);

    mfn_getTexture = (void*(*)(void*,void*))     Il2CppGetMethodOffset(IU, oxorany("UnityEngine"), oxorany("Sprite"), oxorany("get_texture"), 0);
    mi_getTexture  =                             Il2CppGetMethod      (IU, oxorany("UnityEngine"), oxorany("Sprite"), oxorany("get_texture"), 0);
    sfn_blit       = (void(*)(void*,void*,void*))Il2CppGetMethodOffset(IU, oxorany("UnityEngine"), oxorany("Graphics"), oxorany("Blit"), 2);
    mi_blit        =                             Il2CppGetMethod      (IU, oxorany("UnityEngine"), oxorany("Graphics"), oxorany("Blit"), 2);
    sfn_getTemp    = (void*(*)(int,int,int,void*))Il2CppGetMethodOffset(IU, oxorany("UnityEngine"), oxorany("RenderTexture"), oxorany("GetTemporary"), 3);
    mi_getTemp     =                             Il2CppGetMethod      (IU, oxorany("UnityEngine"), oxorany("RenderTexture"), oxorany("GetTemporary"), 3);
    sfn_relTemp    = (void(*)(void*,void*))      Il2CppGetMethodOffset(IU, oxorany("UnityEngine"), oxorany("RenderTexture"), oxorany("ReleaseTemporary"), 1);
    mi_relTemp     =                             Il2CppGetMethod      (IU, oxorany("UnityEngine"), oxorany("RenderTexture"), oxorany("ReleaseTemporary"), 1);
    sfn_getActive  = (void*(*)(void*))           Il2CppGetMethodOffset(IU, oxorany("UnityEngine"), oxorany("RenderTexture"), oxorany("get_active"), 0);
    mi_getActive   =                             Il2CppGetMethod      (IU, oxorany("UnityEngine"), oxorany("RenderTexture"), oxorany("get_active"), 0);
    sfn_setActive  = (void(*)(void*,void*))      Il2CppGetMethodOffset(IU, oxorany("UnityEngine"), oxorany("RenderTexture"), oxorany("set_active"), 1);
    mi_setActive   =                             Il2CppGetMethod      (IU, oxorany("UnityEngine"), oxorany("RenderTexture"), oxorany("set_active"), 1);
    mfn_tex2dCtor  = (void(*)(void*,int,int,void*))Il2CppGetMethodOffset(IU, oxorany("UnityEngine"), oxorany("Texture2D"), oxorany(".ctor"), 2);
    mi_tex2dCtor   =                             Il2CppGetMethod      (IU, oxorany("UnityEngine"), oxorany("Texture2D"), oxorany(".ctor"), 2);

    // Image de la classe de description (peut differer de celle du GameManager).
    const char* SY = IcnImageOf(oxorany("Assets.Core.Models.Sync"), oxorany("SyncInventoryItemViewDescription"), g_icnImgSync);
    // NB (confirme par logcat) : la classe de base Description vit dans
    // "Assets.Core.Models.Description", PAS dans "...Sync" — avec le mauvais
    // namespace on tombait sur "Can't find class Description!" et on se
    // rabattait silencieusement sur le repli 0x10.
    g_icnOffDescId = IcnFieldOff(SY, oxorany("Assets.Core.Models.Description"), oxorany("Description"),              oxorany("<Id>k__BackingField"), 0x10);
    g_icnOffIcon   = IcnFieldOff(SY, oxorany("Assets.Core.Models.Sync"), oxorany("SyncInventoryItemViewDescription"), oxorany("_icon"),              0x18);
    // Accesseur du dictionnaire de descriptions de vue (source CANONIQUE des
    // noms d'icones). Le heap-walk n'en voyait que 179 sur 2649 items ; passer
    // par le dictionnaire du jeu permet une resolution A LA DEMANDE, item par
    // item, et evite en prime tout stop_gc_world (donc plus de pic de lag).
    const char* RF = IcnImageOf(oxorany("Client.Models.References"), oxorany("References"), g_icnImgRefs);
    mfn_getViewDescs = (void*(*)(void*,void*)) Il2CppGetMethodOffset(RF, oxorany("Client.Models.References"), oxorany("References"), oxorany("get_SyncInventoryItemViewDescriptions"), 0);
    mi_getViewDescs  =                         Il2CppGetMethod      (RF, oxorany("Client.Models.References"), oxorany("References"), oxorany("get_SyncInventoryItemViewDescriptions"), 0);
    // Vues d'items du jeu SOLO (couvre l'ensemble du catalogue).
    mfn_getStackViews = (void*(*)(void*,void*)) Il2CppGetMethodOffset(RF, oxorany("Client.Models.References"), oxorany("References"), oxorany("get_InventoryStackViews"), 0);
    mi_getStackViews  =                         Il2CppGetMethod      (RF, oxorany("Client.Models.References"), oxorany("References"), oxorany("get_InventoryStackViews"), 0);
    {
        const char* NSV = oxorany("Assets.Core.Models.InventoryModels.InventoryStack.View");
        g_icnOffStackSprite = IcnFieldOff(RF, NSV, oxorany("InventoryStackView"), oxorany("<Sprite>k__BackingField"), 0x20);
        g_icnOffStackName   = IcnFieldOff(RF, NSV, oxorany("InventoryStackView"), oxorany("<Name>k__BackingField"),   0x30);
        g_icnOffStackDesc   = IcnFieldOff(RF, NSV, oxorany("InventoryStackView"), oxorany("<Description>k__BackingField"), 0x38);
    }
    // Traduction des noms d'items (I2 Localization).
    {
        const char* I2 = IcnImageOf(oxorany("I2.Loc"), oxorany("LocalizationManager"), g_icnImgI2);
        mfn_i2tr = (void*(*)(void*,bool,int,bool,bool,void*,void*,bool,void*))
                   Il2CppGetMethodOffset(I2, oxorany("I2.Loc"), oxorany("LocalizationManager"), oxorany("GetTranslation"), 8);
        mi_i2tr  = Il2CppGetMethod      (I2, oxorany("I2.Loc"), oxorany("LocalizationManager"), oxorany("GetTranslation"), 8);
        mfn_i2langs = (void*(*)(bool,void*))
                   Il2CppGetMethodOffset(I2, oxorany("I2.Loc"), oxorany("LocalizationManager"), oxorany("GetAllLanguages"), 1);
        mi_i2langs  = Il2CppGetMethod   (I2, oxorany("I2.Loc"), oxorany("LocalizationManager"), oxorany("GetAllLanguages"), 1);
        mfn_i2codes = (void*(*)(bool,bool,void*))
                   Il2CppGetMethodOffset(I2, oxorany("I2.Loc"), oxorany("LocalizationManager"), oxorany("GetAllLanguagesCode"), 2);
        mi_i2codes  = Il2CppGetMethod   (I2, oxorany("I2.Loc"), oxorany("LocalizationManager"), oxorany("GetAllLanguagesCode"), 2);
    }

}

// id -> nom de sprite : heap-walk UNIQUE (throttlé) des descriptions de vue.
// Même mécanique éprouvée qu'InboxBuildIds (Il2CppFindObjects + lecture champ).
static void IcnBuildIconMap() {
    if (g_icnMapReady) return;
    static int s_tick = 0;
    if (s_tick++ % 15 != 0) return;            // stop_gc_world coûteux : 1 essai / 15 ticks
    if (!g_icnResolved) return;

    std::vector<void*> descs = Il2CppFindObjects(
        g_icnImgSync.c_str(), oxorany("Assets.Core.Models.Sync"), oxorany("SyncInventoryItemViewDescription"));
    if (descs.empty()) return;                 // pas encore chargé : on retentera

    std::unordered_map<std::string, std::string> m;
    m.reserve(descs.size());
    for (void* d : descs) {
        if (!d || (uintptr_t)d < 0x10000) continue;
        std::string id   = IcnReadStr(*(void**)((char*)d + g_icnOffDescId));
        std::string icon = IcnReadStr(*(void**)((char*)d + g_icnOffIcon));
        if (!id.empty() && !icon.empty()) m[id] = icon;
    }
    if (m.empty()) return;

    {
        std::lock_guard<std::mutex> lk(g_icnMtx);
        g_icnIdIcon.swap(m);
        g_icnMapReady = true;
        g_icnDiagMap  = (int)g_icnIdIcon.size();
    }
    // Echantillon : montre A QUOI ressemblent les ids/icones que le jeu a
    // reellement charges -> revele la convention de nommage des sprites.
    {
        std::lock_guard<std::mutex> lk(g_icnMtx);
        int k = 0;
        for (auto& kv : g_icnIdIcon) {
            if (++k >= 10) break;
        }
    }
}

// ── SOURCE CANONIQUE : le dictionnaire de descriptions de vue du jeu ──
// References._referenceInstance -> get_SyncInventoryItemViewDescriptions()
// Descriptions<T> derive de Dictionary<string,T> : on interroge TryGetValue
// item par item (pas de snapshot, pas de heap-walk, pas de GC pause).
static bool IcnEnsureViewDict() {
    if (g_icnViewDict) return true;
    const char* RF = g_icnImgRefs.empty() ? oxorany("Client.dll") : g_icnImgRefs.c_str();
    if (!g_icnRefs) {
        void* r = nullptr;
        Il2CppGetStaticFieldValue(RF, oxorany("Client.Models.References"), oxorany("References"), oxorany("_referenceInstance"), &r);
        if (r && (uintptr_t)r > 0x10000) g_icnRefs = r;
        else {
            std::vector<void*> v = Il2CppFindObjects(RF, oxorany("Client.Models.References"), oxorany("References"));
            if (!v.empty() && v[0]) g_icnRefs = v[0];
        }
    }
    if (!g_icnRefs || !mfn_getViewDescs) return false;
    void* d = mfn_getViewDescs(g_icnRefs, mi_getViewDescs);
    if (d && (uintptr_t)d > 0x10000) {
        g_icnViewDict = d;
        return true;
    }
    return false;
}

// SOURCE PRINCIPALE : References.InventoryStackViews[id].Sprite
static bool IcnEnsureStackDict() {
    if (g_icnStackDict) return true;
    if (!IcnEnsureViewDict()) return false;      // resout aussi g_icnRefs
    if (!g_icnRefs || !mfn_getStackViews) return false;
    void* d = mfn_getStackViews(g_icnRefs, mi_getStackViews);
    if (d && (uintptr_t)d > 0x10000) {
        g_icnStackDict = d;
        return true;
    }
    return false;
}

static std::string IcnSpriteFromStackViews(const std::string& id) {
    if (!IcnEnsureStackDict()) return "";
    void* s = (void*)Il2CppString::Create(id.c_str());
    if (!s) return "";
    void* outView = nullptr;
    void* params[2] = { s, &outView };
    bool  ok = false;
    void* r = Il2CppInvokeSafeRet(g_icnStackDict, oxorany("TryGetValue"), 2, params, &ok);
    if (!ok || !IcnUnboxBool(r)) return "";
    if (!outView || (uintptr_t)outView < 0x10000) return "";
    return IcnReadStr(*(void**)((char*)outView + g_icnOffStackSprite));
}

// ── Alignement de langue : menu -> jeu ────────────────────────────────
// selectedLanguage (Languages.h) : 0=PTBR 1=EN 2=IT 3=ES 4=RU 5=ID 6=FR.
// On cherche, PARMI LES LANGUES DU JEU, celle dont le code correspond, et on
// recupere son NOM exact (c'est ce qu'attend GetTranslation).
static const char* IcnMenuLangCode(int sel) {
    switch (sel) {
        case 0:  return "pt";   // LANG_PTBR
        case 1:  return "en";   // LANG_EN
        case 2:  return "it";   // LANG_IT
        case 3:  return "es";   // LANG_ES
        case 4:  return "ru";   // LANG_RU
        case 5:  return "id";   // LANG_ID
        case 6:  return "fr";   // LANG_FR
        default: return "en";
    }
}

static void IcnResolveLanguage() {
    if (g_icnLangIdx == selectedLanguage) return;      // deja calcule
    if (!mfn_i2langs || !mfn_i2codes) return;          // repli : langue du jeu

    auto names = (Il2CppList<void*>*) mfn_i2langs(true, mi_i2langs);
    auto codes = (Il2CppList<void*>*) mfn_i2codes(true, true, mi_i2codes);
    if (!names || !codes || (uintptr_t)names < 0x10000 || (uintptr_t)codes < 0x10000) return;
    if (!names->items || !codes->items) return;
    int n = names->size, m = codes->size;
    if (n <= 0 || n > 64 || m <= 0 || m > 64) return;

    const char* want = IcnMenuLangCode(selectedLanguage);
    std::string matched, englishFallback;
    int limit = (n < m) ? n : m;
    for (int i = 0; i < limit; i++) {
        std::string code = IcnReadStrU8((*codes)[i]);
        if (code.size() >= 2 && (code[0] | 32) == 'e' && (code[1] | 32) == 'n')
            englishFallback = IcnReadStrU8((*names)[i]);
        // Comparaison sur le prefixe : "pt" doit matcher "pt-BR".
        if (code.size() >= 2 &&
            ((code[0] | 32) == want[0] && (code[1] | 32) == want[1] ||
             (selectedLanguage == LANG_ID && (code[0] | 32) == 'i' && (code[1] | 32) == 'n'))) {
            matched = IcnReadStrU8((*names)[i]);
            break;
        }
    }
    // I2 peut se charger apres le menu : ne pas figer un cache vide.
    // Si une langue manque dans le jeu, prendre l'anglais plutot que la
    // langue du jeu, qui ne correspond peut-etre pas au menu.
    if (matched.empty()) matched = englishFallback;
    if (!matched.empty()) { g_icnLangName = matched; g_icnLangIdx = selectedLanguage; }
}

// Texte AFFICHE en jeu (traduit) d'un item : un champ de InventoryStackView
// (Name, Description) donne un TERME de localisation, que I2 traduit.
// rawFallback : renvoyer le terme brut si la traduction echoue (utile pour un
// nom, inutile pour une description "item_desc_xxx").
static std::string IcnResolveViewText(const std::string& id, size_t off, bool rawFallback) {
    if (!IcnEnsureStackDict()) return "";
    void* s = (void*)Il2CppString::Create(id.c_str());
    if (!s) return "";
    void* outView = nullptr;
    void* params[2] = { s, &outView };
    bool  ok = false;
    void* r = Il2CppInvokeSafeRet(g_icnStackDict, oxorany("TryGetValue"), 2, params, &ok);
    if (!ok || !IcnUnboxBool(r)) return "";
    if (!outView || (uintptr_t)outView < 0x10000) return "";

    void* term = *(void**)((char*)outView + off);
    if (!term || (uintptr_t)term < 0x10000) return "";
    std::string raw = IcnReadStrU8(term);
    if (!mfn_i2tr) return rawFallback ? raw : std::string();
    // overrideLanguage = langue du MENU (sinon le jeu impose la sienne et on
    // se retrouve avec un menu anglais et des noms francais).
    void* lang = nullptr;
    if (!g_icnLangName.empty()) lang = (void*)Il2CppString::Create(g_icnLangName.c_str());
    // GetTranslation(term, FixForRTL, maxLineLenRTL, ignoreRTLnumbers,
    //                applyParameters, root, overrideLanguage, allowLocalizedParams)
    void* tr = mfn_i2tr(term, true, 0, true, false, nullptr, lang, true, mi_i2tr);
    std::string out = IcnReadStrU8(tr);
    if (out.empty() || out == raw) return rawFallback ? raw : std::string();
    return out;
}
static std::string IcnResolveDisplayName(const std::string& id) {
    return IcnResolveViewText(id, g_icnOffStackName, true);
}
// Retire les balises de texte riche Unity (<color=..>, <b>...).
static std::string IcnStripRichText(const std::string& in) {
    std::string out; out.reserve(in.size());
    bool tag = false;
    for (char ch : in) {
        if (ch == '<') { tag = true; continue; }
        if (tag) { if (ch == '>') tag = false; continue; }
        out += ch;
    }
    return out;
}
static std::string IcnResolveDescription(const std::string& id) {
    return IcnStripRichText(IcnResolveViewText(id, g_icnOffStackDesc, false));
}

// Traduit un TERME I2 quelconque (titres de perks...) dans la langue du menu.
// THREAD DU JEU. "" si pas de traduction (terme inconnu = renvoye tel quel par I2).
std::string IcnTranslateTerm(const std::string& term) {
    if (term.empty()) return "";
    IcnResolve();                                    // no-op apres le 1er appel
    if (!mfn_i2tr) return "";
    void* t = (void*)Il2CppString::Create(term.c_str());
    if (!t) return "";
    void* lang = nullptr;
    if (!g_icnLangName.empty()) lang = (void*)Il2CppString::Create(g_icnLangName.c_str());
    void* tr = mfn_i2tr(t, true, 0, true, false, nullptr, lang, true, mi_i2tr);
    const std::string out = IcnStripRichText(IcnReadStrU8(tr));
    return (out == term) ? std::string() : out;
}

// Nom d'icone d'UN item, lu directement dans le dictionnaire du jeu.
// Chaine vide = pas d'entree pour cet id.
static std::string IcnIconNameFromDict(const std::string& id) {
    if (!IcnEnsureViewDict()) return "";
    void* s = (void*)Il2CppString::Create(id.c_str());
    if (!s) return "";
    void* outDesc = nullptr;
    void* params[2] = { s, &outDesc };          // (key, out value)
    bool  ok = false;
    void* r = Il2CppInvokeSafeRet(g_icnViewDict, oxorany("TryGetValue"), 2, params, &ok);
    if (!ok || !IcnUnboxBool(r)) return "";
    if (!outDesc || (uintptr_t)outDesc < 0x10000) return "";
    return IcnReadStr(*(void**)((char*)outDesc + g_icnOffIcon));
}

// LoadManager via GameManager.Instance (champ statique) ; repli heap-walk.
static bool IcnEnsureLoadManager() {
    if (g_icnLoadMgr) return true;
    const char* MG = g_icnImgMgr.empty() ? oxorany("Client.dll") : g_icnImgMgr.c_str();
    void* gm = nullptr;
    Il2CppGetStaticFieldValue(MG, oxorany("Assets.Core.Manager"), oxorany("GameManager"), oxorany("Instance"), &gm);
    if (gm && (uintptr_t)gm > 0x10000 && mfn_getLoadMgr) {
        void* lm = mfn_getLoadMgr(gm, mi_getLoadMgr);
        if (lm && (uintptr_t)lm > 0x10000) { g_icnLoadMgr = lm; return true; }
    }
    std::vector<void*> r = Il2CppFindObjects(MG, oxorany("Assets.Core.Manager"), oxorany("LoadManager"));
    if (!r.empty() && r[0]) { g_icnLoadMgr = r[0]; return true; }
    return false;
}

// ─────────────────────────────────────────────────────────────────────
//  Readback d'un atlas (thread du jeu). Retourne le buffer CPU ou nullptr.
//  Coûteux → appelé au plus ICN_READBACK_BUDGET fois par tick.
// ─────────────────────────────────────────────────────────────────────
static IcnAtlasCpu* IcnGetAtlasCpu(void* tex, int aw, int ah, double now) {
    auto it = g_icnAtlas.find(tex);
    if (it != g_icnAtlas.end() && !it->second.rgba.empty()) {
        it->second.lastUse = now;
        return &it->second;
    }
    if (aw <= 0 || ah <= 0 || aw > ICN_MAX_ATLAS_DIM || ah > ICN_MAX_ATLAS_DIM) return nullptr;

    void* px = nullptr;                        // Color32[] (peut rester nullptr)
    bool  ok = false;

    // Chemin rapide : atlas déjà lisible côté CPU.
    void* rd = Il2CppInvokeSafeRet(tex, oxorany("get_isReadable"), 0, nullptr, &ok);
    bool readable = ok && IcnUnboxBool(rd);

    if (readable) {
        px = Il2CppInvokeSafeRet(tex, oxorany("GetPixels32"), 0, nullptr, &ok);
        if (!ok) px = nullptr;
    }

    // Chemin readback : Blit vers RenderTexture temporaire puis ReadPixels.
    if (!px) {
        if (!sfn_getTemp || !sfn_blit || !sfn_setActive || !mfn_tex2dCtor) return nullptr;
        void* rt = sfn_getTemp(aw, ah, 0, mi_getTemp);
        if (!rt) return nullptr;
        void* prev = sfn_getActive ? sfn_getActive(mi_getActive) : nullptr;
        sfn_blit(tex, rt, mi_blit);
        sfn_setActive(rt, mi_setActive);

        void* t2d = Il2CppCreateClassInstance((const char*)g_icnImgU, oxorany("UnityEngine"), oxorany("Texture2D"));
        if (t2d) {
            mfn_tex2dCtor(t2d, aw, ah, mi_tex2dCtor);   // RGBA32, mipChain par défaut
            IcnRect src{ 0.0f, 0.0f, (float)aw, (float)ah };
            int zero = 0;
            void* rp[3] = { &src, &zero, &zero };
            Il2CppInvokeSafeRet(t2d, oxorany("ReadPixels"), 3, rp, &ok);
            Il2CppInvokeSafeRet(t2d, oxorany("Apply"), 0, nullptr, &ok);
            px = Il2CppInvokeSafeRet(t2d, oxorany("GetPixels32"), 0, nullptr, &ok);
            if (!ok) px = nullptr;
        }

        sfn_setActive(prev, mi_setActive);              // restaure la cible active
        if (sfn_relTemp) sfn_relTemp(rt, mi_relTemp);
    }

    if (!px) return nullptr;

    // Color32[] : ABI il2cpp -> length @0x18, données @0x20 (4 octets/px RGBA).
    int n = *(int*)((char*)px + 0x18);
    if (n != aw * ah) return nullptr;                   // incohérence : on abandonne
    const uint8_t* srcpx = (const uint8_t*)px + 0x20;

    IcnAtlasCpu& a = g_icnAtlas[tex];
    a.w = aw; a.h = ah; a.lastUse = now;
    a.rgba.assign(srcpx, srcpx + (size_t)aw * ah * 4);
    return &a;
}

// Résout un item : sprite -> texture -> crop du sous-rect -> pixels RGBA.
// budgetReadback est décrémenté uniquement si un NOUVEL atlas est lu.
static void IcnResolveItem(const std::string& id, int& budgetReadback, double now) {
    // Nom de sprite, par ordre de fiabilite :
    //   1) dictionnaire du jeu (canonique, a la demande, couvre TOUS les items)
    //   2) carte issue du heap-walk (snapshot partiel : ~179 items)
    //   3) l'id lui-meme (convention frequente)
    std::string icon;
    bool guessed = false;
    if (IcnIsSpriteKey(id)) {
        // Cle "sprite direct" (pets, chats) : le nom du sprite est deja connu
        // (lu dans les descriptions du jeu) ou suppose (abandon rapide).
        icon = id.substr(1);
        guessed = (id[0] == ICN_KEY_GUESS);
    } else {
        // 1) InventoryStackViews : la source du jeu SOLO, couvre tout le catalogue.
        icon = IcnSpriteFromStackViews(id);
        // 2) Sync (coop/Metro) : ne couvre que ~179 items.
        if (icon.empty()) icon = IcnIconNameFromDict(id);
        if (icon.empty()) {
            std::lock_guard<std::mutex> lk(g_icnMtx);
            auto f = g_icnIdIcon.find(id);
            if (f != g_icnIdIcon.end()) icon = f->second;
        }
        // Aucun nom d'icone connu. MESURE (logcat) : la convention "sprite == id"
        // est FAUSSE (247 tentatives, 247 echecs) et le jeu ne materialise les
        // descriptions de vue qu'a la demande. Retenter 60 fois est donc du pur
        // gaspillage (CPU + spam) : on essaie l'id quelques fois seulement, au cas
        // ou la description arriverait plus tard, puis on abandonne proprement.
        if (icon.empty()) {
            g_icnDiagNoName++;
            icon = id;
            guessed = true;
        }
    }
    if (icon.empty()) { std::lock_guard<std::mutex> lk(g_icnMtx); g_icnItem[id].state = ICN_FAILED; return; }
    auto fail = [&](int st){ std::lock_guard<std::mutex> lk(g_icnMtx);
                             auto& e = g_icnItem[id]; e.state = st; };

    if (!mfn_getSprite || !g_icnLoadMgr) return;        // pas prêt : reste PENDING
    void* str = (void*)Il2CppString::Create(icon.c_str());
    if (!str) return;
    void* sprite = mfn_getSprite(g_icnLoadMgr, str, mi_getSprite);
    if (!sprite || (uintptr_t)sprite < 0x10000) {
        // Atlas pas encore resident. On DECLENCHE son chargement (async) une
        // fois, puis on retente periodiquement (pas a chaque frame !).
        bool kick = false;
        {
            std::lock_guard<std::mutex> lk(g_icnMtx);
            IcnItem& e = g_icnItem[id];
            if (!e.kicked) { e.kicked = true; kick = true; }
            e.nextTry = g_icnTick + ICN_RETRY_TICKS;
            // Nom devine (= id) : quelques essais suffisent. Nom REEL issu du
            // jeu : on insiste, l'atlas peut encore arriver.
            int cap = guessed ? ICN_TRY_CAP_GUESS : ICN_TRY_CAP;
            if (++e.tries >= cap) { e.state = ICN_FAILED; g_icnDiagSprNull++; }
        }
        if (kick && mfn_getSpriteAsync)
            mfn_getSpriteAsync(g_icnLoadMgr, str, mi_getSpriteAsync);
        return;
    }

    if (!mfn_getTexture) { fail(ICN_FAILED); return; }
    void* tex = mfn_getTexture(sprite, mi_getTexture);
    if (!tex || (uintptr_t)tex < 0x10000) { g_icnDiagTexNull++; fail(ICN_FAILED); return; }

    bool ok = false;
    int aw = IcnUnboxInt(Il2CppInvokeSafeRet(tex, oxorany("get_width"),  0, nullptr, &ok));
    int ah = IcnUnboxInt(Il2CppInvokeSafeRet(tex, oxorany("get_height"), 0, nullptr, &ok));
    IcnRect rc{0,0,0,0};
    IcnUnboxRect(Il2CppInvokeSafeRet(sprite, oxorany("get_textureRect"), 0, nullptr, &ok), &rc);
    if (aw <= 0 || ah <= 0 || rc.w < 1.0f || rc.h < 1.0f) { fail(ICN_FAILED); return; }

    // Atlas déjà en cache ? sinon readback (compte sur le budget).
    bool freshAtlas = (g_icnAtlas.find(tex) == g_icnAtlas.end());
    if (freshAtlas && budgetReadback <= 0) return;      // reste PENDING, prochain tick
    IcnAtlasCpu* atlas = IcnGetAtlasCpu(tex, aw, ah, now);
    if (freshAtlas) budgetReadback--;
    if (!atlas) {                                        // readback échoué
        std::lock_guard<std::mutex> lk(g_icnMtx);
        auto& e = g_icnItem[id];
        e.nextTry = g_icnTick + ICN_RETRY_TICKS;
        if (++e.tries >= ICN_TRY_CAP) { e.state = ICN_FAILED; g_icnDiagReadFail++; }
        return;
    }

    // Découpe du sous-rect (repère Unity bas->haut) en RGBA top-down (GL/ImGui).
    int rx = (int)(rc.x + 0.5f), ry = (int)(rc.y + 0.5f);
    int rw = (int)(rc.w + 0.5f), rh = (int)(rc.h + 0.5f);
    if (rx < 0) rx = 0; if (ry < 0) ry = 0;
    if (rx + rw > aw) rw = aw - rx;
    if (ry + rh > ah) rh = ah - ry;
    if (rw < 1 || rh < 1) { fail(ICN_FAILED); return; }

    std::vector<uint8_t> out((size_t)rw * rh * 4);
    const uint8_t* base = atlas->rgba.data();
    for (int oy = 0; oy < rh; oy++) {
        // ligne de sortie oy (haut) = ligne atlas (ry + rh-1-oy) (flip V)
        int ar = ry + (rh - 1 - oy);
        const uint8_t* srow = base + ((size_t)ar * aw + rx) * 4;
        memcpy(out.data() + (size_t)oy * rw * 4, srow, (size_t)rw * 4);
    }

    {
        std::lock_guard<std::mutex> lk(g_icnMtx);
        IcnItem& e = g_icnItem[id];
        e.w = rw; e.h = rh; e.rgba.swap(out); e.state = ICN_CPUREADY;
        g_icnDiagOk++;
    }
    // Trace du couple (id, nom de sprite) qui MARCHE : c'est ce qui permet
    // d'identifier la convention de nommage reelle du jeu.
}

static void IcnFreeStaleAtlases(double now) {
    for (auto it = g_icnAtlas.begin(); it != g_icnAtlas.end(); ) {
        if (now - it->second.lastUse > ICN_ATLAS_TTL) it = g_icnAtlas.erase(it);
        else ++it;
    }
}

// ── TICK game-thread (appelé depuis new_GameManagerUpdate) ──
void ItemIconsGameTick() {
    // Liste des items en attente (copie courte sous verrou, traitement hors verrou).
    // Tant que RIEN n'est demandé (aucune icône affichée), on sort AVANT tout
    // scan lourd : pas de heap-walk, pas de readback → zéro coût au boot / hors page.
    g_icnTick++;

    // ── Noms affiches : resolution legere (pas de GPU), en lot ──
    // Se fait meme si l'icone echoue : un item sans icone doit quand meme
    // afficher son vrai nom.
    {
        // Invalider AVANT de construire la liste de travail. L'ancien ordre
        // invalidait apres la collecte : les noms de la langue precedente
        // restaient affiches une frame (et parfois plus si la liste etait
        // vide). Cette version relance les noms et descriptions de la langue
        // du menu dans le meme tick.
        if (g_icnResolved && g_icnLastInvalidatedLang != selectedLanguage) {
            g_icnLastInvalidatedLang = selectedLanguage;
            std::lock_guard<std::mutex> lk(g_icnMtx);
            for (auto& kv : g_icnItem) {
                if (IcnIsSpriteKey(kv.first)) continue;
                kv.second.name.clear(); kv.second.nameDone = false;
                kv.second.desc.clear(); kv.second.descDone = false;
            }
            g_icnNameVer++;  // force aussi la recherche/liste a se re-filtrer
        }
        std::vector<std::string> needName, needDesc;
        {
            std::lock_guard<std::mutex> lk(g_icnMtx);
            for (auto& kv : g_icnItem) {
                if (IcnIsSpriteKey(kv.first)) continue;   // un sprite n'a ni nom ni description d'item
                if (!kv.second.nameDone && (int)needName.size() < ICN_NAME_BUDGET) needName.push_back(kv.first);
                // Descriptions : seulement celles affichees (fiche), 4 par tick.
                if (kv.second.descWant && !kv.second.descDone && needDesc.size() < 4) needDesc.push_back(kv.first);
            }
        }
        if (!needName.empty() || !needDesc.empty()) IcnResolve();   // no-op apres le 1er appel
        // Au premier appel, IcnResolve vient juste d'etre termine. Calculer
        // maintenant le nom I2 exact de la langue du menu avant les premieres
        // traductions, sans invalider un cache encore vide.
        if (g_icnResolved && g_icnLangIdx != selectedLanguage) {
            IcnResolveLanguage();
        }
        if (!needDesc.empty() && g_icnResolved && g_icnLangIdx == selectedLanguage) {
            for (const std::string& did : needDesc) {
                std::string ds = IcnResolveDescription(did);
                std::lock_guard<std::mutex> lk(g_icnMtx);
                IcnItem& e = g_icnItem[did];
                e.desc = ds;
                e.descDone = true;          // meme vide : pas de nouvel essai en boucle
            }
        }
        if (!needName.empty() && g_icnResolved && g_icnLangIdx == selectedLanguage) {
            for (const std::string& nid : needName) {
                std::string nm = IcnResolveDisplayName(nid);
                std::lock_guard<std::mutex> lk(g_icnMtx);
                IcnItem& e = g_icnItem[nid];
                e.name = nm;
                e.nameDone = true;          // meme vide : on ne re-tente pas en boucle
                if (!nm.empty()) g_icnNameVer++;
            }
        }
    }

    std::vector<std::string> todo;
    {
        std::lock_guard<std::mutex> lk(g_icnMtx);
        for (auto& kv : g_icnItem) {
            // nextTry : un item qui vient d'echouer n'est PAS retente a la frame
            // suivante (l'atlas async a besoin de temps pour arriver).
            if (kv.second.state == ICN_PENDING && g_icnTick >= kv.second.nextTry) {
                todo.push_back(kv.first);
                if ((int)todo.size() >= ICN_SCAN_CAP) break;
            }
        }
    }
    if (todo.empty()) return;

    IcnResolve();
    if (!g_icnResolved) return;
    // La carte issue du heap-walk n'est plus qu'un COMPLEMENT : la source
    // principale est le dictionnaire du jeu, interroge item par item. On ne
    // bloque donc PLUS la resolution si elle n'est pas prete (c'est ce qui
    // laissait les icones en "loading" indefiniment).
    IcnBuildIconMap();
    if (!IcnEnsureLoadManager()) return;

    double now = (double)clock() / (double)CLOCKS_PER_SEC;
    int budget = ICN_READBACK_BUDGET;
    for (const std::string& id : todo) {
        IcnResolveItem(id, budget, now);
        // On continue même budget épuisé : les crops depuis un atlas déjà en
        // cache sont bon marché ; seuls les NOUVEAUX atlas sont plafonnés.
    }
    IcnFreeStaleAtlases(now);
}

// ─────────────────────────────────────────────────────────────────────
//  Rendu (thread de rendu — contexte GL courant)
// ─────────────────────────────────────────────────────────────────────
static unsigned int IcnUploadGL(const uint8_t* rgba, int w, int h) {
    GLuint t = 0;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
#if defined(GL_UNPACK_ROW_LENGTH) && !defined(__EMSCRIPTEN__)
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
#endif
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    return t;
}

// Fond + arc de chargement dessines dans un rectangle (palette ZUKE BR).
static void IcnPlaceholderAt(ImDrawList* dl, ImVec2 p, ImVec2 size, bool failed) {
    ImU32 bg = failed ? IM_COL32(34, 14, 19, 150) : IM_COL32(48, 18, 25, 170);
    dl->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y), bg, 4.0f);
    dl->AddRect(p, ImVec2(p.x + size.x, p.y + size.y), IM_COL32(150, 22, 30, 90), 4.0f);
    if (!failed) {
        // petit arc animé (chargement)
        float t = (float)ImGui::GetTime() * 3.0f;
        ImVec2 c(p.x + size.x * 0.5f, p.y + size.y * 0.5f);
        float r = size.x * 0.28f;
        dl->PathClear();
        dl->PathArcTo(c, r, t, t + IM_PI * 1.3f, 16);
        dl->PathStroke(IM_COL32(255, 90, 95, 170), 0, 2.0f);
    }
}

// Placeholder tant que l'icône n'est pas prête (aucun texte en dur).
static void IcnPlaceholder(ImVec2 size, bool failed) {
    IcnPlaceholderAt(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), size, failed);
    ImGui::Dummy(size);
}

// Texture GL d'une cle (item ou sprite direct) : demande la resolution, fait
// l'upload GL des que les pixels sont prets. Retourne 0 tant que ce n'est pas
// pret ; *stOut = etat ICN_*. Thread de rendu uniquement.
static unsigned int IcnTextureForKey(const std::string& key, int* stOut) {
    unsigned int gl = 0; int st = ICN_NONE, w = 0, h = 0;
    std::vector<uint8_t> toUpload;
    {
        std::lock_guard<std::mutex> lk(g_icnMtx);
        IcnItem& e = g_icnItem[key];
        if (e.state == ICN_NONE) {
            e.state = ICN_PENDING; e.tries = 0;
            if (IcnIsSpriteKey(key)) e.nameDone = true;            // pas de nom d'item a resoudre
        }
        st = e.state; gl = e.gl; w = e.w; h = e.h;
        if (st == ICN_CPUREADY && e.gl == 0) toUpload.swap(e.rgba);   // on prend les pixels
    }

    if (!toUpload.empty() && w > 0 && h > 0) {
        unsigned int t = IcnUploadGL(toUpload.data(), w, h);
        std::lock_guard<std::mutex> lk(g_icnMtx);
        IcnItem& e = g_icnItem[key];
        e.gl = t; e.state = ICN_GLREADY;
        gl = t; st = ICN_GLREADY;
    }
    if (stOut) *stOut = st;
    return (st == ICN_GLREADY) ? gl : 0;
}

// API PUBLIQUE : dessine l'icône de l'item `id` (taille `size`).
// À appeler depuis n'importe quel Draw (thread de rendu).
void IcnDrawItemIcon(const std::string& id, ImVec2 size) {
    int st = ICN_NONE;
    const unsigned int gl = IcnTextureForKey(id, &st);
    if (gl) ImGui::Image((ImTextureID)(intptr_t)gl, size);
    else    IcnPlaceholder(size, st == ICN_FAILED);
}

// API PUBLIQUE : icone par NOM DE SPRITE (pets, chats...). Meme pipeline que
// les items : LoadManager.GetSprite(nom) -> atlas -> decoupe -> texture GL.
//   guess = true : nom SUPPOSE -> quelques essais puis ICN_FAILED (l'appelant
//   peut alors utiliser un repli). Retourne la texture (0 si pas prete).
ImTextureID IcnSpriteTexture(const std::string& sprite, bool guess, int* state) {
    if (sprite.empty()) { if (state) *state = ICN_FAILED; return (ImTextureID)0; }
    const std::string key = std::string(1, guess ? ICN_KEY_GUESS : ICN_KEY_SPRITE) + sprite;
    return (ImTextureID)(intptr_t)IcnTextureForKey(key, state);
}

// Nom affiche en jeu (traduit) d'un item. Chaine vide tant qu'il n'est pas
// resolu (le tick s'en charge) ou si le jeu n'en fournit pas.
// Demande implicitement la resolution : un simple appel suffit.
std::string IcnItemName(const std::string& id) {
    std::lock_guard<std::mutex> lk(g_icnMtx);
    IcnItem& e = g_icnItem[id];          // cree l'entree -> le tick resoudra le nom
    return e.name;
}

// Libelle pret a afficher : le nom traduit si disponible, sinon l'id.
// Nom deja resolu, SANS creer d'entree. Indispensable pour filtrer : passer
// par IcnItemName() insererait une demande pour chacun des ~2600 items a
// chaque frappe, et declencherait la resolution de tout le catalogue.
int IcnNameVersion() { return g_icnNameVer.load(std::memory_order_relaxed); }

std::string IcnItemNamePeek(const std::string& id) {
    std::lock_guard<std::mutex> lk(g_icnMtx);
    auto it = g_icnItem.find(id);
    return (it == g_icnItem.end()) ? std::string() : it->second.name;
}

// Demande la resolution des NOMS d'une liste d'ids (sans icone). Le tick les
// traite par lots ; c'est leger (aucun GPU) et ca rend la recherche par nom
// exhaustive au lieu de ne trouver que les items deja affiches.
void IcnRequestNames(const std::vector<std::string>& ids) {
    std::lock_guard<std::mutex> lk(g_icnMtx);
    for (const std::string& id : ids) {
        auto it = g_icnItem.find(id);
        if (it == g_icnItem.end()) g_icnItem[id];   // cree l'entree : nameDone=false
    }
}

// Description traduite d'un item (fiche). Chaine vide tant qu'elle n'est pas
// resolue ou si le jeu n'en a pas. Un appel suffit a la demander.
std::string IcnItemDesc(const std::string& id) {
    if (id.empty() || IcnIsSpriteKey(id)) return "";
    std::lock_guard<std::mutex> lk(g_icnMtx);
    IcnItem& e = g_icnItem[id];
    e.descWant = true;
    return e.desc;
}

std::string IcnItemLabel(const std::string& id) {
    std::string n = IcnItemName(id);
    return n.empty() ? id : n;
}

