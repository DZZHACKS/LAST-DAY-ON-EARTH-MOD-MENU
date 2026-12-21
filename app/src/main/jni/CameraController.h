#pragma once
// =====================================================================
//  CameraController.h — camera de location (CameraSystemController) :
//  presets (dont 1re et 3e personne), distance / hauteur / angles, FOV,
//  brouillard, camera au DOIGT DROIT (le gauche garde le joystick) et
//  camera libre.
//
//  Tout s'applique sur le THREAD DU JEU, autour de
//  CameraSystemController.Update (hook new_camera, Hooks.h) :
//    CamBeforeUpdate : ecrit nos valeurs dans CameraParams ; le jeu calcule
//                      ensuite SA camera avec (suivi, collisions, lissage) ;
//    CamAfterUpdate  : FOV et near-clip de la Camera Unity, brouillard
//                      (SunLightSystem.SetFogEnabled).
//  Le menu (thread GL) ne fait que modifier g_cam et poser des demandes.
//
//  Doigts : lecture du TouchController DU JEU (Assets.Core.Game.Battle.Touch,
//  _touchInfos : depart / derniere position / phase / "commence sur l'UI").
//  Doigt camera = doigt pose sur la MOITIE DROITE de l'ecran et PAS sur un
//  bouton. Le joystick (moitie gauche) et les boutons restent au jeu : rien
//  n'est consomme, on lit seulement.
//
//  Tout est resolu par NOM (champs + methodes). Si une resolution echoue,
//  la fonction concernee est simplement desactivee (aucun offset en dur).
//  Camera = rendu local uniquement : rien n'est envoye au serveur.
// =====================================================================

#include <atomic>
#include <cmath>
#include <time.h>
#include <unordered_map>

enum { CAMP_CUSTOM = -1, CAMP_DEFAULT = 0, CAMP_COMBAT, CAMP_CINEMATIC, CAMP_WIDE,
       CAMP_THIRD, CAMP_FIRST, CAMP_USER, CAMP_COUNT };

// Reglages (menu + config). custom = false : la camera du jeu n'est pas
// touchee (preset Default) ; seul le doigt / la camera libre la decalent.
struct CamSettings {
    bool  custom    = false;
    bool  touchCam  = true;    // doigt droit = camera
    bool  freeCam   = false;   // le doigt DEPLACE la camera au lieu de la tourner
    bool  hideFog   = false;
    bool  autoReset = true;    // la camera revient seule apres 2,5 s sans doigt
    bool  dpadFix   = false;   // tourne la direction du joystick avec la camera
    bool  noShake   = false;   // coupe les tremblements de camera (coups, explosions)
    float preset    = (float)CAMP_DEFAULT;   // float : table de config
    float dist      = 25.0f;   // distance camera <-> point vise
    float height    = 0.0f;    // hauteur du point vise au-dessus du joueur (m)
    float pitch     = 55.0f;   // Angle X : 0 = horizontal, 89 = vue de dessus
    float yaw       = 45.0f;   // Angle Y : rotation autour du joueur
    float fov       = 60.0f;
    float smooth    = 0.5f;    // lissage du doigt (0 = direct)
    float rotSpeed  = 1.0f;    // sensibilite du doigt
};
static CamSettings g_cam;

// Preset utilisateur ("Save Preset"), sauve dans la config.
struct CamUserPreset { float saved = 0.0f, dist = 25.0f, height = 0.0f, pitch = 55.0f, yaw = 45.0f, fov = 60.0f; };
static CamUserPreset g_camUser;

// Valeurs DU JEU, relues a chaque frame tant qu'on n'ecrit rien.
struct CamBase {
    bool  valid = false, offRel = false;
    float dist = 25.0f, pitch = 55.0f, yaw = 45.0f, fov = 60.0f;
    float offX = 0.0f, offY = 0.0f, offZ = 0.0f, minD = 1.0f, maxD = 60.0f;
};
static CamBase g_camBase;

enum { CAMREQ_NONE = 0, CAMREQ_CLEAR = 1 };
static std::atomic<int>       g_camReq{ CAMREQ_NONE };   // remise a zero doigt / camera libre
static std::atomic<bool>      g_camFogDirty{ true };
static std::atomic<bool>      g_camFinger{ false };      // doigt camera actif (affichage)
static std::atomic<long long> g_camSeenMs{ 0 };          // derniere frame de camera de location

static inline long long CamNowMs() {
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000LL + ts.tv_nsec / 1000000LL;
}
static inline float CamClamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float CamWrap(float a) { while (a > 180.0f) a -= 360.0f; while (a < -180.0f) a += 360.0f; return a; }

