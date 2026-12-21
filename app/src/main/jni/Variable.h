

// ==========================================
#define m_IL2CPPLIB OBFUSCATE("libil2cpp.so")
uintptr_t m_Il2Cpp;
uintptr_t address = 0;
// ==========================================

using namespace ImGui;

void DrawMenu();
void OpenIcon();
void UpdateUnionRect();

// ── Attache paresseuse (cf. StartAttachOnce dans main.cpp) ──
//    g_AttachStarted : hack_thread lance (1re ouverture du menu).
//    g_PatchesReady  : tous les MemoryPatch sont crees -> le thread UI applique
//                      l'etat des toggles (ApplyPresets) au frame suivant.
#include <atomic>
std::atomic<bool> g_AttachStarted{false};
std::atomic<bool> g_PatchesReady{false};
void StartAttachOnce();
// DPI ecran lu une fois par hack_thread (0 = pas encore connu).
float g_ScreenDpi = 0.0f;

// ── OPTIMISATION : ne faire tourner QUE le controller dont la page est affichee ──
//    Les editeurs (Inbox/Backpack/Radar/Build/Value/Pets/Mercs/Timers/Drone) scannent
//    le tas (couteux). Avant, une fois une page ouverte, son tick tournait A VIE (meme
//    menu ferme) -> lag en jeu. Desormais un seul "controller actif" tick a la fois.
//    g_ActiveCtrl = index de la page Manager visible (-1 = menu ferme / autre onglet).
//    TTL : rafraichi par la page dessinee (render), decremente par le tick (jeu). Quand
//    la page cesse d'etre dessinee, g_ActiveCtrl repasse a -1 en ~6 frames -> tout stoppe.
//    (Fishing & Minigun NE sont PAS concernes : features auto gardees par leur toggle.)
int g_ActiveCtrl    = -1;
int g_ActiveCtrlTtl = 0;
enum { CTRL_TASK = 0, CTRL_INBOX, CTRL_BACKPACK, CTRL_RADAR, CTRL_BUILD,
       CTRL_VALUE, CTRL_PETS, CTRL_MERCS, CTRL_TIMERS, CTRL_FISHING, CTRL_DRONE,
       CTRL_WORKBENCH, CTRL_SPAWN,
       CTRL_EVENTS,     // Points d'evenements saisonniers (reutilise le tick du Value Editor)
       CTRL_CREDITS,        // Credits DZZHACKS (page statique)
       CTRL_DIAG };         // Diagnostic local en lecture seule


struct Variable {

    bool FreezeAnimal = false;
    bool Drift = false;
    bool UnlockSkins = false;
    bool UnlockBikeSkins = false;   // skins de MOTO : BikeSkinModel.get_IsTaken -> true
    bool UnlockAtvSkins = false;    // skins ATV : peintures de vehicule (TransportPaintsDialog, commun ATV/chopper)
    bool UnlockPremium = false;
    bool IsPremiumLvl = false;
    bool ThereIsAnyPremium = false;
    bool WeaponMod = false;
    bool FoodDontLose = false;
    bool FastWorkBench = false;
	bool FastWorkBench2 = false;
    bool FreeSkipCraft = false;
    bool NoRequerLVL = false;
    bool CheckSplit = false;
    bool SplitItems = false;
    bool GetAmount = false;
    bool CheckGrown = false;
    bool OneHit = false;
    bool FastLoot = false;
    bool DetectEnemy = false;
    bool DurabilityMax = false;
    bool FastRunMap = false;
    bool NoClip = false;            // traverser les murs : IsObstacleDirectlyToTargetExist -> false (path ligne droite)
    bool FinalizeBuild = false;
    bool InBox999 = false;
    bool ClearInbox = false;
    bool WeaponPerk = false;
    bool NeverMisss = false;
    bool FreezeEnemy = false;
    bool CheckUsePerk = false;
    bool GetStackAmount = false;
    bool GodMode = false;
    bool SkillRequer = false;
    bool NoDefecate = false;
    bool NoLosePack = false;
    bool NoLimitBuild = false;
    bool RemoveBuild = false;
    bool UnlockBlueprint = false;
    bool BuildEverywhere = false;   // build partout / hors bordures / n'importe quelle location
    bool WallShot = false;
    bool BrokenWall = false;        // Building.get_IsBroken -> true (murs traites comme casses)
    bool NoBunkerCode = false;
    bool HasCritical = false;
    bool FastGather = false;
    bool ChangeTime = false;
    bool HaveDrone = false;   // force PlayerDroneModel.IsDroneExist() -> true (drone reconnu cote client)
    bool FakeNoDrone = false; // INVERSE : force IsDroneExist() -> false (le jeu croit que tu n'as PAS le drone -> re-event Hub)
    bool NoDroneRequired = false;   // bypass les requirements "drone required" (coffres/portes/portails)
    bool FreeTravel = false;        // voyager avec N'IMPORTE quel vehicule : bypass des *TransportRequirement + fuel/broken
    bool NpcPacify = false;         // pacifier les NPC : HaveTargetBehaviourNodeCondition.Check -> false (l'IA n'a jamais de cible)
    bool FreeBuild = false;         // build/craft gratuit : InventoryStacksPrice.Pay -> no-op (rien consomme) + Check -> true
    bool RefreshAvail = false;      // refresh de zone toujours dispo : AvailableGoToState.IsRefreshButtonAvailable -> true
    bool UnlockMercs = false;       // mercenaires/settlement debloques : MercenaryExist/Has/Grade/Level -> true
    bool PremiumPass = false;       // season pass premium : TrophyRoadPremiumRequirement -> true
    bool UnlockStations = false;    // stations de room debloquees : Simple/GatheringLockModel.get_IsUnlocked -> true
    bool NoHunger = false;          // pas de perte faim/soif/energie : PassiveDecreaseStatBehaviour.DecreaseResource no-op
    bool FreeAdSkip = false;        // skip pub gratuit : AdsModelView.CheckSkipAdsAvailable -> true
    bool VipUnlock = false;         // VIP best-effort : VIPModel.GetVipLevel -> 10 (roue + zone VIP client-side)
    bool LootAnyone = false;        // prendre les items d'autres persos : OwnerIdChecker.OnCheck -> true

