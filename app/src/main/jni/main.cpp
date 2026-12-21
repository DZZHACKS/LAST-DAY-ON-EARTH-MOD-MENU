
#include <jni.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <time.h>
 #include <algorithm> 
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <iostream>
#include <cmath>
#include <chrono>
#include <ctime>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <list>
#include <cfloat>
#include <vector>
#include <string.h>
#include <pthread.h>
#include <thread>
#include <cstring>
#include <jni.h>
#include <unistd.h>
#include <fstream>
#include <iostream>
#include <dlfcn.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#define STB_IMAGE_IMPLEMENTATION


#include "Includes.h"
#include "Includes/Logger.h"

// ─────────────────────────────────────────────────────────────────────
//  MARQUE VISIBLE — volontairement EN CLAIR dans .rodata.
//  Qui inspecte le binaire (strings / editeur hexa) tombe sur la marque ;
//  tous les identifiants IL2CPP, eux, sont chiffres par oxorany.
//  Liaison EXTERNE + pointeur exporte : "used" seul ne suffit pas, le
//  linker elimine un tableau statique que personne ne reference.
// ─────────────────────────────────────────────────────────────────────
extern "C" {
__attribute__((used, visibility("default")))
const char* const dmz_brand[] = {
    "D-M-Z.store",
    "DZZHACKS",
    "D-M-Z.store | DZZHACKS",
    "Powered by D-M-Z.store",
    nullptr
};
__attribute__((used, visibility("default")))
const char* const* dmz_brand_ref = dmz_brand;
}
#include "Includes/obfuscate.h"
#include "Includes/ObscuredTypes.h"

#include "KittyMemory/MemoryPatch.h"

#include "Includes/Utils.h"

#include "dobby/dobby.h"

#include "AutoUpdate/Il2Cpp.h"
#include "AutoUpdate/Il2CppLiveness.h"
#include "AutoUpdate/Tools.h"
#include "AutoUpdate/OpenURL.h"

#include "Themes/Theme.h"
#include "Font/autohelp.h"
#include "Font/autofont.h"      // macros ICON_FA_* seulement (donnees -> EmbeddedData.cpp)

// Polices + icones pets : tableaux compiles a part (EmbeddedData.cpp) pour
// accelerer le build de main.cpp sur AIDE. Ici, juste les accesseurs.
#include "EmbeddedData.h"

#include "Includes/MonoString.h"
#include "Includes/Structs.h"
#include "Includes/stb_image.h"

#include "Draw/ESP.h"
#include "Draw/StructESP.h"
#include "Draw/PlayerSearcher.h"

#include "Variable.h"
#include "Brand/ZukeBRTextures.h"   // logo + fond ZUKE BR (PNG .incbin -> textures GL)


#include "Keyboard.h"

#include "MapController.h"
#include "QuestController.h"

#include "Hooks.h"
#include "CameraController.h"  // camera de location (presets, doigt droit, camera libre) — avant Globals.h (config)
#include "EasyPatch.h"

#include "Languages.h"
#include "Globals.h"

#include "Toast.h"             // notifications premium glass (ShowToast / RenderToasts)
#include "Brand/ZukeBRStyle.h"     // palette + widgets ZUKE BR (cadre, pages Manager, clavier)
#include "Brand/ZukeBRKeyboard.h"  // clavier du menu au style ZUKE BR (DrawVirtualKeyboard)
#include "ItemIcons.h"         // icones + noms d'items lus du jeu au runtime (avant Inbox/Backpack)
#include "Brand/ZukeBRItems.h"     // pages d'items ZUKE BR (liste + fiche + remplacer) — Inbox et Sac
#include "InboxAddItem.h"      // inbox via ShopInbox.Add (apres Languages.h : utilise GetText)
#include "BackpackManager.h"   // gestionnaire de sac (apres InboxAddItem.h + Toast.h)
#include "Radar.h"             // radar + teleport (apres InboxAddItem.h : reutilise IBNumericField)
#include "BuildController.h"   // suppression des builds poses (Clear furniture/gradable)
#include "ValueEditor.h"       // editeur de valeurs (battle pass...) — apres InboxAddItem (IBNumericField)
#include "PetsEditor.h"        // editeur de pets (chiens/chats) — apres InboxAddItem (IBReadStr/IBNumericField)
#include "ExpeditionEditor.h"  // editeur d'expedition (van/mercs) — apres ValueEditor (VEContainsCI, Il2CppCallFloatGetter)
#include "TimersController.h"   // tous les timers du jeu (reset / +/- temps)
#include "FishingController.h"  // aide a la peche (perfect/instant catch)
#include "DroneController.h"    // drone : fix "possede mais pas construit" + charge
#include "SpawnController.h"    // spawn d'entites ennemies (apres Radar.h : V3/player + InboxAddItem : IBReadStr)
#include "MercsEditor.h"            // page Mercenaires (mercenaires, van, missions, jetons) — apres ExpeditionEditor/ValueEditor
#include "TasksEditor.h"            // Task Manager (quetes du joueur : completer / reset) — avant ZukeBRMenu.h
#include "Brand/ZukeBRCredits.h"    // page Credits DZZHACKS (logo DMZ + lien YouTube) — avant ZukeBRMenu.h
#include "Brand/ZukeBRCamera.h"     // page Camera (presets, 1re/3e personne, doigt droit) — avant ZukeBRMenu.h
#include "LoadTrace.h" // trace temporelle des GameLoadStep, uniquement apres attache paresseuse
#include "SaveDiagnostics.h" // audit local en lecture seule (apres les editeurs)
#include "Brand/ZukeBRMenu.h"       // skin ZUKE BR : cadre + 5 onglets et couronne DZ (apres TOUS les controllers)




//======================| 𝗠𝗘𝗡𝗨 𝗜𝗠𝗚𝗨𝗜 |==========================//

// ── ATTACHE PARESSEUSE (lazy) ────────────────────────────────────────
// RIEN (aucun hook il2cpp, aucun patch, aucune attache) ne s'installe tant que le
// MENU n'a pas ete ouvert au moins une fois. Le jeu charge donc 100% "propre"
// (fix du blocage engine_init au loading). L'icone/menu est un overlay Java
// independant -> s'affiche sans il2cpp. A la 1re ouverture du menu, on lance
// hack_thread (hooks + patchs, tout resolu par nom) ; ~5 s plus tard tout est actif
// (statut visible dans Setting). Le menu est ensuite dessine par ZukeBR::Render().