// Camera de location vue il y a moins de 1,5 s (sinon : carte du monde / menu).
static inline bool CamInLocation() { return CamNowMs() - g_camSeenMs.load() < 1500; }

// ── Resolution par nom (une fois, thread du jeu) ─────────────────────
struct CamOffs {
    bool   tried = false, ok = false, touchOk = false;
    size_t sysParams = 0, sysSmooth = 0, sysTarget = 0, sysCam = 0, sysSun = 0, sysShakeP = 0, sysShakeD = 0;
    size_t pFov = 0, pAx = 0, pAy = 0, pMax = 0, pMin = 0, pOff = 0, pOffRel = 0;
    size_t sunFog = 0;
    size_t tcInfos = 0, tiStart = 0, tiLast = 0, tiPhase = 0, tiOverUI = 0;
    void* (*tcInstance)(void*) = nullptr;
    int   (*scrW)(void*) = nullptr;
    int   (*scrH)(void*) = nullptr;
};
static CamOffs g_co;

static inline bool CamOk(size_t o) { return o != (size_t)-1 && o >= 0x10 && o < 0x1000; }
static inline bool CamPtr(void* p) { return p && (uintptr_t)p > 0x10000; }

static void CamResolve() {
    if (g_co.tried) return;
    g_co.tried = true;
    const char* IMG = "Client.dll";
    const char* NSC = "Assets.Core.Game.Battle.CameraSystem";
    g_co.sysParams = Il2CppGetFieldOffset(IMG, NSC, "CameraSystemController", "_cameraParams");
    g_co.sysSmooth = Il2CppGetFieldOffset(IMG, NSC, "CameraSystemController", "_smoothReductionTargetCameraParams");
    g_co.sysTarget = Il2CppGetFieldOffset(IMG, NSC, "CameraSystemController", "<TargetCameraDistance>k__BackingField");
    g_co.sysCam    = Il2CppGetFieldOffset(IMG, NSC, "CameraSystemController", "LocationCamera");
    g_co.sysSun    = Il2CppGetFieldOffset(IMG, NSC, "CameraSystemController", "SunLightSystem");
    g_co.sysShakeP = Il2CppGetFieldOffset(IMG, NSC, "CameraSystemController", "_shakePower");
    g_co.sysShakeD = Il2CppGetFieldOffset(IMG, NSC, "CameraSystemController", "_shakeDuration");
    g_co.pFov      = Il2CppGetFieldOffset(IMG, NSC, "CameraParams", "FieldOfView");
    g_co.pAx       = Il2CppGetFieldOffset(IMG, NSC, "CameraParams", "AngleX");
    g_co.pAy       = Il2CppGetFieldOffset(IMG, NSC, "CameraParams", "AngleY");
    g_co.pMax      = Il2CppGetFieldOffset(IMG, NSC, "CameraParams", "MaximumCameraDistance");
    g_co.pMin      = Il2CppGetFieldOffset(IMG, NSC, "CameraParams", "MinimumCameraDistance");
    g_co.pOff      = Il2CppGetFieldOffset(IMG, NSC, "CameraParams", "CameraOffsetPosition");
    g_co.pOffRel   = Il2CppGetFieldOffset(IMG, NSC, "CameraParams", "<IsOffsetRelativeToCharacter>k__BackingField");
    g_co.sunFog    = Il2CppGetFieldOffset(IMG, "Assets.Core.Game.Battle.Location.SunLight", "SunLightSystem", "_fogEnabled");
    g_co.ok = CamOk(g_co.sysParams) && CamOk(g_co.sysTarget) && CamOk(g_co.pFov) && CamOk(g_co.pAx) &&
              CamOk(g_co.pAy) && CamOk(g_co.pMax) && CamOk(g_co.pMin) && CamOk(g_co.pOff) && CamOk(g_co.pOffRel);

    // Doigts (optionnel : sans eux, presets / sliders marchent quand meme).
    const char* NST = "Assets.Core.Game.Battle.Touch";
    g_co.tcInfos   = Il2CppGetFieldOffset(IMG, NST, "TouchController", "_touchInfos");
    g_co.tiStart   = Il2CppGetFieldOffset(IMG, NST, "TouchInfo", "<StartPosition>k__BackingField");
    g_co.tiLast    = Il2CppGetFieldOffset(IMG, NST, "TouchInfo", "<LastPosition>k__BackingField");
    g_co.tiPhase   = Il2CppGetFieldOffset(IMG, NST, "TouchInfo", "_phase");
    g_co.tiOverUI  = Il2CppGetFieldOffset(IMG, NST, "TouchInfo", "_cachedOverUIState");
    g_co.tcInstance = (void* (*)(void*)) Il2CppGetMethodOffset(IMG, NST, "TouchController", "get_Instance", 0);
    g_co.scrW = (int (*)(void*)) Il2CppGetMethodOffset("UnityEngine.CoreModule.dll", "UnityEngine", "Screen", "get_width", 0);
    g_co.scrH = (int (*)(void*)) Il2CppGetMethodOffset("UnityEngine.CoreModule.dll", "UnityEngine", "Screen", "get_height", 0);
    g_co.touchOk = CamOk(g_co.tcInfos) && CamOk(g_co.tiStart) && CamOk(g_co.tiLast) && CamOk(g_co.tiPhase) &&
                   CamOk(g_co.tiOverUI) && g_co.tcInstance && g_co.scrW && g_co.scrH;
    if (!g_co.ok)      LOGW("Camera: CameraParams non resolu -> reglages camera desactives");
    if (!g_co.touchOk) LOGW("Camera: TouchController non resolu -> camera au doigt desactivee");
}