    float TimeChanger;

    float Speed;

    float Camera = 0;
    float CameraX = 0;
    float CameraY = 0;
    float CameraAngle;

} var;

struct My_Patches {

    MemoryPatch HasCritical, NeverMisss, OneHit, FastWorkBench,FastWorkBench2, DurabilityMax, DurabilityTime, WeaponMod,
            CheckGrown, PaintIsLocked, IsLocked, UnlockPremium, IsPremiumLvl, ThereIsAnyPremium,
            FoodDontLose, NoRequerLVL, SplitItems, CheckSplit, GetAmount, FreezeEnemy, CheckUsePerk,
            GetStackAmount, SkillRequer, NoDefecate, NoLosePack, NoLimitBuild, WallShot, WallShot2, RunEnergy, NoClipObstacle, BrokenWall,
            AutoMinigun, NoCooldownMinigun, FasMinigunShot, NoBunkerCode, CanBuyBlackMarket, WeaponPerk,
            HasAvailable, FreezeAnimal, ClearInbox, CheckInbox,
            // Build : construire sans limite / debloquer + retrait/demolition
            CheckBuildFurniture, RemFurniture, RemWall, RemFoundation, RemWallDecor,
            // Blueprint : DraftedBuildingRequirement.OnCheck -> true (tout debloque)
            DraftedBuilding,
            // Free Skip Craft : WorkbenchSkipsHandler -> skips gratuits illimites
            //   + WorkbenchSkipAvailabilityData.get_FreeSkipAvailable / get_CanFinishRecipe -> true
            //     => le jeu OFFRE le skip gratuit sur TOUT recipe (sans pub) ; le skip est
            //        complete cote serveur -> les items craftes PERSISTENT.
            FreeSkipAvail, FreeSkipCount, AvailFreeSkip, CanFinishSkip,
            // + compteur d'ad-skips "X/10" = skips RESTANTS : GetSkipsCount -> 10 (plein,
            //   affiche "10/10" = dispo, jamais grise) + SkipAvailable -> true.
            SkipCountMax, SkipAvail,
            // Fast Workbench (TOUS les etablis) : GetRecipeTime -> 1.0s (Double1).
            //   Resolus par CLASSE CONCRETE (RegularWorkbench/Kitchen/Fuel/Pet) et NON par
            //   le generique "Workbench`1" (methodPointer souvent nul). PAS de patch sur
            //   CalculatePeriods : le forcer cassait la progression hors-ligne au chargement.
            WBRecipePet, WBRecipeKit, WBRecipeFuel,
            // No Drone Required : bypass des 3 requirements drone (coffres/portes/portails)
            DroneReq, DroneModReq, DroneModInst,
            // + le check Sync serveur-synchronise DroneExistsRequirement.Check(IEntityContext)
            //   (ns Models.Requirements.Drone) -> true : 3e verrou drone (blueprint Transport Hub).
            DroneSyncExist,
            // Build Everywhere : location libre + hors bordures (sol/meuble/mur)
            //   + gate SCENE CanBuild()->true (Sync/Battle/Bunker) : sans ca, hors de
            //     ta base le mode build est coupe -> boutons Build/Confirmer/Deplacer/
            //     Supprimer absents. Forcer CanBuild reactive tout le mode build partout.
            CanBuildLoc, CellFound, CellFurn, CellWall, BuildBtnEnable, BuildAvailPre, BuildAvailProc, BuildAvailVal,
            CanBuildSync, CanBuildBattle, CanBuildBunker,
            // + CheckAvailable(cellCoords,checkFree,currentCoords)->true sur les 4 grilles
            //   = LE vrai check "cellule libre/valide pour poser". Sans lui, seuls les
            //   meubles passaient (mal) ; murs/fondations/deco bloques. CellDecor =
            //   borders de la 4e grille (deco murale) oubliee.
            AvailFound, AvailFurn, AvailWall, AvailDecor, CellDecor,
            // Free Vehicle Travel : voyager/acceder avec N'IMPORTE quel vehicule.
            //   Les *TransportRequirement.OnCheck(IEntity,IArguments)->true bypassent le
            //   "il te faut tel transport" (zones/voyages verrouilles par vehicule).
            //   + TransportModel.HasFuel->true / IsBroken->false : tout vehicule toujours
            //     utilisable (pas de panne seche, pas casse).
            TravelDrive, TravelCurrent, TravelPlayer, TravelLoc, TravelChar, TravelArgs,
            TravelFuel, TravelNotBroken, TravelConsumeFuel, TravelUseFuel,
            // Pacify NPC : HaveTargetBehaviourNodeCondition.Check(Player,LocationModel,
            //   CharacterModel) -> false (bon namespace DomainSpecificLanguage.Behaviour.
            //   NodeCondition). L'IA n'a jamais de cible -> aucun NPC n'attaque (marche sur
            //   animaux ET zombies, contrairement a set_AggressionLevel/SetParties).
            NpcPacify,
            // Free Build/Craft : InventoryStacksPrice.Pay(IEntity,IArguments,int) -> no-op
            //   (les stacks ne sont PAS deduits = tu gardes tes materiaux) + Check -> true
            //   (toujours "abordable", meme avec 0). => "la quantite qu'il faut" devient 0.
            PricePay, PriceCheck,
            // Refresh Available : AvailableGoToState.IsRefreshButtonAvailable() -> true
            //   (le bouton refresh de zone reste dispo, hors cooldown -> pour tester).
            RefreshAvail,
            // Unlock Mercenaries / Settlement : MercenaryExistRequirement.OnCheck (ns
            //   Requirement, argc 2) + HasMercenary/MercenaryGrade/MercenaryLevelRequirement.
            //   Check (ns Models.Requirements, argc 1) -> true. Contenu mercenaire debloque.
            MercExist, MercHas, MercGrade, MercLevel,
            // Premium Pass : TrophyRoadPremiumRequirement.OnCheck -> true (piste premium).
            TrophyPremium,
            // Unlock Stations : Simple/GatheringLockModel.get_IsUnlocked (ns Assets.Core.
            //   Models.Unlock, argc 0) -> true. Les stations de room verrouillees (Grinder,
            //   Carpenter's bench, Pressing Machine, Wood Dryer...) sont vues comme debloquees.
            //   + UnlockModel.get_IsUnlocked (le lock generique, aussi utilise par les
            //     coffres -> LootOpenAll ne depend plus de get_IsUnlocked, pas de conflit).
            LockSimple, LockGather, LockUnlock,
            // Settlement rooms/specialisations : les stations (Woodshop Grinder, Carpenter's
            //   bench...) sont gatees par des RoomRequirement (ns ...DomainSpecificLanguage.
            //   Requirement, OnCheck(IEntity,IArguments) argc 2). On force OnCheck -> true.
            LockSpec, LockMinGrade, LockRoomSpec, LockInsideRoom,
            // No Hunger/Thirst : PassiveDecreaseStatBehaviour.DecreaseResource(double) no-op
            //   (ns Client.Models.Resources.Behaviour) -> faim/soif/energie ne baissent plus.
            // Free Ad Skip : AdsModelView.CheckSkipAdsAvailable(EntityContext,string) -> true.
            StatDecrease, AdSkip,
            // VIP (best-effort) : VIPModel.GetVipLevel() (ns Assets.Core.Models.Users.VIP,
            //   argc 0) -> 10. Le jeu te croit VIP niv.10 -> roue (gas station) + zone VIP
            //   accessibles cote client. Les recompenses restent server-authoritative.
            VipLevel,
            // Loot Anyone : OwnerIdChecker.OnCheck(BattleContext,ILocationObject,ILocationObject,
            //   IReasoner) (ns Assets.Core.Models.Users.LocationObjectChecker, argc 4) -> true.
            //   Supprime "You cannot take another character's items" (loot d'autres persos/corps).
            OwnerCheck;

    // Skins de MOTO : BikeSkinModel.get_IsTaken() -> true (ns LdoeClient.Models.Battle.Bikes,
    //   image Kefir.Ldoe.Common.LdoeClient.dll -> resolue via ResolveAnyImage).
    MemoryPatch BikeSkinTaken;

} hexPatches;




int (*get_height)();
int (*get_width)();
int ScreenWidht;
int ScreenHeight;
int screenWidth = 0;
int screenHeight = 0;
ImGuiWindow* g_window = NULL;


bool g_Initialized = false;
int g_Width;
int g_Height;

int g_UnionX = 0, g_UnionY = 0, g_UnionW = 0, g_UnionH = 0;

void *myPlayer = NULL;
void *enemyPlayer = NULL;