void DrawMenu() {
    if (!g_ShowMenu) return;

    // 1re ouverture : recharge les features sauvegardees (appliquees des que les
    // patchs existent, juste en dessous), puis lance hack_thread (hooks + patchs).
    static bool s_cfgLoaded = false;
    if (!s_cfgLoaded) {
        s_cfgLoaded = true;
        CaptureDefaultConfig();
        const bool hadConfig = LoadConfig();
        // Les anciennes configs (v15) n'ont pas encore valide l'assistant.
        g_FirstSetupNeeded = !hadConfig || !g_FirstSetupComplete;
    }
    StartAttachOnce();

    // Des que hack_thread a cree tous les patchs : appliquer UNE fois l'etat des
    // toggles (config chargee / toggles actives avant que les patchs existent).
    static bool s_presetsApplied = false;
    if (!s_presetsApplied && g_PatchesReady.load()) {
        s_presetsApplied = true;
        ApplyPresets();
    }

    ZukeBR::Render();
}
	  
	 
// ========================== 
#include "ImGui/ImGuiJava.h"
// ==========================





// ================================================== //

// Resolution par NOM d'une methode d'une classe GENERIQUE partagee (ex.
// WeaponAttackLocationAction<T>.CheckWalls). La definition generique n'a pas de code
// (methodPointer nul) : on passe par une sous-classe CONCRETE qui ne redefinit pas la
// methode -> il2cpp remonte au parent instancie et renvoie le code partage <object>.
// On interroge DEUX sous-classes : les deux pointeurs doivent etre identiques. Sinon
// l'une a sa propre redefinition (ou la hierarchie a change) -> 0 = pas de patch.
static uintptr_t ResolveSharedGeneric(const char* ns, const char* subA, const char* subB,
                                      const char* method, int argc) {
    uintptr_t a = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), ns, subA, method, argc);
    uintptr_t b = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), ns, subB, method, argc);
    if (!a || a != b) {
        LOGW("ResolveSharedGeneric: %s.%s non resolu (%p / %p)", subA, method, (void*)a, (void*)b);
        return 0;
    }
    return a;
}

// Resolution par NOM dans N'IMPORTE quelle image : certaines classes ne sont PAS dans
// Client.dll (ex. LdoeClient.* -> Kefir.Ldoe.Common.LdoeClient.dll). Avec "Client.dll"
// code en dur, la resolution echouait en silence et le patch n'etait jamais cree.
static uintptr_t ResolveAnyImage(const char* ns, const char* cls, const char* method, int argc) {
    const char* img = Il2CppFindImageOfClass(ns, cls);
    if (!img) { LOGW("ResolveAnyImage: classe %s.%s introuvable", ns, cls); return 0; }
    return (uintptr_t) Il2CppGetMethodOffset(img, ns, cls, method, argc);
}