// ── Doigts ───────────────────────────────────────────────────────────
struct CamFinger { float sx, sy, lx, ly; bool cam, seen; };
static std::unordered_map<int, CamFinger> g_camFingers;

// Delta du doigt camera cette frame, en FRACTION de la hauteur d'ecran.
// *world = doigts actifs hors UI (2+ = pinch du jeu : on ne tourne pas).
static bool CamReadTouches(float* fx, float* fy, int* world) {
    *fx = *fy = 0.0f;
    *world = 0;
    if (!g_co.touchOk) return false;
    void* tc = g_co.tcInstance(nullptr);
    if (!CamPtr(tc)) return false;
    void* dict = *(void**)((char*)tc + g_co.tcInfos);
    if (!CamPtr(dict)) return false;
    void* entries = *(void**)((char*)dict + 0x18);       // Dictionary._entries
    int count = *(int*)((char*)dict + 0x20);              // Dictionary._count
    if (!CamPtr(entries) || count < 0 || count > 64) return false;
    const int len = *(int*)((char*)entries + 0x18);       // longueur du tableau il2cpp
    if (count > len) count = len;
    const float W = (float)g_co.scrW(nullptr), H = (float)g_co.scrH(nullptr);
    if (W < 16.0f || H < 16.0f) return false;

    for (auto& kv : g_camFingers) kv.second.seen = false;
    bool active = false;
    for (int i = 0; i < count; i++) {
        char* e = (char*)entries + 0x20 + (size_t)i * 0x18;   // Entry<int, ref> = 0x18
        if (*(int*)e < 0) continue;                            // slot libre
        const int id = *(int*)(e + 0x8);
        void* ti = *(void**)(e + 0x10);
        if (!CamPtr(ti)) continue;
        const int phase = *(int*)((char*)ti + g_co.tiPhase);  // 0 Began 1 Moved 2 Stationary 3 Ended 4 Canceled
        if (phase < 0 || phase > 2) continue;
        const float sx = *(float*)((char*)ti + g_co.tiStart), sy = *(float*)((char*)ti + g_co.tiStart + 4);
        const float lx = *(float*)((char*)ti + g_co.tiLast),  ly = *(float*)((char*)ti + g_co.tiLast + 4);
        const bool overUI = *(bool*)((char*)ti + g_co.tiOverUI);
        if (!overUI) (*world)++;
        auto it = g_camFingers.find(id);
        if (it == g_camFingers.end() || it->second.sx != sx || it->second.sy != sy) {
            // Nouveau toucher (ou id reutilise) : pas de delta a la 1re frame.
            CamFinger f;
            f.sx = sx; f.sy = sy; f.lx = lx; f.ly = ly; f.seen = true;
            f.cam = !overUI && sx > W * 0.45f;    // moitie droite, hors bouton
            g_camFingers[id] = f;
            active |= f.cam;
            continue;
        }
        CamFinger& f = it->second;
        f.seen = true;
        if (f.cam) {
            *fx += (lx - f.lx) / H;
            *fy += (ly - f.ly) / H;
            active = true;
        }
        f.lx = lx; f.ly = ly;
    }
    for (auto it = g_camFingers.begin(); it != g_camFingers.end(); ) {
        if (!it->second.seen) it = g_camFingers.erase(it); else ++it;
    }
    return active;
}

