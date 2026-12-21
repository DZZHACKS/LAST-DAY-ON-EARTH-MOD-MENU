
//--------------------------------------------------------- //

// Ticks game-thread (definis dans BackpackManager.h / InboxAddItem.h /
// Radar.h, inclus plus bas dans le meme .cpp). Forward-declare pour ici.
void BackpackGameTick();
void ItemIconsGameTick();   // ItemIcons.h — no-op si aucune icone demandee
void InboxGameTick();
void RadarGameTick();
void BuildGameTick();
void ValueEditorGameTick();
void PetsEditorGameTick();
void ExpeditionEditorGameTick();
void MinigunGameTick();
void TimersGameTick();
void FishingGameTick();
void DroneGameTick();
void WorkbenchGameTick();
void SpawnGameTick();
void TasksGameTick();       // TasksEditor.h — page Taches (lecture + completer / reset)
void CreditsGameTick();     // Brand/ZukeBRCredits.h — ouvre le lien YouTube demande (no-op sinon)
void MercsGameTick(); // MercsEditor.h — mercenaires / van / missions
void DiagGameTick(void* gameManager);  // SaveDiagnostics.h — analyse locale en lecture seule

auto field_DayNightTimeManager = -1;
auto field_DeviceTime = -1;
auto field_customTime = -1;
auto field_DayNightSpeed = -1;





void (*old_GameManagerUpdate)(void* instance);
void new_GameManagerUpdate(void *instance) {
    if (instance == nullptr) return;

    // Ticks game-thread : ICI (GameManager.Update tourne PARTOUT — map ET
    // location), contrairement a new_camera (location seulement). Sans ca,
    // les editeurs restaient bloques en "Processing" sur la carte du monde.
    //
    // OPTIMISATION : on ne fait tourner QUE le tick du controller dont la page est
    // AFFICHEE (g_ActiveCtrl). TTL decremente ici : des que la page cesse d'etre
    // dessinee (menu ferme / autre onglet), g_ActiveCtrl -> -1 -> plus aucun scan
    // (fini le lag des editeurs qui tournaient a vie une fois ouverts).
    if (g_ActiveCtrlTtl > 0) g_ActiveCtrlTtl--; else g_ActiveCtrl = -1;

    ItemIconsGameTick();   // icones/noms : no-op tant que rien n'est demande
    CreditsGameTick();     // Application.OpenURL : no-op tant qu'aucun bouton Credits n'est touche
    DiagGameTick(instance);  // no-op hors analyse; premiere analyse auto apres attache
    if (g_ActiveCtrl == CTRL_TASK)     TasksGameTick();
    if (g_ActiveCtrl == CTRL_INBOX)    InboxGameTick();
    if (g_ActiveCtrl == CTRL_BACKPACK) BackpackGameTick();
    if (g_ActiveCtrl == CTRL_RADAR)    RadarGameTick();
    if (g_ActiveCtrl == CTRL_BUILD)    BuildGameTick();
    if (g_ActiveCtrl == CTRL_VALUE || g_ActiveCtrl == CTRL_EVENTS) ValueEditorGameTick();   // Events = meme scan de ressources
    if (g_ActiveCtrl == CTRL_PETS)     PetsEditorGameTick();
    if (g_ActiveCtrl == CTRL_MERCS)    MercsGameTick();          // page Mercenaires ZUKE BR (MercsEditor.h)
    if (g_ActiveCtrl == CTRL_TIMERS)   TimersGameTick();
    if (g_ActiveCtrl == CTRL_DRONE)    DroneGameTick();
    if (g_ActiveCtrl == CTRL_WORKBENCH) WorkbenchGameTick();
    if (g_ActiveCtrl == CTRL_SPAWN)    SpawnGameTick();
    // Features auto (gardees par leur propre toggle, doivent tourner menu ferme) :
    MinigunGameTick();    // no-op si "No Overheat" off
    FishingGameTick();    // no-op si "Perfect Catch" off / pas de peche

    // GARDE-FOU : ces offsets valent -1 tant que la resolution n'a pas abouti.
    // Sans ce test, on lisait a (instance - 1) -> acces non aligne -> SIGBUS
    // immediat sur arm64 des la premiere frame. C'est le genre de plantage qui
    // pousse a desactiver le hook entier ; on le rend inoffensif a la place.
    if (field_DayNightTimeManager > 0 && field_DeviceTime > 0 &&
        field_customTime > 0 && field_DayNightSpeed > 0) {
        void *DayNightTimeManager = *(void**) ((uintptr_t)instance + field_DayNightTimeManager);
        if (DayNightTimeManager && (uintptr_t)DayNightTimeManager > 0x10000) {
            if (var.ChangeTime) {
                *(bool *) ((uintptr_t) DayNightTimeManager + field_DeviceTime) = false;
                *(float *) ((uintptr_t) DayNightTimeManager + field_customTime) = var.TimeChanger;
                *(float *) ((uintptr_t) DayNightTimeManager + field_DayNightSpeed) = 0.0f;
            }
        }
    }



    // --- 1. LÓGICA DE QUESTS ---
    if (questParaCompletar != nullptr && poolMtx.try_lock()) {
        if (QuestModel_ForceComplete != nullptr) {
            QuestModel_ForceComplete(questParaCompletar);
        }
        questParaCompletar = nullptr;
        poolMtx.unlock();
    }
    return old_GameManagerUpdate(instance);
}