void *hack_thread(void *) {

    // Lance UNIQUEMENT a la 1re ouverture du menu (StartAttachOnce) : le jeu a donc
    // deja fini de charger -> plus AUCUNE interference avec le loading (engine_init).
    // Plus besoin de delai artificiel (l'ancien sleep(30) est retire).
    while (!m_Il2Cpp) {
        m_Il2Cpp = Tools::GetBaseAddress(m_IL2CPPLIB);
        sleep(1);
    }
	
	sleep(5);
    Il2CppAttach();
    LoadTraceNote("IL2CPP attache");

    Screen_get_dpi = (float (*)()) Il2CppGetMethodOffset(oxorany("UnityEngine.dll"), oxorany("UnityEngine"), oxorany("Screen"), oxorany("get_dpi"), 0);

    // DPI lu UNE fois ici, puis mis en cache : UpdateMobileScale (thread GL, chaque
    // frame) lit g_ScreenDpi au lieu de rappeler une methode du jeu hors thread jeu.
    if (Screen_get_dpi) {
        float dpi = Screen_get_dpi();
        if (dpi > 0) {
            g_ScreenDpi = dpi;
            float scale = dpi / 160.0f;
            if (scale < 0.7f) scale = 0.7f;
            if (scale > 2.5f) scale = 2.5f;
            // Ne jamais ecraser la taille choisie au premier demarrage
            // ou dans Settings quand le hook DPI s'initialise plus tard.
            if (!g_userScaled) g_MenuScale = scale;
        }
    }

    InitQuestModelAutoUpdate();

	InitInboxAdd();

	BackpackInstallHooks();   // hooks du registre d'UI d'inventaire (AddSlot/RemoveSlot/ClearSlots)
	CamInstallHooks();        // joystick suit la camera (option, off par defaut)

    get_IsPlayerCreated = (bool (*)(void*))Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Characters"), oxorany("CharacterModel"), oxorany("get_IsPlayerCreated"), 0);

    DobbyHook(Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Characters"), oxorany("CharacterModel"), oxorany("ProcessHealthAmount"), 2), (void*) new_godmode, (void**)&old_godmode);
    DobbyHook(Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Characters"), oxorany("CharacterModel"), oxorany("GetSpeed"), 0), (void*)new_speed, (void**)&old_speed);
    DobbyHook(Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.GlobalMapMovementModel"), oxorany("GlobalMapMovement"), oxorany("GetDistance"), 0), (void*)new_FastRunMap, (void**)&old_FastRunMap);
    // Fast Run Map universel (pied + moto + transport) : les 3 GetSpeed(IEntity, GlobalMapDescription)
    DobbyHook(Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Amount"), oxorany("RunToLocationTimeAmount"),  oxorany("GetSpeed"), 2), (void*)new_runSpeed,  (void**)&old_runSpeed);
    DobbyHook(Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Amount"), oxorany("WalkToLocationTimeAmount"), oxorany("GetSpeed"), 2), (void*)new_walkSpeed, (void**)&old_walkSpeed);
    DobbyHook(Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Amount"), oxorany("RideToLocationTimeAmount"), oxorany("GetSpeed"), 2), (void*)new_rideSpeed, (void**)&old_rideSpeed);
    DobbyHook(Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Game.Battle.CameraSystem"), oxorany("CameraSystemController"), oxorany("Update"), 0), (void*)new_camera, (void**)&old_camera);
    DobbyHook(Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Weapon.Views"), oxorany("WeaponView"), oxorany("get_VisionRange"), 0), (void*)new_detectenemy, (void**)&old_detectenemy);
    DobbyHook(Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Characters.Skins"), oxorany("CharacterSkin"), oxorany("get_IsAvailable"), 0), (void*)new_unlockskins, (void**)&old_unlockskins);
    DobbyHook(Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.PlayerDrone"), oxorany("PlayerDroneModel"), oxorany("IsDroneExist"), 0), (void*)new_droneExist, (void**)&old_droneExist);
    DobbyHook(Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Shop.ShopInboxItem"), oxorany("ShopInboxItem"), oxorany("get_Count"), 0), (void*)new_inbox, (void**)&old_inbox);
    DobbyHook(Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.LocationActions"), oxorany("UnlockLootObjectLocationAction"), oxorany("OnStart"), 0), (void*)new_fastloot, (void**)&old_fastloot);
    DobbyHook(Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.LocationActions"), oxorany("GatheringLocationAction"), oxorany("Update"), 1), (void*)new_fastgather, (void**)&old_fastgather);
    DobbyHook(Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Builder.Collections"), oxorany("BuildingCollection"), oxorany("get_IsBuilt"), 0), (void*)new_finalizebuild, (void**)&old_finalizebuild);
    // REACTIVE : sans ce hook, AUCUN tick de controller ne tourne (Backpack,
    // Inbox, Radar, Build...). Les Features marchaient car elles ont leurs
    // propres hooks. Le corps est desormais protege contre les offsets non
    // resolus (cf. Hooks.h), donc sa reactivation ne peut plus provoquer de SIGBUS.
    DobbyHook(Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Manager"), oxorany("GameManager"), oxorany("Update"), 0), (void*)new_GameManagerUpdate, (void**)&old_GameManagerUpdate);

    // Trace passive des phases de chargement. Les hooks sont installes APRES
    // l'attache paresseuse pour preserver la protection anti-freeze au demarrage.
    LoadTraceInstallHooks();
    DiagInstallLocalPriorityHook(); // selection locale opt-in, sans filtrer les requetes serveur


    field_DayNightTimeManager = Il2CppGetFieldOffset(oxorany("Client.dll"), oxorany("Assets.Core.Manager"), oxorany("GameManager"), oxorany("DayNightTimeManager"));
    field_DeviceTime = Il2CppGetFieldOffset(oxorany("Client.dll"), oxorany("Assets.Core.Manager"), oxorany("DayNightTimeManager"), oxorany("_useDeviceTime"));
    field_customTime = Il2CppGetFieldOffset(oxorany("Client.dll"), oxorany("Assets.Core.Manager"), oxorany("DayNightTimeManager"), oxorany("_customTime"));
    field_DayNightSpeed = Il2CppGetFieldOffset(oxorany("Client.dll"), oxorany("Assets.Core.Manager"), oxorany("DayNightTimeManager"), oxorany("<DayNightUpdateSpeed>k__BackingField"));

    auto isWeaponPerk = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.PlayerPerks"), oxorany("PlayerPerkSlot"), oxorany("OnUsePerk"), 1);
    hexPatches.WeaponPerk = MemoryPatch::createWithHex(isWeaponPerk, HEXPATCH.BoolFalse);

    auto isNoBunkerCode = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.CodeLocations"), oxorany("CodeLocationDescription"), oxorany("get_CodeLength"), 0);
    hexPatches.NoBunkerCode = MemoryPatch::createWithHex(isNoBunkerCode, HEXPATCH.BoolFalse);

    auto isNoLimitBuild = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Builder.BuildingCollections.FurnitureBuildings"), oxorany("FurnitureBuildings"), oxorany("CountFurniture"), 1);
    hexPatches.NoLimitBuild = MemoryPatch::createWithHex(isNoLimitBuild, HEXPATCH.BoolFalse);

    // ── NO LIMIT BUILD (renforce) : BuilderModel.CheckBuildFurniture renvoie
    //    ECheckBuilding ; on le force a OK(0) -> plus de limite de quantite ET on
    //    debloque les batiments verrouilles/blueprint du menu (bypass requirement).
    auto isCheckBuildFurniture = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Core.Models.Builder"), oxorany("BuilderModel"), oxorany("CheckBuildFurniture"), 5);
    hexPatches.CheckBuildFurniture = MemoryPatch::createWithHex(isCheckBuildFurniture, HEXPATCH.Int0);

    // ── REMOVE BUILD : les 4 checks de retrait renvoient ECheckBuilding ; OK(0)
    //    -> demolition autorisee (furniture / mur / fondation / decor mural).
    auto isRemFurniture  = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Core.Models.Builder"), oxorany("BuilderModel"), oxorany("CheckRemoveFurniture"), 4);
    hexPatches.RemFurniture = MemoryPatch::createWithHex(isRemFurniture, HEXPATCH.Int0);
    auto isRemWall       = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Core.Models.Builder"), oxorany("BuilderModel"), oxorany("CheckRemoveWall"), 3);
    hexPatches.RemWall = MemoryPatch::createWithHex(isRemWall, HEXPATCH.Int0);
    auto isRemFoundation = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Core.Models.Builder"), oxorany("BuilderModel"), oxorany("CheckRemoveFoundation"), 3);
    hexPatches.RemFoundation = MemoryPatch::createWithHex(isRemFoundation, HEXPATCH.Int0);
    auto isRemWallDecor  = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Core.Models.Builder"), oxorany("BuilderModel"), oxorany("CheckRemoveWallDecor"), 3);
    hexPatches.RemWallDecor = MemoryPatch::createWithHex(isRemWallDecor, HEXPATCH.Int0);

    // ── UNLOCK BLUEPRINT : DraftedBuildingRequirement.OnCheck(IEntity, IArguments)
    //    renvoie si le joueur possede le "draft" (blueprint) du batiment. Force a
    //    true -> tous les batiments a blueprint (drone docking station, drone
    //    upgrade workbench, etc.) deviennent constructibles dans le menu.
    auto isDrafted = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Requirement"), oxorany("DraftedBuildingRequirement"), oxorany("OnCheck"), 2);
    hexPatches.DraftedBuilding = MemoryPatch::createWithHex(isDrafted, HEXPATCH.BoolTrue);

    // ── NO DRONE REQUIRED : les 3 requirements "drone requis" (OnCheck(IEntity,
    //    IArguments)) forces a true -> coffres/portes/portails gates par le drone
    //    (ou un module de drone) s'ouvrent sans drone.
    auto isDroneReq = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Requirement"), oxorany("DroneExistRequirement"), oxorany("OnCheck"), 2);
    hexPatches.DroneReq = MemoryPatch::createWithHex(isDroneReq, HEXPATCH.BoolTrue);
    auto isDroneModReq = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Requirement"), oxorany("DroneModuleExistsRequirement"), oxorany("OnCheck"), 2);
    hexPatches.DroneModReq = MemoryPatch::createWithHex(isDroneModReq, HEXPATCH.BoolTrue);
    auto isDroneModInst = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Requirement"), oxorany("DroneModuleIsInstalledRequirement"), oxorany("OnCheck"), 2);
    hexPatches.DroneModInst = MemoryPatch::createWithHex(isDroneModInst, HEXPATCH.BoolTrue);
    // 3e verrou : DroneExistsRequirement.Check (Sync serveur) -> true. L'event Transport
    // Hub grant le drone via CreateDroneReward (serveur) ; ceci force le check "drone existe".
    auto isDroneSync = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Models.Requirements.Drone"), oxorany("DroneExistsRequirement"), oxorany("Check"), 1);
    hexPatches.DroneSyncExist = MemoryPatch::createWithHex(isDroneSync, HEXPATCH.BoolTrue);

    // ── FREE VEHICLE TRAVEL : voyager/acceder avec N'IMPORTE quel vehicule.
    //    Les 6 *TransportRequirement.OnCheck(IEntity,IArguments) verifient QUEL transport
    //    tu as -> forces a true = plus aucune restriction "il te faut tel vehicule".
    //    + TransportModel.HasFuel->true / IsBroken->false = tout vehicule toujours utilisable.
    { const char* NSR = oxorany("Assets.Core.Models.DomainSpecificLanguage.Requirement");
      auto r1 = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), NSR, oxorany("DriveTransportRequirement"),     oxorany("OnCheck"), 2);
      hexPatches.TravelDrive   = MemoryPatch::createWithHex(r1, HEXPATCH.BoolTrue);
      auto r2 = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), NSR, oxorany("CurrentTransportRequirement"),   oxorany("OnCheck"), 2);
      hexPatches.TravelCurrent = MemoryPatch::createWithHex(r2, HEXPATCH.BoolTrue);
      auto r3 = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), NSR, oxorany("PlayerTransportRequirement"),    oxorany("OnCheck"), 2);
      hexPatches.TravelPlayer  = MemoryPatch::createWithHex(r3, HEXPATCH.BoolTrue);
      auto r4 = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), NSR, oxorany("LocationTransportRequirement"),  oxorany("OnCheck"), 2);
      hexPatches.TravelLoc     = MemoryPatch::createWithHex(r4, HEXPATCH.BoolTrue);
      auto r5 = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), NSR, oxorany("CharacterTransportRequirement"), oxorany("OnCheck"), 2);
      hexPatches.TravelChar    = MemoryPatch::createWithHex(r5, HEXPATCH.BoolTrue);
      auto r6 = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), NSR, oxorany("ArgumentsTransportRequirement"), oxorany("OnCheck"), 2);
      hexPatches.TravelArgs    = MemoryPatch::createWithHex(r6, HEXPATCH.BoolTrue);
    }
    auto isTransFuel = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Transport"), oxorany("TransportModel"), oxorany("HasFuel"), 0);
    hexPatches.TravelFuel = MemoryPatch::createWithHex(isTransFuel, HEXPATCH.BoolTrue);
    auto isTransBroken = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Transport"), oxorany("TransportModel"), oxorany("IsBroken"), 0);
    hexPatches.TravelNotBroken = MemoryPatch::createWithHex(isTransBroken, HEXPATCH.BoolFalse);
    // Carburant JAMAIS consomme : ConsumeFuel (conduite) + UseFuel (voyage) -> no-op.
    auto isConsumeFuel = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Transport"), oxorany("TransportDescription"), oxorany("ConsumeFuel"), 3);
    hexPatches.TravelConsumeFuel = MemoryPatch::createWithHex(isConsumeFuel, HEXPATCH.BoolFalse);
    auto isUseFuel = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Transport"), oxorany("TransportModel"), oxorany("UseFuel"), 2);
    hexPatches.TravelUseFuel = MemoryPatch::createWithHex(isUseFuel, HEXPATCH.BoolFalse);

    // ── PACIFY NPC : HaveTargetBehaviourNodeCondition.Check(Player,LocationModel,
    //    CharacterModel) -> false. L'IA n'a jamais de cible -> aucun NPC (animal/zombie)
    //    ne t'attaque. NB : bon namespace = DomainSpecificLanguage.Behaviour.NodeCondition
    //    (celui de Freeze Zombies etait errone -> no-op).
    auto isPacify = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Behaviour.NodeCondition"), oxorany("HaveTargetBehaviourNodeCondition"), oxorany("Check"), 3);
    hexPatches.NpcPacify = MemoryPatch::createWithHex(isPacify, HEXPATCH.BoolFalse);

    // ── FREE BUILD/CRAFT : InventoryStacksPrice.Pay -> no-op (aucun stack deduit = tu
    //    GARDES tes materiaux) + Check -> true (toujours abordable, meme avec 0). Ca revient
    //    a "gerer la quantite qu'il faut" -> 0. (BoolFalse = mov w0,0;ret = no-op pour Pay void.)
    auto isPricePay   = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Price"), oxorany("InventoryStacksPrice"), oxorany("Pay"), 3);
    hexPatches.PricePay   = MemoryPatch::createWithHex(isPricePay, HEXPATCH.BoolFalse);
    auto isPriceCheck = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Price"), oxorany("InventoryStacksPrice"), oxorany("Check"), 3);
    hexPatches.PriceCheck = MemoryPatch::createWithHex(isPriceCheck, HEXPATCH.BoolTrue);


    // ── UNLOCK STATIONS : les LockModel des stations de room -> IsUnlocked=true.
    auto isLockSimple = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Unlock"), oxorany("SimpleLockModel"), oxorany("get_IsUnlocked"), 0);
    hexPatches.LockSimple = MemoryPatch::createWithHex(isLockSimple, HEXPATCH.BoolTrue);
    auto isLockGather = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Unlock"), oxorany("GatheringLockModel"), oxorany("get_IsUnlocked"), 0);
    hexPatches.LockGather = MemoryPatch::createWithHex(isLockGather, HEXPATCH.BoolTrue);
    auto isLockUnlock = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Unlock"), oxorany("UnlockModel"), oxorany("get_IsUnlocked"), 0);
    hexPatches.LockUnlock = MemoryPatch::createWithHex(isLockUnlock, HEXPATCH.BoolTrue);
    // Settlement : RoomRequirement.OnCheck(IEntity,IArguments) argc 2 -> true (stations de room).
    { auto a = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Requirement"), oxorany("SpecializationRequirement"), oxorany("OnCheck"), 2);
      hexPatches.LockSpec = MemoryPatch::createWithHex(a, HEXPATCH.BoolTrue); }
    { auto a = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Requirement"), oxorany("MinGradeRequirement"), oxorany("OnCheck"), 2);
      hexPatches.LockMinGrade = MemoryPatch::createWithHex(a, HEXPATCH.BoolTrue); }
    { auto a = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Requirement"), oxorany("ThereIsRoomWithSpecializationsAndGrade"), oxorany("OnCheck"), 2);
      hexPatches.LockRoomSpec = MemoryPatch::createWithHex(a, HEXPATCH.BoolTrue); }
    { auto a = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Requirement"), oxorany("InsideAnyRoomRequirement"), oxorany("OnCheck"), 2);
      hexPatches.LockInsideRoom = MemoryPatch::createWithHex(a, HEXPATCH.BoolTrue); }

    // ── FREE AD SKIP : AdsModelView.CheckSkipAdsAvailable(EntityContext,string) -> true.
    auto isAdSkip = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Manager.ModelViews.Ads"), oxorany("AdsModelView"), oxorany("CheckSkipAdsAvailable"), 2);
    hexPatches.AdSkip = MemoryPatch::createWithHex(isAdSkip, HEXPATCH.BoolTrue);

    // ── BUILD EVERYWHERE : build dans n'importe quelle location + hors des bordures
    //    de grille (sol/meuble/mur). Combine avec No Limit Build (CheckBuildFurniture
    //    -> OK) pour poser par-dessus tout.
    auto isCanBuildLoc = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Location"), oxorany("LocationViewDescription"), oxorany("get_CanBuildOnLocation"), 0);
    hexPatches.CanBuildLoc = MemoryPatch::createWithHex(isCanBuildLoc, HEXPATCH.BoolTrue);
    // Bouton BUILD (edit mode) toujours affiche : SyncBuilderButtonController.get_IsEnable -> true.
    auto isBuildBtn = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Sync.Controllers.Ui"), oxorany("SyncBuilderButtonController"), oxorany("get_IsEnable"), 0);
    hexPatches.BuildBtnEnable = MemoryPatch::createWithHex(isBuildBtn, HEXPATCH.BoolTrue);
    // Mode construction dispo dans TOUTE zone : *SyncLocationModel.get_IsBuilderAvailable ->
    //   true (procedural = wasteland ; predefined = base) + BuilderValidationModel.
    //   (ces 3 classes sont dans Kefir.Ldoe.Common.LdoeClient.dll, PAS dans Client.dll :
    //    l'ancienne resolution sur "Client.dll" echouait -> patchs jamais crees.)
    auto isBAvPre  = ResolveAnyImage(oxorany("LdoeClient.Models.Battle.SyncLocationModel"), oxorany("PredefinedSyncLocationModel"), oxorany("get_IsBuilderAvailable"), 0);
    hexPatches.BuildAvailPre  = MemoryPatch::createWithHex(isBAvPre, HEXPATCH.BoolTrue);
    auto isBAvProc = ResolveAnyImage(oxorany("LdoeClient.Models.Battle.SyncLocationModel"), oxorany("ProceduralSyncLocationModel"), oxorany("get_IsBuilderAvailable"), 0);
    hexPatches.BuildAvailProc = MemoryPatch::createWithHex(isBAvProc, HEXPATCH.BoolTrue);
    auto isBAvVal  = ResolveAnyImage(oxorany("LdoeClient.Models.Battle"), oxorany("BuilderValidationModel"), oxorany("get_IsBuilderAvailable"), 0);
    hexPatches.BuildAvailVal  = MemoryPatch::createWithHex(isBAvVal, HEXPATCH.BoolTrue);
    auto isCellFound = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Game.Battle.Builder"), oxorany("BuilderGridFoundation"), oxorany("CheckCellCoordsInBorders"), 1);
    hexPatches.CellFound = MemoryPatch::createWithHex(isCellFound, HEXPATCH.BoolTrue);
    auto isCellFurn = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Game.Battle.Builder"), oxorany("BuilderGridFurniture"), oxorany("CheckCellCoordsInBorders"), 1);
    hexPatches.CellFurn = MemoryPatch::createWithHex(isCellFurn, HEXPATCH.BoolTrue);
    auto isCellWall = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Game.Battle.Builder"), oxorany("BuilderGridWall"), oxorany("CheckCellCoordsInBorders"), 1);
    hexPatches.CellWall = MemoryPatch::createWithHex(isCellWall, HEXPATCH.BoolTrue);
    auto isCellDecor = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Game.Battle.Builder"), oxorany("BuilderGridWallDecor"), oxorany("CheckCellCoordsInBorders"), 1);
    hexPatches.CellDecor = MemoryPatch::createWithHex(isCellDecor, HEXPATCH.BoolTrue);

    // ── CheckAvailable(cellCoords, checkFree, currentCoords) -> true sur les 4 grilles :
    //    c'est LE check "cette cellule est libre/valide pour poser". CheckCellCoordsInBorders
    //    ne gere que les bordures ; CheckAvailable gere l'occupation/validite. Sans lui,
    //    fondations/murs/deco restaient bloques (et meubles imparfaits). argc = 3.
    auto isAvailFound = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Game.Battle.Builder"), oxorany("BuilderGridFoundation"), oxorany("CheckAvailable"), 3);
    hexPatches.AvailFound = MemoryPatch::createWithHex(isAvailFound, HEXPATCH.BoolTrue);
    auto isAvailFurn = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Game.Battle.Builder"), oxorany("BuilderGridFurniture"), oxorany("CheckAvailable"), 3);
    hexPatches.AvailFurn = MemoryPatch::createWithHex(isAvailFurn, HEXPATCH.BoolTrue);
    auto isAvailWall = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Game.Battle.Builder"), oxorany("BuilderGridWall"), oxorany("CheckAvailable"), 3);
    hexPatches.AvailWall = MemoryPatch::createWithHex(isAvailWall, HEXPATCH.BoolTrue);
    auto isAvailDecor = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Game.Battle.Builder"), oxorany("BuilderGridWallDecor"), oxorany("CheckAvailable"), 3);
    hexPatches.AvailDecor = MemoryPatch::createWithHex(isAvailDecor, HEXPATCH.BoolTrue);

    // ── GATE SCENE : CanBuild() decide si la scene autorise le mode build. Hors de ta
    //    base il renvoie false -> aucune UI de build (pas de bouton Build/Confirmer/
    //    Deplacer/Supprimer). On force ->true sur les scenes ou on veut construire :
    //      SyncController        (Assets.Core.Sync)          = base / location synchro
    //      BattleController       (Assets.Core.Game.Battle)  = zones PvE / autres lieux
    //      BunkerBattleController (idem, override)           = bunker
    //    Chaque override = une methode native distincte -> on patche les 3.
    auto isCanBuildSync = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Sync"), oxorany("SyncController"), oxorany("CanBuild"), 0);
    hexPatches.CanBuildSync = MemoryPatch::createWithHex(isCanBuildSync, HEXPATCH.BoolTrue);
    auto isCanBuildBattle = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Game.Battle"), oxorany("BattleController"), oxorany("CanBuild"), 0);
    hexPatches.CanBuildBattle = MemoryPatch::createWithHex(isCanBuildBattle, HEXPATCH.BoolTrue);
    auto isCanBuildBunker = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Game.Battle"), oxorany("BunkerBattleController"), oxorany("CanBuild"), 0);
    hexPatches.CanBuildBunker = MemoryPatch::createWithHex(isCanBuildBunker, HEXPATCH.BoolTrue);

    // ── FAST WORKBENCH — COUVERTURE TOTALE (tous les etablis) ──
    //  GetRecipeTime() renvoie la duree d'une recette (secondes). On la force a 1.0
    //  (Double1), PAS a 0.0 : au CHARGEMENT le jeu recalcule la progression hors-ligne
    //  des etablis via `elapsed / recipeTime` ; avec recipeTime=0 -> DIVISION PAR 0 ->
    //  le jeu FREEZE au loading (bug "engine_init / bloque"). 1.0s reste quasi instantane
    //  pour le joueur mais garde une valeur valide (aucune div/0, aucune boucle infinie).
    //
    //  ATTENTION historique : on NE touche PLUS a CalculatePeriods. Le forcer a 1000
    //  cassait le systeme de progression hors-ligne (WorkbenchBackgroundProgressCalculation
    //  boucle `while (CalculatePeriods() > 0)` -> boucle infinie au chargement). GetRecipeTime
    //  seul suffit a rendre le craft rapide, sans risque.
    //
    //  Resolution par classe CONCRETE (pas le generique "Workbench`1" dont le methodPointer
    //  est souvent nul) : il2cpp remonte la hierarchie et donne le vrai code gshared.
    //    • RegularWorkbench = Workbench<WorkbenchDescription> (base partagee, couvre la plupart)
    //    • Kitchen/Fuel = filet si instanciation non partagee ; PetWorkbench = hierarchie separee
    const char* WB_NS = oxorany("Assets.Core.Models.Builder.Workbench");
    auto isFastWB = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), WB_NS, oxorany("RegularWorkbench"), oxorany("GetRecipeTime"), 0);
    hexPatches.FastWorkBench = MemoryPatch::createWithHex(isFastWB, HEXPATCH.Double1);
    auto isWBRecipeKit = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), WB_NS, oxorany("KitchenWorkbench"), oxorany("GetRecipeTime"), 0);
    hexPatches.WBRecipeKit = MemoryPatch::createWithHex(isWBRecipeKit, HEXPATCH.Double1);
    auto isWBRecipeFuel = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), WB_NS, oxorany("FuelWorkbench"), oxorany("GetRecipeTime"), 0);
    hexPatches.WBRecipeFuel = MemoryPatch::createWithHex(isWBRecipeFuel, HEXPATCH.Double1);
    auto isWBRecipePet = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), WB_NS, oxorany("PetWorkbench"), oxorany("GetRecipeTime"), 0);
    hexPatches.WBRecipePet = MemoryPatch::createWithHex(isWBRecipePet, HEXPATCH.Double1);

    // ── FREE SKIP CRAFT : WorkbenchSkipsHandler gere les skips GRATUITS (sans pub
    //    ni coins). FreeSkipAvailable(recipeId) -> true (toujours dispo) et
    //    GetFreeSkipsCount(recipeId) -> 1000 (plein de skips) : le bouton SKIP
    //    devient un skip gratuit -> on recupere la recompense sans pub ni coins.
    auto isFreeSkipAvail = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Builder.Workbench"), oxorany("WorkbenchSkipsHandler"), oxorany("FreeSkipAvailable"), 1);
    hexPatches.FreeSkipAvail = MemoryPatch::createWithHex(isFreeSkipAvail, HEXPATCH.BoolTrue);
    auto isFreeSkipCount = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Builder.Workbench"), oxorany("WorkbenchSkipsHandler"), oxorany("GetFreeSkipsCount"), 1);
    hexPatches.FreeSkipCount = MemoryPatch::createWithHex(isFreeSkipCount, HEXPATCH.Int1000);
    // "X/10" = ad-skips RESTANTS : GetSkipsCount -> 10 (plein -> "10/10" = dispo)
    // + SkipAvailable -> true (le skip par pub reste dispo).
    auto isSkipCountMax = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Builder.Workbench"), oxorany("WorkbenchSkipsHandler"), oxorany("GetSkipsCount"), 1);
    hexPatches.SkipCountMax = MemoryPatch::createWithHex(isSkipCountMax, HEXPATCH.Int10);
    auto isSkipAvail = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Builder.Workbench"), oxorany("WorkbenchSkipsHandler"), oxorany("SkipAvailable"), 1);
    hexPatches.SkipAvail = MemoryPatch::createWithHex(isSkipAvail, HEXPATCH.BoolTrue);

    // ── SKIP GRATUIT SANS PUB (persiste) : WorkbenchSkipAvailabilityData (struct) est ce
    //    que l'UI lit pour offrir le skip. get_FreeSkipAvailable -> true => bouton "skip
    //    gratuit" offert sur TOUT recipe (meme ceux qui n'ont que pub/coins). get_CanFinishRecipe
    //    -> true => la recette peut etre finie. Le skip complete cote SERVEUR -> item PERMANENT.
    auto isAvailFreeSkip = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Builder.Workbench"), oxorany("WorkbenchSkipAvailabilityData"), oxorany("get_FreeSkipAvailable"), 0);
    hexPatches.AvailFreeSkip = MemoryPatch::createWithHex(isAvailFreeSkip, HEXPATCH.BoolTrue);
    auto isCanFinishSkip = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Builder.Workbench"), oxorany("WorkbenchSkipAvailabilityData"), oxorany("get_CanFinishRecipe"), 0);
    hexPatches.CanFinishSkip = MemoryPatch::createWithHex(isCanFinishSkip, HEXPATCH.BoolTrue);

    auto isNoLosePack = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Shop.ShopInboxItem"), oxorany("ShopInboxGachaItem"), oxorany("Take"), 1);
    hexPatches.NoLosePack = MemoryPatch::createWithHex(isNoLosePack, HEXPATCH.BoolTrue);

    auto isSkillRequer = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Users.LocationObjectChecker"), oxorany("PerkGradeChecker"), oxorany("OnCheck"), 4);
    hexPatches.SkillRequer = MemoryPatch::createWithHex(isSkillRequer, HEXPATCH.BoolTrue);

    auto isCheckGrown = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.InventoryModels.InventoryStack"), oxorany("ChildPetInventoryStack"), oxorany("CheckGrown"), 0);
    hexPatches.CheckGrown = MemoryPatch::createWithHex(isCheckGrown, HEXPATCH.BoolTrue);

    auto isCheckSplit = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.InventoryModels"), oxorany("Inventories"), oxorany("CheckSplit"), 2);
    hexPatches.CheckSplit = MemoryPatch::createWithHex(isCheckSplit, HEXPATCH.BoolTrue);

    auto isGetStackAmount = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.InventoryModels"), oxorany("Inventories"), oxorany("GetStackAmount"), 1);
    hexPatches.GetStackAmount = MemoryPatch::createWithHex(isGetStackAmount, HEXPATCH.Int1000);

    auto isNoRequerLVL = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Requirement"), oxorany("LevelRequirement"), oxorany("OnCheck"), 2);
    hexPatches.NoRequerLVL = MemoryPatch::createWithHex(isNoRequerLVL, HEXPATCH.BoolTrue);

    auto isFoodDontLose = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.InventoryModels.InventoryItemBehaviour"), oxorany("ConsumeInventoryItemBehaviour"), oxorany("Use"), 6);
    hexPatches.FoodDontLose = MemoryPatch::createWithHex(isFoodDontLose, HEXPATCH.BoolFalse);

    auto isWeaponMod = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Requirement"), oxorany("PlayerCollectionRequirement"), oxorany("OnCheck"), 2);
    hexPatches.WeaponMod = MemoryPatch::createWithHex(isWeaponMod, HEXPATCH.BoolTrue);

    auto isIsLocked = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Game.Dialogs.ChopperMods"), oxorany("PaintSelectionItemController"), oxorany("IsLocked"), 0);
    hexPatches.IsLocked = MemoryPatch::createWithHex(isIsLocked, HEXPATCH.BoolFalse);

    auto isPaintIsLocked = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Game.Dialogs.ChopperMods"), oxorany("TransportPaintsDialogController"), oxorany("PaintIsLocked"), 1);
    hexPatches.PaintIsLocked = MemoryPatch::createWithHex(isPaintIsLocked, HEXPATCH.BoolFalse);
    //   ^ IsLocked / PaintIsLocked = dialogue de PEINTURE des vehicules (TransportModel
    //     generique : ATV et chopper partagent ce systeme) -> toggle "Skins ATV".

    // ── SKINS DE MOTO : systeme separe (boutique / BikeSkins). BikeSkinModel.get_IsTaken
    //    -> true : chaque skin de moto est vu comme possede. Classe NON generique.
    auto isBikeSkin = ResolveAnyImage(oxorany("LdoeClient.Models.Battle.Bikes"), oxorany("BikeSkinModel"), oxorany("get_IsTaken"), 0);
    hexPatches.BikeSkinTaken = MemoryPatch::createWithHex(isBikeSkin, HEXPATCH.BoolTrue);

    auto isThereIsAnyPremium = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Game.Dialogs.TrophyRoad.Models"), oxorany("TrophyRoadModel"), oxorany("ThereIsAnyPremium"), 1);
    hexPatches.ThereIsAnyPremium = MemoryPatch::createWithHex(isThereIsAnyPremium, HEXPATCH.BoolTrue);

    auto isUnlockPremium = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Requirement"), oxorany("ResourceRequirement"), oxorany("OnCheck"), 2);
    hexPatches.UnlockPremium = MemoryPatch::createWithHex(isUnlockPremium, HEXPATCH.BoolTrue);

    // FIX : bon namespace = ...DomainSpecificLanguage.Behaviour.NodeCondition (l'ancien
    //   "Assets.Core.Models.Behaviour.NodeCondition" ne resolvait rien -> no-op). Check ->
    //   false = l'IA n'a jamais de cible -> le NPC/zombie ne te chasse plus ni ne t'attaque
    //   (= fige son comportement). Meme methode que Pacify (redondant mais fonctionnel).
    auto isFreezeEnemy = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.Behaviour.NodeCondition"), oxorany("HaveTargetBehaviourNodeCondition"), oxorany("Check"), 3);
    hexPatches.FreezeEnemy = MemoryPatch::createWithHex(isFreezeEnemy, HEXPATCH.BoolFalse);

    auto isFreezeAnimal = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.DomainSpecificLanguage.LocationActions"), oxorany("AIMovePathLocationAction"), oxorany("GetSpeedModifier"), 0);
    hexPatches.FreezeAnimal = MemoryPatch::createWithHex(isFreezeAnimal, HEXPATCH.Float0);

    // WallShot / Critique / Never Miss / BP niv. max / Fast Workbench : methodes GENERIQUES
    //   partagees (WeaponAttackLocationAction<T>...) -> resolues par nom via 2 sous-classes
    //   concretes plus bas (ResolveSharedGeneric). Plus aucun offset code en dur.

    // ── DURABILITE ILLIMITEE (resolution par NOM) : ChangeDurability(int) -> 10000 (no-op,
    //    le champ n'est jamais ecrit -> arme/outil/armure incassable). WeaponInventoryStack
    //    herite du ChangeDurability de BaseDurabilityInventoryStack (partage) ; WeaponTime a
    //    son propre override.
    auto isDurab = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.InventoryModels.InventoryStack"), oxorany("WeaponInventoryStack"), oxorany("ChangeDurability"), 1);
    hexPatches.DurabilityMax = MemoryPatch::createWithHex(isDurab, HEXPATCH.Int10000);
    auto isDurabTime = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.InventoryModels.InventoryStack"), oxorany("WeaponTimeInventoryStack"), oxorany("ChangeDurability"), 1);
    hexPatches.DurabilityTime = MemoryPatch::createWithHex(isDurabTime, HEXPATCH.Int10000);

    // ── FAST RUN : cout du boost/course a 0. GlobalMapMovement.GetBoostPrice(GlobalMap
    //    LocationDescription) -> 0 (au lieu de patcher la commande d'energie qui cassait le
    //    mouvement). Applique via toggle Fast Run Map.
    auto isRunEnergy = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.GlobalMapMovementModel"), oxorany("GlobalMapMovement"), oxorany("GetBoostPrice"), 1);
    hexPatches.RunEnergy = MemoryPatch::createWithHex(isRunEnergy, HEXPATCH.Int0);

    auto isCheckInbox = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.Shop.ShopInboxItem"), oxorany("ShopInboxItem"), oxorany("Check"), 1);
    hexPatches.CheckInbox = MemoryPatch::createWithHex(isCheckInbox, HEXPATCH.BoolFalse);

    auto isCheckUsePerk = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.PlayerPerks"), oxorany("PlayerPerkSlotBase"), oxorany("CheckUsePerk"), 1);
    hexPatches.CheckUsePerk = MemoryPatch::createWithHex(isCheckUsePerk, HEXPATCH.BoolTrue);

    // ── ANCIENS OFFSETS EN DUR -> RESOLUTION PAR NOM ─────────────────────────
    //  Combat : WeaponAttackLocationAction<T> (ns ...LocationActions). Sous-classes sans
    //  redefinition (verifie dans le dump 1.51.1) : SimpleWeaponAttackLocationAction et
    //  AttackAndUseActioLocationAction.
    {
        uintptr_t a;
        a = ResolveSharedGeneric(oxorany("Assets.Core.Models.DomainSpecificLanguage.LocationActions"),
                                 oxorany("SimpleWeaponAttackLocationAction"), oxorany("AttackAndUseActioLocationAction"),
                                 oxorany("HasCritical"), 0);
        hexPatches.HasCritical = MemoryPatch::createWithHex(a, HEXPATCH.BoolTrue);
        a = ResolveSharedGeneric(oxorany("Assets.Core.Models.DomainSpecificLanguage.LocationActions"),
                                 oxorany("SimpleWeaponAttackLocationAction"), oxorany("AttackAndUseActioLocationAction"),
                                 oxorany("CheckHitTheTarget"), 0);
        hexPatches.NeverMisss = MemoryPatch::createWithHex(a, HEXPATCH.BoolTrue);
        // WallShot : CheckWalls(Vector3 target, Vector3 source) -> false (aucun mur bloquant).
        a = ResolveSharedGeneric(oxorany("Assets.Core.Models.DomainSpecificLanguage.LocationActions"),
                                 oxorany("SimpleWeaponAttackLocationAction"), oxorany("AttackAndUseActioLocationAction"),
                                 oxorany("CheckWalls"), 2);
        hexPatches.WallShot = MemoryPatch::createWithHex(a, HEXPATCH.BoolFalse);

        // Battle Pass niveau max : ExperienceResourceBase<T>.get_CurrentLevelIndex -> 500.
        a = ResolveSharedGeneric(oxorany("Assets.Core.Models.Resources"),
                                 oxorany("ExperienceResource"), oxorany("InfinityExperienceResource"),
                                 oxorany("get_CurrentLevelIndex"), 0);
        hexPatches.IsPremiumLvl = MemoryPatch::createWithHex(a, oxorany("80 3E 80 52 C0 03 5F D6"));

        // Fast Workbench (v2) : Workbench<T>.CalculatePeriods(double) -> 1.
        a = ResolveSharedGeneric(oxorany("Assets.Core.Models.Builder.Workbench"),
                                 oxorany("RegularWorkbench"), oxorany("DragBoxWorkbench"),
                                 oxorany("CalculatePeriods"), 1);
        hexPatches.FastWorkBench2 = MemoryPatch::createWithHex(a, HEXPATCH.BoolTrue);
    }
    //  One Hit Kill : gere UNIQUEMENT par le hook new_godmode (plus de patch CalculateDamage
    //  qui donnait 1000 de degats a TOUT le monde, ennemis compris).
    //  Durabilite : deja resolue par nom plus haut (WeaponInventoryStack.ChangeDurability =
    //  meme code partage que l'ancien offset) -> l'ancien patch en dur est supprime.

    // ── MAGIC SPLIT : patch d'UNE instruction au milieu de Inventories.Split(int,int)
    //    (+0x308 : "mov w0, #10"). Impossible a viser par nom seul -> garde-fou de VERSION :
    //    on ne patche que si Split est EXACTEMENT a l'adresse du dump 1.51.1 (RVA 0x560FBEC).
    //    Autre version du jeu -> feature desactivee au lieu d'ecrire au mauvais endroit.
    {
        uintptr_t split = (uintptr_t) Il2CppGetMethodOffset(oxorany("Client.dll"), oxorany("Assets.Core.Models.InventoryModels"), oxorany("Inventories"), oxorany("Split"), 2);
        if (split && m_Il2Cpp && split > m_Il2Cpp && (split - m_Il2Cpp) == (uintptr_t)0x560FBEC) {
            hexPatches.SplitItems = MemoryPatch::createWithHex(split + 0x308, oxorany("40 01 80 52"));
        } else {
            LOGW("Magic Split desactive : Inventories.Split hors version 1.51.1");
        }
    }

    // Tous les patchs existent : le thread UI (re)applique l'etat des toggles au
    // prochain frame (ApplyPresets ecrit en memoire -> fait cote UI, pas ici).
    g_PatchesReady = true;

    return nullptr;
}


// ── ATTACHE PARESSEUSE : rien ne s'installe au chargement de la lib. hack_thread
//    est lance a la 1re ouverture du menu (DrawMenu -> StartAttachOnce), quand le jeu a
//    fini de charger : plus d'interference avec engine_init / l'ecran de loading.
void StartAttachOnce() {
    bool expected = false;
    if (!g_AttachStarted.compare_exchange_strong(expected, true)) return;
    LoadTraceNote("Premiere ouverture du menu : attache IL2CPP demandee");
    pthread_t ptid;
    if (pthread_create(&ptid, NULL, hack_thread, NULL) == 0) pthread_detach(ptid);
    else g_AttachStarted = false;   // echec de creation : on retentera au prochain frame
}