// ── Etat d'execution (thread du jeu) ─────────────────────────────────
static double g_camLastT = 0.0, g_camIdle = 0.0;
static float  g_camRtYaw = 0.0f, g_camRtPitch = 0.0f, g_camRtPanX = 0.0f, g_camRtPanZ = 0.0f;   // cibles du doigt
static float  g_camApYaw = 0.0f, g_camApPitch = 0.0f, g_camApPanX = 0.0f, g_camApPanZ = 0.0f;   // appliquees (lissees)
static bool   g_camWrote = false;       // nos valeurs sont dans CameraParams
static float  g_camLastDist = -1.0f;    // derniere distance ecrite (pinch)
static float  g_camYawDelta = 0.0f;     // pour le joystick (dpadFix)
static void*  g_camLastCam = nullptr;
static bool   g_camFovSet = false, g_camNearSet = false;
static float  g_camNearOrig = 0.3f;
static int    g_camFogOrig = -1;        // etat du brouillard avant "Hide Fog" (-1 = inconnu)
static int    g_camFrame = 0;

// Ce qu'on a ecrit a la frame precedente (detection d'un changement de mode
// de camera par le jeu : batiment, vehicule...).
struct CamWritten { float pitch, yaw, fov, ox, oy, oz, minD, maxD; };
static CamWritten g_camW;

static void CamCapture(void* p, float dist) {
    CamBase& b = g_camBase;
    b.pitch = *(float*)((char*)p + g_co.pAx);
    b.yaw   = *(float*)((char*)p + g_co.pAy);
    b.fov   = *(float*)((char*)p + g_co.pFov);
    b.minD  = *(float*)((char*)p + g_co.pMin);
    b.maxD  = *(float*)((char*)p + g_co.pMax);
    b.offX  = *(float*)((char*)p + g_co.pOff);
    b.offY  = *(float*)((char*)p + g_co.pOff + 4);
    b.offZ  = *(float*)((char*)p + g_co.pOff + 8);
    b.offRel = *(bool*)((char*)p + g_co.pOffRel);
    b.dist  = dist;
    b.valid = true;
}

static void CamWriteParams(void* p, float pitch, float yaw, float fov, float ox, float oy, float oz,
                           bool worldOffset, float minD, float maxD) {
    *(float*)((char*)p + g_co.pAx)  = pitch;
    *(float*)((char*)p + g_co.pAy)  = yaw;
    *(float*)((char*)p + g_co.pFov) = fov;
    *(float*)((char*)p + g_co.pOff)     = ox;
    *(float*)((char*)p + g_co.pOff + 4) = oy;
    *(float*)((char*)p + g_co.pOff + 8) = oz;
    if (worldOffset) *(bool*)((char*)p + g_co.pOffRel) = false;   // camera libre : decalage en coordonnees monde
    *(float*)((char*)p + g_co.pMin) = minD;
    *(float*)((char*)p + g_co.pMax) = maxD;
}

static void CamRestore(void* sys, void* p) {
    const CamBase& b = g_camBase;
    if (!b.valid) return;
    CamWriteParams(p, b.pitch, b.yaw, b.fov, b.offX, b.offY, b.offZ, false, b.minD, b.maxD);
    *(bool*)((char*)p + g_co.pOffRel) = b.offRel;
    if (CamOk(g_co.sysSmooth)) {
        void* sp = *(void**)((char*)sys + g_co.sysSmooth);
        if (CamPtr(sp) && sp != p) {
            CamWriteParams(sp, b.pitch, b.yaw, b.fov, b.offX, b.offY, b.offZ, false, b.minD, b.maxD);
            *(bool*)((char*)sp + g_co.pOffRel) = b.offRel;
        }
    }
    if (g_camLastDist > 0.0f) *(float*)((char*)sys + g_co.sysTarget) = b.dist;
    g_camLastDist = -1.0f;
}