// ===================================================== \\

bool (*get_IsPlayerCreated)(void *instance);

float (*old_speed)(void *instance);
float new_speed(void *instance)
{
    if(instance != nullptr && var.Speed)
    {
        bool isMine = get_IsPlayerCreated(instance);
        if(isMine)
        {
            return var.Speed;
        }
    }
    return old_speed(instance);
}

//-------------------------------------------------

int (*old_godmode)(void *instance, int damage, int health);
int new_godmode(void *instance, int damage, int health) {
    if(instance!= nullptr) {
        bool isPlayer = get_IsPlayerCreated(instance);
        if (var.GodMode && isPlayer) {          // joueur : aucun degat
            damage = 0;
            health = 10000;
        }
        if (var.OneHit && !isPlayer) {          // ennemi : meurt en un coup
            damage = 999999;
        }
    }
    return old_godmode(instance, damage, health);
}


//------------------------------------------------------------------\\

bool (*old_unlockskins)(void *instance);
bool new_unlockskins(void *instance) {
    if (instance != nullptr) {
        if (var.UnlockSkins) {
            return true;
        }
    }
    return old_unlockskins(instance);
}

//------------------------------------------------------------------\\
// "J'ai un drone" : force PlayerDroneModel.IsDroneExist() -> true quand active.
// Le jeu reconnait alors le drone cote client (UI/controller). Serveur-autoritaire :
// a utiliser avec Resync ; desactiver si comportement bizarre.
bool (*old_droneExist)(void *instance);
bool new_droneExist(void *instance) {
    if (instance != nullptr) {
        if (var.FakeNoDrone) return false;   // PRIORITE : le jeu croit que tu n'as PAS le drone
        if (var.HaveDrone)   return true;    // le jeu croit que tu l'as
    }
    return old_droneExist(instance);
}

//------------------------------------------------------------------\\


bool (*old_finalizebuild)(void *instance);
bool new_finalizebuild(void *instance) {
    if (instance != nullptr) {
        if (var.FinalizeBuild) {
            return true;
        }
    }
    return old_finalizebuild(instance);
}

//------------------------------------------------------------------\\

float (*old_FastRunMap)(void *instance);
float new_FastRunMap(void *instance){
    if(instance != nullptr){
        if(var.FastRunMap){
            return 0;
        }
    }
    return old_FastRunMap(instance);
}