// Avant CameraSystemController.Update (thread du jeu).
void CamBeforeUpdate(void* sys) {
    CamResolve();
    if (!g_co.ok || !CamPtr(sys)) return;
    g_camSeenMs = CamNowMs();
    void* p = *(void**)((char*)sys + g_co.sysParams);
    if (!CamPtr(p)) return;
    float* tgtDist = (float*)((char*)sys + g_co.sysTarget);

    // Sans tremblement : duree / puissance du shake remises a zero avant que
    // UpdateShake ne les utilise (Shake() du jeu les relance a chaque coup).
    if (g_cam.noShake && CamOk(g_co.sysShakeP) && CamOk(g_co.sysShakeD)) {
        *(float*)((char*)sys + g_co.sysShakeP) = 0.0f;
        *(float*)((char*)sys + g_co.sysShakeD) = 0.0f;
    }

    const double now = (double)CamNowMs() / 1000.0;
    const float dt = g_camLastT > 0.0 ? CamClamp((float)(now - g_camLastT), 0.0f, 0.1f) : 0.016f;
    g_camLastT = now;

    if (g_camReq.exchange(CAMREQ_NONE) == CAMREQ_CLEAR) {
        g_camRtYaw = g_camRtPitch = g_camRtPanX = g_camRtPanZ = 0.0f;
        g_camApYaw = g_camApPitch = g_camApPanX = g_camApPanZ = 0.0f;
        g_camFingers.clear();
    }
    if (!g_camWrote) {
        CamCapture(p, *tgtDist);                  // valeurs du jeu tant qu'on n'ecrit rien
    } else {
        // Le jeu a reecrit CameraParams (changement de mode : batiment,
        // vehicule...) -> ces valeurs deviennent la nouvelle base, sinon on
        // restaurerait plus tard celles de l'ancien mode.
        // Champ par champ : seul ce que le jeu a change devient la base
        // (ex. set_PitchAngle du mode construction ne touche que l'angle X).
        CamBase& cb = g_camBase;
        const float ax = *(float*)((char*)p + g_co.pAx),  ay = *(float*)((char*)p + g_co.pAy);
        const float fv = *(float*)((char*)p + g_co.pFov);
        const float ox = *(float*)((char*)p + g_co.pOff), oy = *(float*)((char*)p + g_co.pOff + 4);
        const float oz = *(float*)((char*)p + g_co.pOff + 8);
        const float mn = *(float*)((char*)p + g_co.pMin), mx = *(float*)((char*)p + g_co.pMax);
        if (fabsf(ax - g_camW.pitch) > 0.01f)  cb.pitch = ax;
        if (fabsf(ay - g_camW.yaw)   > 0.01f)  cb.yaw   = ay;
        if (fabsf(fv - g_camW.fov)   > 0.01f)  cb.fov   = fv;
        if (fabsf(ox - g_camW.ox)    > 0.001f) cb.offX  = ox;
        if (fabsf(oy - g_camW.oy)    > 0.001f) cb.offY  = oy;
        if (fabsf(oz - g_camW.oz)    > 0.001f) cb.offZ  = oz;
        if (fabsf(mn - g_camW.minD)  > 0.001f) cb.minD  = mn;
        if (fabsf(mx - g_camW.maxD)  > 0.001f) cb.maxD  = mx;
    }

    // ── Doigt droit : rotation (ou deplacement en camera libre) ──
    float fx = 0.0f, fy = 0.0f;
    int world = 0;
    const bool finger = g_cam.touchCam && CamReadTouches(&fx, &fy, &world);
    const bool pinch = world >= 2;
    const float curDist = g_cam.custom ? g_cam.dist : *tgtDist;
    if (finger && !pinch) {
        const float k = CamClamp(g_cam.rotSpeed, 0.1f, 3.0f);
        if (g_cam.freeCam) {
            // "Attraper le sol" : le decor suit le doigt. Echelle ~ distance.
            const float m = fmaxf(curDist, 6.0f) * 1.6f * k;
            const float r = (g_cam.custom ? g_cam.yaw : g_camBase.yaw) + g_camApYaw;
            const float yr = r * 0.0174533f;
            const float rx = cosf(yr), rz = -sinf(yr), fwx = sinf(yr), fwz = cosf(yr);
            g_camRtPanX -= (rx * fx + fwx * fy) * m;
            g_camRtPanZ -= (rz * fx + fwz * fy) * m;
            const float len = sqrtf(g_camRtPanX * g_camRtPanX + g_camRtPanZ * g_camRtPanZ);
            if (len > 80.0f) { g_camRtPanX *= 80.0f / len; g_camRtPanZ *= 80.0f / len; }
        } else {
            g_camRtYaw   = CamWrap(g_camRtYaw + fx * 180.0f * k);
            g_camRtPitch = g_camRtPitch - fy * 120.0f * k;   // doigt vers le haut = regarder plus haut
        }
        g_camIdle = 0.0;
    } else {
        g_camIdle += dt;
    }
    g_camFinger = finger && !pinch;
    if (!g_cam.freeCam && (fabsf(g_camRtPanX) > 0.0f || fabsf(g_camRtPanZ) > 0.0f) && !finger) {
        g_camRtPanX = g_camRtPanZ = 0.0f;             // camera libre coupee : retour sur le joueur
    }
    if (g_cam.autoReset && g_camIdle > 2.5) {         // retour automatique en douceur
        const float d = 1.0f - expf(-3.0f * dt);
        g_camRtYaw -= g_camRtYaw * d; g_camRtPitch -= g_camRtPitch * d;
        g_camRtPanX -= g_camRtPanX * d; g_camRtPanZ -= g_camRtPanZ * d;
        if (fabsf(g_camRtYaw) < 0.05f) g_camRtYaw = 0.0f;
        if (fabsf(g_camRtPitch) < 0.05f) g_camRtPitch = 0.0f;
        if (fabsf(g_camRtPanX) < 0.02f) g_camRtPanX = 0.0f;
        if (fabsf(g_camRtPanZ) < 0.02f) g_camRtPanZ = 0.0f;
    }

    // Angle X total borne : en 1re personne on peut lever les yeux.
    const float basePitch = g_cam.custom ? g_cam.pitch : g_camBase.pitch;
    const float minPitch = (curDist < 1.5f) ? -60.0f : 2.0f;
    g_camRtPitch = CamClamp(basePitch + g_camRtPitch, minPitch, 89.0f) - basePitch;

    // Lissage (0 = direct, 0.95 = tres doux), independant du FPS.
    const float sm = CamClamp(g_cam.smooth, 0.0f, 0.95f);
    const float a = sm <= 0.001f ? 1.0f : 1.0f - powf(sm, dt * 60.0f);
    g_camApYaw   = CamWrap(g_camApYaw + CamWrap(g_camRtYaw - g_camApYaw) * a);
    g_camApPitch += (g_camRtPitch - g_camApPitch) * a;
    g_camApPanX  += (g_camRtPanX - g_camApPanX) * a;
    g_camApPanZ  += (g_camRtPanZ - g_camApPanZ) * a;
    if (g_camRtYaw == 0.0f && fabsf(g_camApYaw) < 0.02f) g_camApYaw = 0.0f;
    if (g_camRtPitch == 0.0f && fabsf(g_camApPitch) < 0.02f) g_camApPitch = 0.0f;
    if (g_camRtPanX == 0.0f && fabsf(g_camApPanX) < 0.01f) g_camApPanX = 0.0f;
    if (g_camRtPanZ == 0.0f && fabsf(g_camApPanZ) < 0.01f) g_camApPanZ = 0.0f;

    const bool pan = g_camApPanX != 0.0f || g_camApPanZ != 0.0f;
    const bool offset = g_camApYaw != 0.0f || g_camApPitch != 0.0f || pan;
    if (!g_cam.custom && !offset) {
        if (g_camWrote) { CamRestore(sys, p); g_camWrote = false; }   // rend la main au jeu
        g_camYawDelta = 0.0f;
        return;
    }

    const CamBase& b = g_camBase;
    const float pitch = CamClamp(basePitch + g_camApPitch, -60.0f, 89.0f);
    const float yaw   = CamWrap((g_cam.custom ? g_cam.yaw : b.yaw) + g_camApYaw);
    const float fov   = g_cam.custom ? CamClamp(g_cam.fov, 20.0f, 120.0f) : b.fov;
    const float oy    = g_cam.custom ? g_cam.height : b.offY;
    const float ox    = b.offX + g_camApPanX, oz = b.offZ + g_camApPanZ;
    float minD = b.minD, maxD = b.maxD;
    if (g_cam.custom) {
        // Pinch du jeu pendant un reglage perso : on adopte la nouvelle distance.
        if (pinch && g_camLastDist > 0.0f && fabsf(*tgtDist - g_camLastDist) > 0.05f)
            g_cam.dist = CamClamp(*tgtDist, 0.05f, 80.0f);
        minD = fminf(b.minD, g_cam.dist);
        maxD = fmaxf(b.maxD, g_cam.dist);
    }
    CamWriteParams(p, pitch, yaw, fov, ox, oy, oz, pan, minD, maxD);
    g_camW.pitch = pitch; g_camW.yaw = yaw; g_camW.fov = fov;
    g_camW.ox = ox; g_camW.oy = oy; g_camW.oz = oz; g_camW.minD = minD; g_camW.maxD = maxD;
    if (CamOk(g_co.sysSmooth)) {
        void* sp = *(void**)((char*)sys + g_co.sysSmooth);
        if (CamPtr(sp) && sp != p) CamWriteParams(sp, pitch, yaw, fov, ox, oy, oz, pan, minD, maxD);
    }
    if (g_cam.custom) {
        *tgtDist = g_cam.dist;
        g_camLastDist = g_cam.dist;
    } else if (g_camLastDist > 0.0f) {
        *tgtDist = b.dist;                            // sortie d'un reglage perso
        g_camLastDist = -1.0f;
    }
    g_camYawDelta = CamWrap(yaw - b.yaw);
    g_camWrote = true;
}

// Ecrit / lit un float sur un objet Unity via runtime_invoke (exception = pas de crash).
static bool CamSetFloat(void* obj, const char* name, float v) {
    void* mi = Il2CppGetMethodFromObject(obj, name, 1);
    if (!mi) return false;
    void* params[1] = { &v };
    bool ok = false;
    Il2CppInvokeSafeMi(obj, mi, params, &ok);
    return ok;
}
static bool CamGetFloat(void* obj, const char* name, float* out) {
    void* mi = Il2CppGetMethodFromObject(obj, name, 0);
    if (!mi) return false;
    bool ok = false;
    void* boxed = Il2CppInvokeSafeMi(obj, mi, nullptr, &ok);
    if (!ok || !CamPtr(boxed)) return false;
    *out = *(float*)((char*)boxed + 0x10);            // float boxe : valeur apres l'en-tete
    return true;
}

// Apres CameraSystemController.Update (thread du jeu).
void CamAfterUpdate(void* sys) {
    if (!g_co.ok || !CamPtr(sys)) return;
    g_camFrame++;

    void* cam = CamOk(g_co.sysCam) ? *(void**)((char*)sys + g_co.sysCam) : nullptr;
    if (cam != g_camLastCam) {                        // nouvelle location : nouvelle camera
        g_camLastCam = cam;
        g_camFovSet = g_camNearSet = false;
    }
    if (CamPtr(cam)) {
        const bool custom = g_cam.custom && g_camWrote;
        if (custom) {
            if (CamSetFloat(cam, "set_fieldOfView", CamClamp(g_cam.fov, 20.0f, 120.0f))) g_camFovSet = true;
        } else if (g_camFovSet) {
            CamSetFloat(cam, "set_fieldOfView", g_camBase.fov);
            g_camFovSet = false;
        }
        // 1re personne : near-clip court, sinon la tete masque la vue.
        const bool fp = custom && g_cam.dist < 1.0f;
        if (fp && !g_camNearSet) {
            float n = 0.3f;
            if (CamGetFloat(cam, "get_nearClipPlane", &n)) g_camNearOrig = n;
            if (CamSetFloat(cam, "set_nearClipPlane", 0.05f)) g_camNearSet = true;
        } else if (!fp && g_camNearSet) {
            CamSetFloat(cam, "set_nearClipPlane", g_camNearOrig);
            g_camNearSet = false;
        }
    }

    // Brouillard : SunLightSystem.SetFogEnabled (methode du jeu). Re-verifie
    // toutes les 60 frames : le jeu peut le rallumer (jour / nuit, donjon).
    if (CamOk(g_co.sysSun) && CamOk(g_co.sunFog)) {
        void* sun = *(void**)((char*)sys + g_co.sysSun);
        if (CamPtr(sun)) {
            const bool fogOn = *(bool*)((char*)sun + g_co.sunFog);
            const bool check = g_camFogDirty.exchange(false) || (g_camFrame % 60) == 0;
            if (g_cam.hideFog) {
                if (g_camFogOrig < 0) g_camFogOrig = fogOn ? 1 : 0;
                if (check && fogOn) Il2CppInvokeSafeIntArg(sun, "SetFogEnabled", 0);
            } else if (g_camFogOrig >= 0) {
                if (g_camFogOrig == 1 && !fogOn) Il2CppInvokeSafeIntArg(sun, "SetFogEnabled", 1);
                g_camFogOrig = -1;
            }
        }
    }
}