// ── FAST RUN MAP universel : hooke GetSpeed(IEntity, GlobalMapDescription) des
//    3 modes de deplacement (course / marche / moto-transport). Vitesse enorme
//    -> temps de trajet quasi nul. Couvre pied ET vehicule. ──
static const float FAST_MAP_SPEED = 100000.0f;
float (*old_runSpeed)(void*, void*, void*);
float new_runSpeed(void* t, void* e, void* d) {
    if (t && var.FastRunMap) return FAST_MAP_SPEED;
    return old_runSpeed(t, e, d);
}
float (*old_walkSpeed)(void*, void*, void*);
float new_walkSpeed(void* t, void* e, void* d) {
    if (t && var.FastRunMap) return FAST_MAP_SPEED;
    return old_walkSpeed(t, e, d);
}
float (*old_rideSpeed)(void*, void*, void*);
float new_rideSpeed(void* t, void* e, void* d) {
    if (t && var.FastRunMap) return FAST_MAP_SPEED;   // moto / transport
    return old_rideSpeed(t, e, d);
}

//------------------------------------------------------------------\\

int (*old_inbox)(void *instance);
int new_inbox(void *instance) {
    // Option visuelle historique : elle change la quantite affichee de chaque
    // ligne, jamais le nombre de types reels presents dans l'Inbox. L'ajout
    // multi reste donc independant de cette option.
    if (instance != nullptr && var.InBox999) return 9999;
    return old_inbox(instance);
}


//------------------------------------------------------------------\\

int (*old_fastloot)(void *instance);
int new_fastloot(void *instance) {
    if (instance != nullptr) {
        if (var.FastLoot) {
            return 1;
        }
    }
    return old_fastloot(instance);
}

//------------------------------------------------------------------\\

// FAST GATHERING : on hooke GatheringLocationAction.Update(double deltaTime).
// La recolte se termine quand _elapsedTime atteint la duree -> on injecte un
// deltaTime enorme : la recolte saute directement a la fin (instantanee).
// Fiable (base sur le temps), contrairement a l'ancien hook OnInit (void) qui
// renvoyait un int ignore = aucun effet.
void (*old_fastgather)(void *instance, double deltaTime);
void new_fastgather(void *instance, double deltaTime) {
    if (instance != nullptr && var.FastGather) {
        deltaTime = 10000.0;
    }
    return old_fastgather(instance, deltaTime);
}

//------------------------------------------------------------------\\

// ── Camera de location : CameraSystemController.Update (thread du jeu) ──
//    Tout le reglage est dans CameraController.h (presets, doigt droit,
//    camera libre, FOV, brouillard). Avant : AngleX/AngleY forces a 55 et la
//    distance a 25 a CHAQUE frame, meme sans rien regler (camera du jeu
//    ecrasee en permanence) ; desormais le jeu garde la main en "Default".
void CamBeforeUpdate(void* sys);
void CamAfterUpdate(void* sys);

void (*old_camera)(void *instance);
void new_camera(void *instance) {
    if (instance != nullptr) CamBeforeUpdate(instance);
    old_camera(instance);
    if (instance != nullptr) CamAfterUpdate(instance);
}

//------------------------------------------------------------------\\

float (*old_detectenemy)(void *instance);
float new_detectenemy(void *instance) {
    if (instance != nullptr) {
        if (var.DetectEnemy) {
            return 100.0f;
        }
    }
    return old_detectenemy(instance);
}


//------------------------------------------------------------------\\

void (*old_weaponperk)(void *instance,void *player);
void new_weaponperk(void *instance,void *player) {
    if (instance != nullptr && var.WeaponPerk) {
        return old_weaponperk(instance,player);
    }
    return old_weaponperk(instance, player);
}

// ===================================================== \\

/*
void *GET_INSTANCE_GAMEMANAGER = nullptr;
void (*old_ctor)(void *instance);
void new_ctor(void *instance) {
    old_ctor(instance);
    GET_INSTANCE_GAMEMANAGER = instance;
}

void (*RefreshLocation)(void* instance);

bool hasRefreshLocation = false;

void (*old_GlobalMapUpdate)(void* instance);
void new_GlobalMapUpdate(void *instance) {
    if (instance != NULL) {

        if (var.hasRefreshLocation && GET_INSTANCE_GAMEMANAGER) {
            RefreshLocation(GET_INSTANCE_GAMEMANAGER);
            var.hasRefreshLocation = false;
        }
    }
    return old_GlobalMapUpdate(instance);
}*/

// ===================================================== \\