// ── Joystick suit la camera (option) ─────────────────────────────────
//  Si le jeu calcule la direction du joystick avec l'angle de camera
//  D'ORIGINE, tourner la camera fausse les deplacements : on tourne alors
//  la direction du joystick du meme angle. Desactive par defaut.
struct CamV2 { float x, y; };
static void (*old_dpadSingleAdd)(void*, CamV2, float, void*) = nullptr;
static void (*old_dpadSyncAdd)(void*, CamV2, float, void*) = nullptr;
static inline CamV2 CamRotDir(CamV2 d) {
    if (!g_cam.dpadFix || fabsf(g_camYawDelta) < 0.5f) return d;
    const float r = g_camYawDelta * 0.0174533f, c = cosf(r), s = sinf(r);
    CamV2 o;
    o.x = d.x * c + d.y * s;
    o.y = -d.x * s + d.y * c;
    return o;
}
static void new_dpadSingleAdd(void* self, CamV2 dir, float speed, void* mi) {
    old_dpadSingleAdd(self, CamRotDir(dir), speed, mi);
}
static void new_dpadSyncAdd(void* self, CamV2 dir, float speed, void* mi) {
    old_dpadSyncAdd(self, CamRotDir(dir), speed, mi);
}

// hack_thread (il2cpp pret). Le hook de CameraSystemController.Update est
// installe a part (main.cpp, new_camera dans Hooks.h).
void CamInstallHooks() {
    const char* NSD = "Assets.Core.Game.Battle.Gui.MainUI.Dpad";
    void* a = Il2CppGetMethodOffset("Client.dll", NSD, "SingleDpadProducer", "Add", 2);
    if (a) DobbyHook(a, (void*)new_dpadSingleAdd, (void**)&old_dpadSingleAdd);
    void* b = Il2CppGetMethodOffset("Client.dll", NSD, "SyncDpadProducer", "Add", 2);
    if (b) DobbyHook(b, (void*)new_dpadSyncAdd, (void**)&old_dpadSyncAdd);
}

// ── Presets (thread du menu) ─────────────────────────────────────────
//  Les angles de depart reprennent ceux du jeu (g_camBase) ; la 1re et la
//  3e personne coupent le retour auto (la vue reste ou le doigt l'a mise).
static void CamApplyPreset(int p) {
    const CamBase& b = g_camBase;
    const float by = b.valid ? b.yaw : 45.0f, bp = b.valid ? b.pitch : 55.0f;
    const float bd = b.valid ? b.dist : 25.0f, bf = b.valid ? b.fov : 60.0f;
    if (p == CAMP_USER && g_camUser.saved < 0.5f) return;
    g_camReq = CAMREQ_CLEAR;
    g_cam.preset = (float)p;
    if (p == CAMP_DEFAULT) { g_cam.custom = false; g_cam.freeCam = false; g_cam.autoReset = true; return; }
    g_cam.yaw = by;
    g_cam.height = 0.0f;
    g_cam.freeCam = false;
    switch (p) {
        case CAMP_COMBAT:    g_cam.pitch = 68.0f; g_cam.dist = bd * 1.3f;              g_cam.fov = bf;                       g_cam.smooth = 0.3f;  g_cam.autoReset = true;  break;
        case CAMP_CINEMATIC: g_cam.pitch = 30.0f; g_cam.dist = fmaxf(10.0f, bd * 0.6f); g_cam.fov = 45.0f; g_cam.height = 1.2f; g_cam.smooth = 0.85f; g_cam.autoReset = true;  break;
        case CAMP_WIDE:      g_cam.pitch = bp;    g_cam.dist = bd * 1.7f;              g_cam.fov = fminf(bf + 15.0f, 90.0f);  g_cam.smooth = 0.5f;  g_cam.autoReset = true;  break;
        case CAMP_THIRD:     g_cam.pitch = 16.0f; g_cam.dist = 6.5f;  g_cam.fov = 65.0f; g_cam.height = 1.6f;  g_cam.smooth = 0.5f;  g_cam.autoReset = false; g_cam.touchCam = true; break;
        case CAMP_FIRST:     g_cam.pitch = 5.0f;  g_cam.dist = 0.05f; g_cam.fov = 75.0f; g_cam.height = 1.65f; g_cam.smooth = 0.35f; g_cam.autoReset = false; g_cam.touchCam = true; break;
        case CAMP_USER:
            g_cam.dist = g_camUser.dist; g_cam.height = g_camUser.height; g_cam.pitch = g_camUser.pitch;
            g_cam.yaw = g_camUser.yaw;   g_cam.fov = g_camUser.fov;
            break;
        default: break;
    }
    g_cam.dist = CamClamp(g_cam.dist, 0.05f, 80.0f);
    g_cam.custom = true;
}

static void CamSaveUserPreset() {
    g_camUser.saved  = 1.0f;
    g_camUser.dist   = g_cam.dist;
    g_camUser.height = g_cam.height;
    g_camUser.pitch  = g_cam.pitch;
    g_camUser.yaw    = g_cam.yaw;
    g_camUser.fov    = g_cam.fov;
    g_cam.custom = true;
    g_cam.preset = (float)CAMP_USER;
}

// Reset : camera du jeu, doigt et camera libre remis a zero.
static void CamResetDefault() {
    g_cam.custom = false;
    g_cam.freeCam = false;
    g_cam.preset = (float)CAMP_DEFAULT;
    g_camReq = CAMREQ_CLEAR;
}
