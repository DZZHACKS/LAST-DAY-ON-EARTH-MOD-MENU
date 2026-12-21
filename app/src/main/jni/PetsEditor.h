// =====================================================================
//  PetsEditor.h — Editer les PETS (chiens/chats), interface complete.
//
//  Dump LastDay-v1.49.5 :
//    PetInventoryStack : PetInventoryStackBase<T>  (...InventoryModels.InventoryStack)
//      getters get_Uid/Name/Color/Rank/Gender/PerksCount/Perks/Id ; setters
//      SetName/SetColor/SetRank/SetGender/SetMaxRank/AddPerk. Perks gardes en
//      DOUBLE par le jeu : _perks (List) ET _perksHashset (lu par ContainsPerk /
//      AddPerk) -> un retrait doit toucher les deux. Appels via la CLASSE REELLE.
//    References (Client.Models.References) :
//      <PetColors> @0x4B8 / <PetPerks> @0x4E8 = listes dispo (Dictionary<id,desc>)
//    PetWorkbench (Assets.Core.Models.Builder.Workbench) :
//      _feed @0xF8 (double) = la VRAIE nourriture (le timer = _feed/_consumption)
//    Clavier Android : ActivateKeyboard(buf, size) (Keyboard.h) sur un bouton.
//
//  Offsets resolus en AUTO (repli connu). Heap-walk a la demande, ecriture jeu.
//  Inclure APRES Languages.h, Globals.h, Toast.h, InboxAddItem.h, Keyboard.h.
// =====================================================================
#pragma once

#include <vector>
#include <string>
#include <algorithm>
#include <unordered_set>
#include <unordered_map>
#include <mutex>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "AutoUpdate/Il2CppLiveness.h"
#include "EmbeddedData.h"   // icones embarquees (PetIcons.h, compile a part dans EmbeddedData.cpp)

static const char* PET_IMG   = "Client.dll";
static const char* PET_NS    = "Assets.Core.Models.InventoryModels.InventoryStack";
static const char* PET_CLS   = "PetInventoryStack";
static const char* PET_NSWB  = "Assets.Core.Models.Builder.Workbench";   // PetWorkbench

static size_t off_refs_petcolors     = 0;
static size_t off_refs_petperks      = 0;
static size_t off_refs_petcolorsview = 0;   // References.<PetColorsView>k__BackingField
static size_t off_pcv_desctext       = 0;    // PetColorViewDescription.DescriptionText (cle de loc)
static size_t off_pcv_adulticon      = 0;    // PetColorViewDescription.AdultIconId (nom du sprite)
static size_t off_pet_feed           = 0;    // PetWorkbench._feed (double)
static size_t off_pet_cons           = 0;    // PetWorkbench._consumption (double, par unite de temps)
static size_t off_pet_lastts         = 0;    // PetWorkbench._lastUpdateTs (long : s ou ms)
static size_t off_wb_childlist       = 0;    // PetWorkbench._childPetInventoryStacks (List)
static size_t off_wb_inventories     = 0;    // PetWorkbench._inventories (walk-around, ANCRE vivante)
static size_t off_invs_parts         = 0;    // Inventories.<InventoryParts> (List<IInventory>)
static size_t off_inv_cells          = 0;    // Inventory.<Cells> (List<IInventoryCell>)
static size_t off_cell_stack         = 0;    // InventoryCell.<Stack> (IInventoryStack)
static size_t off_pim_dict           = 0;    // PlayerInventoriesModel._inventories (Dict<string,IInventories>)
static size_t off_pdv_walk           = 0;    // PetsDialogViewDescription.<PetsWalkAroundInventory> (id)
static size_t off_pdv_withyou        = 0;    // PetsDialogViewDescription.<PetsWithYouInventory>   (id)
static const int PET_RANK_MAX        = 10;      // limite de rang (0..10)

// ── ICONES DU JEU (comme les items : sprite -> LoadManager.GetSprite) ──
//  Chien : PetColorViewDescription (References.PetColorsView[couleur]) donne
//          AdultIconId (portrait adulte), PuppyIconId (chiot), ColorIconId (pastille).
//  Perks : PetPerksViewDescription.PerkDescriptions[perk].IconName (objet cree par
//          les dialogues du jeu -> cherche au runtime ; sinon nom suppose = famille).
//  Chat  : CatsDescription.CatBreeds[race].CatIconId / KittenIconId,
//          CatsDescription.CatColorIcons[couleur] (pastille).
//  L'icone embarquee (PetIcons.h) ne sert plus que de DERNIER recours.
static size_t off_pcv_coloricon      = 0;    // PetColorViewDescription.<ColorIconId>
static size_t off_pcv_puppyicon      = 0;    // PetColorViewDescription.<PuppyIconId>
static size_t off_ppv_dict           = 0;    // PetPerksViewDescription.<PerkDescriptions>
static size_t off_pkv_icon           = 0;    // PerkViewDescription.<IconName>
static size_t off_pkv_title          = 0;    // PerkViewDescription.<Title> (terme de localisation)
static size_t off_pkv_desc           = 0;    // PerkViewDescription.<Description> (ILabel)
// Dialogues du jeu : leurs Params contiennent la config des vues de perks
static size_t off_refs_ovdialogs     = 0;    // References.<OverlayDialogs> (Descriptions<OverlayDialogDescription>)
static size_t off_refs_dialogs       = 0;    // References.<Dialogs>        (Descriptions<DialogDescription>)
static size_t off_ovd_params         = 0;    // OverlayDialogDescription.<Params>
static size_t off_dd_params          = 0;    // DialogDescription.<Params>
// Chats (Assets.Core.Models.Cats)
static size_t off_cm_inv             = 0;    // CatsModel._catInventory (IInventories "cats_at_home")
static size_t off_cm_desc            = 0;    // CatsModel._description  (CatsDescription)
static size_t off_cdsc_breeds        = 0;    // CatsDescription.CatBreeds (List<CatBreedDescription>)
static size_t off_cdsc_colors        = 0;    // CatsDescription.CatColorIcons (Dictionary<int,string>)
static size_t off_cdsc_ranks         = 0;    // CatsDescription.RankExperienceRanges (ValueTuple<int,int>[])
static size_t off_cbd_id             = 0;    // CatBreedDescription.<BreedId>
static size_t off_cbd_icon           = 0;    // CatBreedDescription.<CatIconId>
static size_t off_cbd_kicon          = 0;    // CatBreedDescription.<KittenIconId>

struct PetColorIcons { std::string adult, puppy, swatch; };
struct CatRow   { void* stack; std::string name; int gender; int breed; int color; int exp; int rank; bool kitten; };
struct CatBreed { std::string id, icon, kittenIcon; };

// Liste connue des perks CHIEN (base = famille ; maxLvl>1 => id "<base>_<niveau>",
// maxLvl==1 => perk sans niveau, id = "<base>"). Ne sert plus que de COMPLEMENT a la
// vraie liste du jeu (References.PetPerks, cf. PetBuildFamilies).
struct PetPerkDef { const char* base; int maxLvl; };
static const PetPerkDef PET_PERKS[] = {
    {"dog_experience_boost_perk",10}, {"growth_speed_boost_perk",8}, {"dog_consumption_perk",8},
    {"rare_animal_boost_perk",5},     {"rare_items_boost_perk",5},   {"coupling_boost_perk",5},
    {"dog_outdoor_perk",1},           {"dog_weapon_boost_perk",5},   {"horde_attack_perk",1},
    {"zero_consumption_perk",1},      {"coin_master_perk",1},        {"special_consumption_perk",1},
    {"dog_perk_bleed",5},             {"dog_perk_additional_loot",5},{"dog_perk_rottweiler_wearniess",5},
    {"dog_perk_rottweiler_damage",5}, {"dog_perk_senbernar_damage",1},
    {"dog_perk_senbernar_cold_resistant",5}, {"dog_perk_senbernar_warm_consumable_duration",5},
    {"dog_perk_dobermann_spore_resistant",5},{"dog_perk_dobermann_crit_chance",5},
    {"dog_perk_dobermann_mask_plus",5},
};
static const int PET_PERKS_N = (int)(sizeof(PET_PERKS) / sizeof(PET_PERKS[0]));

// Enleve un suffixe de niveau "_<chiffres>" -> la famille (pour l'icone).
static std::string PetPerkBase(const std::string& id) {
    size_t p = id.find_last_of('_');
    if (p != std::string::npos && p + 1 < id.size()) {
        bool digits = true;
        for (size_t i = p + 1; i < id.size(); i++) if (id[i] < '0' || id[i] > '9') { digits = false; break; }
        if (digits) return id.substr(0, p);
    }
    return id;
}

// where : 0 = base (walk around), 1 = avec toi, 2 = chiot (chenil), -1 = inconnu
struct PetRow { void* stack; std::string id; int uid; std::string name; std::string color; int rank; int gender; int perks; int where; std::vector<std::string> curPerks; };

static bool          pet_init = false, pet_resolved = false;
static volatile bool pet_want = false;
static std::mutex          pet_mtx;
static std::vector<PetRow> g_petRows, g_petBack;
static std::vector<std::string> g_petColors, g_petColorsBack;
static std::vector<std::string> g_petPerks,  g_petPerksBack;
static std::unordered_map<std::string,std::string> g_petColorNames, g_petColorNamesBack;  // id -> nom lisible
static std::unordered_map<std::string, PetColorIcons> g_petColorIcons, g_petColorIconsBack;   // couleur -> sprites
static std::unordered_map<std::string, std::string>   g_petPerkIcons,  g_petPerkIconsBack;    // perk -> sprite
static std::unordered_map<std::string, std::string>   g_petPerkNames,  g_petPerkNamesBack;    // perk -> nom traduit
static std::unordered_map<std::string, std::string>   g_petPerkDescs,  g_petPerkDescsBack;    // perk -> description du jeu
static std::vector<CatRow>   g_catRows, g_catBack;
static std::vector<CatBreed> g_catBreeds, g_catBreedsBack;
static std::vector<std::pair<int, std::string>> g_catColors, g_catColorsBack;   // couleur -> sprite pastille
static int   g_catMaxExp = 0, g_catMaxExpBack = 0;   // XP du rang maximum
static void* g_catsModel = nullptr;                  // CatsModel (cache, verifie a chaque usage)
static volatile bool   g_petReady = false;
static volatile int    g_petDbg = 0, g_petWbDbg = 0;
static volatile double g_petFeed = 0.0;
static volatile double g_petFeedDays   = -1.0;  // jours restants (calcul du jeu : GetFeedEndTs) ; <0 = inconnu
static volatile double g_petFeedPerDay = 0.0;   // nourriture consommee par jour ; 0 = inconnu
static void* volatile  g_petFeedWb    = nullptr; // kennel/workbench principal pour la nourriture

// edition — suivi par UID : le jeu peut RECREER le stack apres une modif,
// le pointeur seul devient invalide (panneau qui "bug" jusqu'a re-selection).
static void* volatile pet_target = nullptr;
static volatile int   pet_uidSel = 0;
static bool           pet_page   = false;   // fiche du chien ouverte
static bool           pet_editProfile = false;   // crayon : nom / sexe / rang / couleur
static char  pet_eName[40] = "";
static char  pet_eColor[40] = "";
static char  pet_eFood[24] = "1000";
static int   pet_eGender = 0;
static int   pet_eRank   = 0;

// requete : 0=rien 1=appliquer 2=ajouter perks (lot) 3=set food 4=retirer perks (lot)
//           5=rang 6=remplacer perks (retire pet_qRmPerks puis ajoute pet_qAddPerks)
static volatile int   pet_pend   = 0;
static char  pet_qName[40]  = "";
static char  pet_qColor[40] = "";
// Lots de perks (ids COMPLETS "famille_niveau"). Ecrits par le rendu SEULEMENT
// quand pet_pend == 0 ; le jeu remet pet_pend a 0 apres les avoir traites.
static std::vector<std::string> pet_qAddPerks, pet_qRmPerks;
static volatile int    pet_qRank   = 0;
static volatile int    pet_qGender = 0;
static volatile double pet_qFood   = 0.0;

// ── Onglets + edition des CHATS ──
static int   pet_tab   = 0;                 // 0 = chiens, 1 = chats
static bool  cat_page  = false;             // fiche du chat ouverte
static void* volatile cat_target = nullptr; // stack du chat edite (re-verifie avant d'ecrire)
static char  cat_eName[40] = "";
static int   cat_eGender = 0, cat_eBreed = 0, cat_eColor = 0;
static char  cat_eExp[16] = "";
// requete chat : 0=rien 1=appliquer (nom, sexe, race, couleur) 2=experience
static volatile int cat_pend = 0;
static char  cat_qName[40] = "";
static volatile int cat_qGender = 0, cat_qBreed = 0, cat_qColor = 0, cat_qExp = 0;

static const char*          pet_statusId  = nullptr;
static volatile int pet_statusSeq = 0;
static int          pet_statusSeen = 0;

static size_t PetFieldOff(const char* ns, const char* cls, const char* field, size_t fb) {
    size_t o = Il2CppGetFieldOffset(PET_IMG, ns, cls, field);
    return (o == (size_t)-1 || o < 0x10 || o > 0x1000) ? fb : o;
}
static void PetResolve() {
    if (pet_resolved) return;
    pet_resolved = true;
    off_refs_petcolors     = PetFieldOff("Client.Models.References", "References", "<PetColors>k__BackingField",     0x4B8);
    off_refs_petperks      = PetFieldOff("Client.Models.References", "References", "<PetPerks>k__BackingField",      0x4E8);
    off_refs_petcolorsview = PetFieldOff("Client.Models.References", "References", "<PetColorsView>k__BackingField", 0x4D8);
    off_pcv_desctext       = PetFieldOff("Assets.Core.Models.PetColor.View", "PetColorViewDescription", "<DescriptionText>k__BackingField", 0x28);
    off_pcv_adulticon      = PetFieldOff("Assets.Core.Models.PetColor.View", "PetColorViewDescription", "<AdultIconId>k__BackingField",     0x38);
    off_pet_feed           = PetFieldOff(PET_NSWB, "PetWorkbench", "_feed", 0xF8);
    off_pet_cons           = PetFieldOff(PET_NSWB, "PetWorkbench", "_consumption", 0x100);
    off_pet_lastts         = PetFieldOff(PET_NSWB, "PetWorkbench", "_lastUpdateTs", 0x108);
    off_wb_childlist       = PetFieldOff(PET_NSWB, "PetWorkbench", "_childPetInventoryStacks", 0xF0);
    off_wb_inventories     = PetFieldOff(PET_NSWB, "PetWorkbench", "_inventories", 0xD0);
    off_invs_parts         = PetFieldOff("Assets.Core.Models.InventoryModels", "Inventories", "<InventoryParts>k__BackingField", 0x48);
    off_inv_cells          = PetFieldOff("Assets.Core.Models.InventoryModels.Inventory", "Inventory", "<Cells>k__BackingField", 0x40);
    off_cell_stack         = PetFieldOff("Assets.Core.Models.InventoryModels.InventoryCell", "InventoryCell", "<Stack>k__BackingField", 0x38);
    off_pim_dict           = PetFieldOff("Assets.Core.Models.PlayerInventories", "PlayerInventoriesModel", "_inventories", 0x10);
    off_pdv_walk           = PetFieldOff("Assets.Core.Game.Dialogs.Pets", "PetsDialogViewDescription", "<PetsWalkAroundInventory>k__BackingField", 0x18);
    off_pdv_withyou        = PetFieldOff("Assets.Core.Game.Dialogs.Pets", "PetsDialogViewDescription", "<PetsWithYouInventory>k__BackingField",   0x20);
    // Icones du jeu (chiens / perks)
    off_pcv_coloricon = PetFieldOff("Assets.Core.Models.PetColor.View", "PetColorViewDescription", "<ColorIconId>k__BackingField", 0x30);
    off_pcv_puppyicon = PetFieldOff("Assets.Core.Models.PetColor.View", "PetColorViewDescription", "<PuppyIconId>k__BackingField", 0x40);
    off_ppv_dict      = PetFieldOff("Assets.Core.Game.Dialogs.Pets.DogsAbilities", "PetPerksViewDescription", "<PerkDescriptions>k__BackingField", 0x10);
    off_pkv_icon      = PetFieldOff("Assets.Core.Game.Dialogs.Pets.DogsAbilities", "PerkViewDescription", "<IconName>k__BackingField", 0x30);
    off_pkv_title     = PetFieldOff("Assets.Core.Game.Dialogs.Pets.DogsAbilities", "PerkViewDescription", "<Title>k__BackingField",    0x10);
    off_pkv_desc      = PetFieldOff("Assets.Core.Game.Dialogs.Pets.DogsAbilities", "PerkViewDescription", "<Description>k__BackingField", 0x18);
    off_refs_ovdialogs = PetFieldOff("Client.Models.References", "References", "<OverlayDialogs>k__BackingField", 0x780);
    off_refs_dialogs   = PetFieldOff("Client.Models.References", "References", "<Dialogs>k__BackingField",        0x788);
    off_ovd_params     = PetFieldOff("Assets.Core.Models.Dialogs", "OverlayDialogDescription", "<Params>k__BackingField", 0x30);
    off_dd_params      = PetFieldOff("Assets.Core.Models.Dialogs", "DialogDescription",        "<Params>k__BackingField", 0x58);
    // Chats
    off_cm_inv      = PetFieldOff("Assets.Core.Models.Cats", "CatsModel",       "_catInventory",        0x60);
    off_cm_desc     = PetFieldOff("Assets.Core.Models.Cats", "CatsModel",       "_description",         0x58);
    off_cdsc_breeds = PetFieldOff("Assets.Core.Models.Cats", "CatsDescription", "CatBreeds",            0x60);
    off_cdsc_colors = PetFieldOff("Assets.Core.Models.Cats", "CatsDescription", "CatColorIcons",        0x68);
    off_cdsc_ranks  = PetFieldOff("Assets.Core.Models.Cats", "CatsDescription", "RankExperienceRanges", 0x28);
    off_cbd_id      = PetFieldOff("Assets.Core.Models.Cats", "CatBreedDescription", "<BreedId>k__BackingField",      0x10);
    off_cbd_icon    = PetFieldOff("Assets.Core.Models.Cats", "CatBreedDescription", "<CatIconId>k__BackingField",    0x40);
    off_cbd_kicon   = PetFieldOff("Assets.Core.Models.Cats", "CatBreedDescription", "<KittenIconId>k__BackingField", 0x48);
}

// Resout une cle de localisation via Locale.GetText (image auto-detectee). "" si echec.
static std::string PetLocalize(const std::string& key) {
    if (key.empty()) return "";
    static const char* img = nullptr; static bool tried = false;
    if (!tried) { tried = true; img = Il2CppFindImageOfClass("", "Locale"); }
    if (!img) return "";
    void* k = (void*)Il2CppString::Create(key.c_str());
    if (!k) return "";
    void* r = Il2CppCallStaticPtrObjArg(img, "", "Locale", "GetText", k);
    if (!r) return "";
    return IBReadStr(r);
}

static void* PetRefs() {
    void* refs = nullptr;
    Il2CppGetStaticFieldValue(PET_IMG, "Client.Models.References", "References", "_referenceInstance", &refs);
    if (!refs || (uintptr_t)refs < 0x10000) {
        std::vector<void*> r = Il2CppFindObjects(PET_IMG, "Client.Models.References", "References");
        for (void* o : r) { if (o && (uintptr_t)o > 0x10000) { refs = o; break; } }
    }
    return refs;
}
static void PetDictKeys(void* refs, size_t off, std::vector<std::string>& out) {
    out.clear();
    if (!refs || (uintptr_t)refs < 0x10000) return;
    void* dict = *(void**)((char*)refs + off);
    if (!dict || (uintptr_t)dict < 0x10000) return;
    void* entries = *(void**)((char*)dict + 0x18);
    int   count   = *(int*)((char*)dict + 0x20);
    if (!entries || (uintptr_t)entries < 0x10000 || count < 0 || count > 20000) return;
    char* d = (char*)entries + 0x20;
    for (int i = 0; i < count; i++) {
        char* e = d + (size_t)i * 0x18;
        if (*(int*)(e + 0x0) < 0) continue;
        void* key = *(void**)(e + 0x8);
        if (key) { std::string k = IBReadStr(key); if (!k.empty()) out.push_back(k); }
    }
}
// "Pets/husky_adult_grey" -> "Husky Grey" ; "Pets/corgi_adult" -> "Corgi".
static std::string PetPrettyColorName(std::string s) {
    size_t sl = s.find_last_of('/');
    if (sl != std::string::npos) s = s.substr(sl + 1);
    size_t p;
    while ((p = s.find("adult_")) != std::string::npos) s.erase(p, 6);
    while ((p = s.find("_adult")) != std::string::npos) s.erase(p, 6);
    if (s.empty()) return s;
    for (size_t i = 0; i < s.size(); i++) if (s[i] == '_') s[i] = ' ';
    bool up = true;
    for (size_t i = 0; i < s.size(); i++) {
        if (up && s[i] >= 'a' && s[i] <= 'z') s[i] = (char)(s[i] - 32);
        up = (s[i] == ' ');
    }
    return s;
}

// Lit PetColorsView : pour chaque id de couleur -> nom lisible (DescriptionText localise,
// sinon AdultIconId embelli, sinon l'id). Donne le VRAI nom + le nombre total de couleurs.
static void PetColorViewNames(void* refs, std::unordered_map<std::string,std::string>& out,
                              std::unordered_map<std::string, PetColorIcons>& icons) {
    out.clear();
    icons.clear();
    if (!refs || (uintptr_t)refs < 0x10000) return;
    void* dict = *(void**)((char*)refs + off_refs_petcolorsview);
    if (!dict || (uintptr_t)dict < 0x10000) return;
    void* entries = *(void**)((char*)dict + 0x18);
    int   count   = *(int*)((char*)dict + 0x20);
    if (!entries || (uintptr_t)entries < 0x10000 || count < 0 || count > 20000) return;
    char* d = (char*)entries + 0x20;
    for (int i = 0; i < count; i++) {
        char* e = d + (size_t)i * 0x18;
        if (*(int*)(e + 0x0) < 0) continue;              // slot libre
        void* key = *(void**)(e + 0x8);
        void* val = *(void**)(e + 0x10);
        if (!key || !val || (uintptr_t)val < 0x10000) continue;
        std::string id = IBReadStr(key);
        if (id.empty()) continue;
        {   // sprites du jeu pour cette couleur (portrait adulte / chiot / pastille)
            PetColorIcons ic;
            void* a = *(void**)((char*)val + off_pcv_adulticon);
            void* p = *(void**)((char*)val + off_pcv_puppyicon);
            void* c = *(void**)((char*)val + off_pcv_coloricon);
            if (a) ic.adult  = IBReadStr(a);
            if (p) ic.puppy  = IBReadStr(p);
            if (c) ic.swatch = IBReadStr(c);
            icons[id] = ic;
        }
        std::string name;
        void* dt = *(void**)((char*)val + off_pcv_desctext);
        std::string raw = dt ? IBReadStr(dt) : std::string();
        std::string loc = PetLocalize(raw);
        if (!loc.empty() && loc != raw) name = loc;       // nom traduit
        else {                                            // sinon le sprite adulte, embelli
            void* ai = *(void**)((char*)val + off_pcv_adulticon);
            if (ai) name = IBReadStr(ai);
            if (name.empty()) name = raw;
            name = PetPrettyColorName(name);
        }
        if (!name.empty()) out[id] = name;
    }
}
static void PetReadStrList(void* list, std::vector<std::string>& out) {
    out.clear();
    if (!list || (uintptr_t)list < 0x10000) return;
    void* items = *(void**)((char*)list + 0x10);
    int   size  = *(int*)((char*)list + 0x18);
    if (!items || (uintptr_t)items < 0x10000 || size < 0 || size > 1000) return;
    char* d = (char*)items + 0x20;
    for (int i = 0; i < size; i++) { void* s = *(void**)(d + (size_t)i * 8); if (s) out.push_back(IBReadStr(s)); }
}

// Lit une List<T> managée : d(items)@0x10, size@0x18, data @items+0x20 (ptr x8).
static int PetListPtrs(void* list, void** out, int maxOut) {
    if (!list || (uintptr_t)list < 0x10000) return 0;
    void* items = *(void**)((char*)list + 0x10);
    int   size  = *(int*)((char*)list + 0x18);
    if (!items || (uintptr_t)items < 0x10000 || size < 0) return 0;
    if (size > maxOut) size = maxOut;
    char* d = (char*)items + 0x20;
    int n = 0;
    for (int i = 0; i < size; i++) { void* p = *(void**)(d + (size_t)i * 8); if (p && (uintptr_t)p > 0x10000) out[n++] = p; }
    return n;
}

// Dictionary<string,V> : valeur pour une cle donnee (entries@0x18, count@0x20).
static void* PetDictGet(void* dict, const std::string& key) {
    if (!dict || (uintptr_t)dict < 0x10000 || key.empty()) return nullptr;
    void* entries = *(void**)((char*)dict + 0x18);
    int   count   = *(int*)((char*)dict + 0x20);
    if (!entries || (uintptr_t)entries < 0x10000 || count < 0 || count > 20000) return nullptr;
    char* d = (char*)entries + 0x20;
    for (int i = 0; i < count; i++) {
        char* e = d + (size_t)i * 0x18;
        if (*(int*)(e + 0x0) < 0) continue;
        void* k = *(void**)(e + 0x8);
        if (k && IBReadStr(k) == key) return *(void**)(e + 0x10);
    }
    return nullptr;
}

// Ajoute les stacks d'un IInventories (cand==nullptr => tous), tagges par `where`.
static void PetCollectInv(void* invs, int where, const std::unordered_set<void*>* cand,
                          std::unordered_set<void*>& seen, std::vector<std::pair<void*,int>>& out) {
    if (!invs || (uintptr_t)invs < 0x10000) return;
    void* parts[64];
    int np = PetListPtrs(*(void**)((char*)invs + off_invs_parts), parts, 64);
    for (int p = 0; p < np; p++) {
        void* cells[256];
        int nc = PetListPtrs(*(void**)((char*)parts[p] + off_inv_cells), cells, 256);
        for (int c = 0; c < nc; c++) {
            void* st = *(void**)((char*)cells[c] + off_cell_stack);
            if (st && (!cand || cand->count(st)) && !seen.count(st)) { seen.insert(st); out.push_back({st, where}); }
        }
    }
}

// Sanite d'un pointeur objet il2cpp : aligne + klass pointer plausible.
static bool PetPtrLive(void* p) {
    if (!p || (uintptr_t)p < 0x10000 || ((uintptr_t)p & 0x3)) return false;
    void* klass = *(void**)p;
    return klass && (uintptr_t)klass > 0x10000;
}

// ── ANCRES en cache : les conteneurs IInventories/PetWorkbench sont STABLES
//    pour la session (ils vivent avec le modele joueur). On fait les scans du
//    tas GC (couteux) UNE FOIS, puis on ne re-parcourt que leurs cellules
//    (instantane) -> refresh rapide + toujours l'instance vivante des cellules.
static void* g_wbCached    = nullptr;   // PetWorkbench
static void* g_walkInv     = nullptr;   // IInventories walk-around (base)
static void* g_withYouInv  = nullptr;   // IInventories with-you
static bool  g_anchorsOk   = false;

static void PetResolveAnchors(bool force) {
    if (g_anchorsOk && !force && PetPtrLive(g_walkInv)) return;   // deja bon
    g_anchorsOk = false; g_wbCached = g_walkInv = g_withYouInv = nullptr;

    std::vector<void*> wbs = Il2CppFindObjects(PET_IMG, PET_NSWB, "PetWorkbench");
    for (void* w : wbs) if (PetPtrLive(w)) { g_wbCached = w; break; }
    void* wbInv = g_wbCached ? *(void**)((char*)g_wbCached + off_wb_inventories) : nullptr;

    std::string walkId, withYouId;
    {
        std::vector<void*> pdv = Il2CppFindObjects(PET_IMG, "Assets.Core.Game.Dialogs.Pets", "PetsDialogViewDescription");
        for (void* o : pdv) {
            if (!PetPtrLive(o)) continue;
            void* a = *(void**)((char*)o + off_pdv_walk);
            void* b = *(void**)((char*)o + off_pdv_withyou);
            if (a) walkId    = IBReadStr(a);
            if (b) withYouId = IBReadStr(b);
            if (!walkId.empty()) break;
        }
    }
    if (!walkId.empty()) {
        std::vector<void*> pims = Il2CppFindObjects(PET_IMG, "Assets.Core.Models.PlayerInventories", "PlayerInventoriesModel");
        for (void* pim : pims) {
            if (!PetPtrLive(pim)) continue;
            void* dict = *(void**)((char*)pim + off_pim_dict);
            void* w = PetDictGet(dict, walkId);
            if (!w) continue;
            if (wbInv && w != wbInv) continue;           // copie perimee -> rejetee
            g_walkInv = w; g_withYouInv = PetDictGet(dict, withYouId); break;
        }
    }
    if (!g_walkInv && wbInv) g_walkInv = wbInv;           // au minimum l'ancre du chenil
    g_anchorsOk = (g_walkInv != nullptr);
}

// ── Snapshot (thread du jeu) ── SYSTEME A 3 NIVEAUX ──
// 1) MODELE JOUEUR : PlayerInventoriesModel._inventories[id] avec les ids
//    officiels (PetsDialogViewDescription), VALIDE par l'ancre du chenil
//    (dict[walkId] == PetWorkbench._inventories => modele vivant, pas une
//    copie perimee). Donne exactement les chiens de la base + avec toi.
// 2) Secours : tout stack reference par une cellule d'inventaire vivante.
// 3) Dernier recours : scan memoire brut.
static volatile int g_petSrc = 0;   // 3=ancres, 1=scan brut

// Parcourt UNIQUEMENT les cellules des ancres cachees (aucun scan du tas).
static void PetWalkAnchors(std::vector<std::pair<void*,int>>& live, std::vector<void*>& wbs) {
    std::unordered_set<void*> seen;
    PetCollectInv(g_walkInv,    0, nullptr, seen, live);
    PetCollectInv(g_withYouInv, 1, nullptr, seen, live);
    if (g_wbCached) {
        void* kids[32];
        int nk = PetListPtrs(*(void**)((char*)g_wbCached + off_wb_childlist), kids, 32);
        for (int k = 0; k < nk; k++)
            if (!seen.count(kids[k])) { seen.insert(kids[k]); live.push_back({kids[k], 2}); }
        wbs.push_back(g_wbCached);
    }
}

static volatile bool pet_forceAnchor = false;   // bouton Refresh -> re-resout les ancres
// Collecte les chiens VIVANTS. Rapide via ancres cachees ; scan brut en secours.
static int PetCollectLiveStacks(std::vector<std::pair<void*,int>>& live, std::vector<void*>& wbs) {
    PetResolveAnchors(pet_forceAnchor); pet_forceAnchor = false;
    if (g_anchorsOk) { PetWalkAnchors(live, wbs); if (!live.empty()) return 3; }
    // ancres vides/perimees : on re-resout UNE fois (le joueur a pu (re)charger)
    PetResolveAnchors(true);
    if (g_anchorsOk) { live.clear(); wbs.clear(); PetWalkAnchors(live, wbs); if (!live.empty()) return 3; }
    // dernier recours : scan brut du tas
    live.clear(); wbs.clear();
    std::vector<void*> ps = Il2CppFindObjects(PET_IMG, PET_NS, PET_CLS);
    std::vector<void*> cs = Il2CppFindObjects(PET_IMG, PET_NS, "ChildPetInventoryStack");
    ps.insert(ps.end(), cs.begin(), cs.end());
    for (void* s : ps) if (PetPtrLive(s)) live.push_back({s, -1});
    wbs = Il2CppFindObjects(PET_IMG, PET_NSWB, "PetWorkbench");
    return 1;
}

// Retrouve le POINTEUR VIVANT d'un chien par UID (via cellules cachees = rapide).
static void* PetFindLiveByUid(int uid) {
    if (uid == 0) return nullptr;
    std::vector<std::pair<void*,int>> live; std::vector<void*> wbs;
    PetCollectLiveStacks(live, wbs);
    for (auto& sw : live)
        if (sw.first && Il2CppCallIntGetter(sw.first, "get_Uid") == uid) return sw.first;
    return nullptr;
}

// ── VUES DES PERKS (icone, titre, description) ──────────────────────
//  Le jeu construit PetPerksViewDescription(paramsNode) a l'ouverture de ses
//  dialogues de chien, a partir des Params du dialogue (References.OverlayDialogs
//  / References.Dialogs). On fait EXACTEMENT pareil, une fois : les vraies icones
//  du jeu sans avoir ouvert le dialogue. Repli : un objet deja present dans le
//  tas (dialogue ouvert pendant la partie). Plus aucune icone embarquee.
struct PerkView { std::string icon, name, desc; };
static const char* PET_NS_ABIL = "Assets.Core.Game.Dialogs.Pets.DogsAbilities";

// Titre / texte : terme de localisation -> texte traduit (I2 puis Locale).
// Un texte deja lisible (avec espaces) est garde tel quel.
static std::string PetPerkTitle(const std::string& raw) {
    if (raw.empty()) return "";
    std::string t = IcnTranslateTerm(raw);
    if (t.empty()) { const std::string l = PetLocalize(raw); if (!l.empty() && l != raw) t = l; }
    if (t.empty() && raw.find(' ') != std::string::npos) t = raw;
    return IcnStripRichText(t);
}

// Nom de classe il2cpp d'un objet (klass @0 -> name @0x10).
static const char* PetClassName(void* o) {
    if (!PetPtrLive(o)) return "";
    const char* n = *(const char**)((char*)*(void**)o + 0x10);
    return n ? n : "";
}
// Dictionary<K,V> et ses derives (Descriptions<T>, DebugDictionary...) : meme
// disposition (_entries @0x18, _count @0x20), lue directement.
static bool PetIsDict(void* o) {
    const char* n = PetClassName(o);
    return strstr(n, "Dictionary") != nullptr || strstr(n, "Descriptions") != nullptr;
}

// PerkDescriptions d'un PetPerksViewDescription -> vues. Retourne le nombre lu.
static int PetReadPerkViews(void* ppv, std::unordered_map<std::string, PerkView>& out) {
    if (!PetPtrLive(ppv)) return 0;
    void* dict = *(void**)((char*)ppv + off_ppv_dict);
    if (!PetIsDict(dict)) return 0;
    void* entries = *(void**)((char*)dict + 0x18);
    const int count = *(int*)((char*)dict + 0x20);
    if (!entries || (uintptr_t)entries < 0x10000 || count <= 0 || count > 5000) return 0;
    char* d = (char*)entries + 0x20;
    int n = 0;
    for (int i = 0; i < count; i++) {
        char* e = d + (size_t)i * 0x18;
        if (*(int*)(e + 0x0) < 0) continue;
        void* key = *(void**)(e + 0x8);
        void* val = *(void**)(e + 0x10);
        if (!key || !PetPtrLive(val)) continue;
        const std::string k = IBReadStr(key);
        if (k.empty()) continue;
        PerkView v;
        void* ic = *(void**)((char*)val + off_pkv_icon);
        void* ti = *(void**)((char*)val + off_pkv_title);
        void* lb = *(void**)((char*)val + off_pkv_desc);
        if (ic) v.icon = IBReadStr(ic);
        if (ti && (uintptr_t)ti > 0x10000) v.name = PetPerkTitle(IcnReadStrU8(ti));
        if (PetPtrLive(lb)) {                       // ILabel.GetLabel(entity, args) : anti-crash
            void* pr[2] = { nullptr, nullptr };
            bool ok = false;
            void* s = Il2CppInvokeSafeRet(lb, "GetLabel", 2, pr, &ok);
            if (ok && s) {
                const std::string raw = IcnReadStrU8(s);
                const std::string tr  = PetPerkTitle(raw);
                v.desc = !tr.empty() ? tr : (raw.find(' ') != std::string::npos ? IcnStripRichText(raw) : std::string());
            }
        }
        out[k] = v;
        n++;
    }
    return n;
}

// Construit PetPerksViewDescription(node) comme le dialogue du jeu (anti-crash :
// un node qui ne convient pas leve une exception -> capturee -> 0).
static int PetPerkViewsFromNode(void* node, std::unordered_map<std::string, PerkView>& out) {
    if (!PetIsDict(node)) return 0;
    static const char* img = nullptr;
    if (!img) { img = Il2CppFindImageOfClass(PET_NS_ABIL, "PetPerksViewDescription"); if (!img) img = PET_IMG; }
    void* o = Il2CppCreateClassInstance(img, PET_NS_ABIL, "PetPerksViewDescription");
    if (!o) return 0;
    void* pr[1] = { node };
    bool ok = false;
    Il2CppInvokeSafeRet(o, ".ctor", 1, pr, &ok);
    return ok ? PetReadPerkViews(o, out) : 0;
}

// Dialogues du jeu dont l'id evoque les chiens / perks : leurs Params (ou un
// sous-noeud) donnent la config des vues de perks.
static int PetPerkViewsFromDialogs(void* refs, std::unordered_map<std::string, PerkView>& out) {
    const size_t dictOffs[2]  = { off_refs_ovdialogs, off_refs_dialogs };
    const size_t paramOffs[2] = { off_ovd_params,     off_dd_params };
    for (int t = 0; t < 2; t++) {
        void* dict = *(void**)((char*)refs + dictOffs[t]);
        if (!PetIsDict(dict)) continue;
        void* entries = *(void**)((char*)dict + 0x18);
        const int count = *(int*)((char*)dict + 0x20);
        if (!entries || (uintptr_t)entries < 0x10000 || count <= 0 || count > 5000) continue;
        char* d = (char*)entries + 0x20;
        for (int i = 0; i < count; i++) {
            char* e = d + (size_t)i * 0x18;
            if (*(int*)(e + 0x0) < 0) continue;
            void* key = *(void**)(e + 0x8);
            void* val = *(void**)(e + 0x10);
            if (!key || !PetPtrLive(val)) continue;
            std::string id = IBReadStr(key);
            for (char& c : id) if (c >= 'A' && c <= 'Z') c += 32;
            if (id.find("abilit") == std::string::npos && id.find("perk") == std::string::npos &&
                id.find("pupp")   == std::string::npos && id.find("dog")  == std::string::npos) continue;
            void* params = *(void**)((char*)val + paramOffs[t]);
            if (!PetIsDict(params)) continue;
            if (PetPerkViewsFromNode(params, out) > 0) return (int)out.size();
            // un niveau plus bas : Params["perks"] ou equivalent
            void* pe = *(void**)((char*)params + 0x18);
            const int pc = *(int*)((char*)params + 0x20);
            if (!pe || (uintptr_t)pe < 0x10000 || pc <= 0 || pc > 500) continue;
            char* pd = (char*)pe + 0x20;
            for (int j = 0; j < pc; j++) {
                char* pe2 = pd + (size_t)j * 0x18;
                if (*(int*)(pe2 + 0x0) < 0) continue;
                void* sub = *(void**)(pe2 + 0x10);
                if (PetIsDict(sub) && PetPerkViewsFromNode(sub, out) > 0) return (int)out.size();
            }
        }
    }
    return 0;
}

static void PetLoadPerkViews(void* refs, std::unordered_map<std::string, PerkView>& out) {
    static int s_calls = 0;
    if (!out.empty() || (s_calls++ % 8) != 0) return;   // espace les essais tant que rien n'est trouve
    if (refs && PetPerkViewsFromDialogs(refs, out) > 0) return;
    std::vector<void*> v = Il2CppFindObjects(PET_IMG, PET_NS_ABIL, "PetPerksViewDescription");
    for (void* o : v) if (PetReadPerkViews(o, out) > 0) return;
}

// ── CHATS : CatsModel (un par joueur) -> inventaire "cats_at_home" ──
//    Instance cherchee dans le tas une fois puis gardee en cache (verifiee a
//    chaque usage). Pas de CatsModel (fonction chats pas debloquee) : nouvel
//    essai espace, pour ne pas scanner le tas a chaque refresh.
static void* CatsModelLive() {
    if (PetPtrLive(g_catsModel) && PetPtrLive(*(void**)((char*)g_catsModel + off_cm_inv))) return g_catsModel;
    g_catsModel = nullptr;
    static int s_miss = 0;
    if ((s_miss++ % 8) != 0) return nullptr;
    std::vector<void*> v = Il2CppFindObjects(PET_IMG, "Assets.Core.Models.Cats", "CatsModel");
    for (void* o : v) {
        if (PetPtrLive(o) && PetPtrLive(*(void**)((char*)o + off_cm_inv))) { g_catsModel = o; s_miss = 0; break; }
    }
    return g_catsModel;
}

// Stacks VIVANTS des chats (cellules de l'inventaire des chats).
static void CatCollect(std::vector<void*>& out) {
    out.clear();
    void* cm = CatsModelLive();
    if (!cm) return;
    std::unordered_set<void*> seen;
    std::vector<std::pair<void*, int>> tmp;
    PetCollectInv(*(void**)((char*)cm + off_cm_inv), 0, nullptr, seen, tmp);
    for (auto& p : tmp) if (PetPtrLive(p.first)) out.push_back(p.first);
}

// Snapshot des chats + catalogue (races, couleurs, XP max). Thread du jeu.
static void CatFind(std::vector<CatRow>& rows, std::vector<CatBreed>& breeds,
                    std::vector<std::pair<int, std::string>>& colors, int& maxExp) {
    rows.clear(); breeds.clear(); colors.clear(); maxExp = 0;
    std::vector<void*> stacks;
    CatCollect(stacks);
    void* cm = g_catsModel;
    for (void* s : stacks) {
        CatRow r;
        r.stack  = s;
        r.name   = IcnReadStrU8(Il2CppCallPtrGetter(s, "get_Name"));
        r.gender = Il2CppCallIntGetter(s, "get_Gender");
        r.breed  = Il2CppCallIntGetter(s, "get_Breed");
        r.color  = Il2CppCallIntGetter(s, "get_Color");
        r.exp    = Il2CppCallIntGetter(s, "get_Experience");
        r.kitten = IBReadStr(Il2CppCallPtrGetter(s, "get_Id")).find("kitten") != std::string::npos;
        r.rank   = 0;
        if (cm) {
            int e = r.exp; void* pr[1] = { &e }; bool ok = false;
            void* b = Il2CppInvokeSafeRet(cm, "CalculateRank", 1, pr, &ok);
            if (ok) r.rank = IcnUnboxInt(b);
        }
        rows.push_back(r);
    }
    if (!cm) return;
    void* desc = *(void**)((char*)cm + off_cm_desc);
    if (!PetPtrLive(desc)) return;
    {   // races : List<CatBreedDescription> (l'indice = CatData.Breed)
        void* arr[64];
        void* list = *(void**)((char*)desc + off_cdsc_breeds);
        int n = PetListPtrs(list, arr, 64);
        for (int i = 0; i < n; i++) {
            CatBreed b;
            void* a = *(void**)((char*)arr[i] + off_cbd_id);
            void* c = *(void**)((char*)arr[i] + off_cbd_icon);
            void* k = *(void**)((char*)arr[i] + off_cbd_kicon);
            if (a) b.id = IBReadStr(a);
            if (c) b.icon = IBReadStr(c);
            if (k) b.kittenIcon = IBReadStr(k);
            breeds.push_back(b);
        }
    }
    {   // couleurs : Dictionary<int,string> (entree : hash@0 next@4 cle@8 valeur@0x10)
        void* dict = *(void**)((char*)desc + off_cdsc_colors);
        if (dict && (uintptr_t)dict > 0x10000) {
            void* entries = *(void**)((char*)dict + 0x18);
            int   count   = *(int*)((char*)dict + 0x20);
            if (entries && (uintptr_t)entries > 0x10000 && count >= 0 && count < 1000) {
                char* d = (char*)entries + 0x20;
                for (int i = 0; i < count; i++) {
                    char* e = d + (size_t)i * 0x18;
                    if (*(int*)(e + 0x0) < 0) continue;
                    const int key = *(int*)(e + 0x8);
                    void* val = *(void**)(e + 0x10);
                    colors.push_back({ key, val ? IBReadStr(val) : std::string() });
                }
            }
        }
        std::sort(colors.begin(), colors.end(),
                  [](const std::pair<int, std::string>& x, const std::pair<int, std::string>& y) { return x.first < y.first; });
    }
    {   // XP max = borne haute du dernier rang (ValueTuple<int,int>[] : longueur@0x18, donnees@0x20)
        void* arr = *(void**)((char*)desc + off_cdsc_ranks);
        if (arr && (uintptr_t)arr > 0x10000) {
            const int n = *(int*)((char*)arr + 0x18);
            if (n > 0 && n < 200) {
                const int* p = (const int*)((char*)arr + 0x20);
                for (int i = 0; i < n; i++) if (p[i * 2 + 1] > maxExp) maxExp = p[i * 2 + 1];
            }
        }
    }
}

// Ecrit les modifications d'un chat (thread du jeu). Le stack est RE-VERIFIE dans
// l'inventaire vivant avant toute ecriture (jamais un pointeur perime).
static void CatApply() {
    std::vector<void*> stacks;
    CatCollect(stacks);
    void* t = nullptr;
    for (void* s : stacks) if (s == cat_target) { t = s; break; }
    if (!t) { pet_statusId = TR(pet_failed); pet_statusSeq++; return; }
    bool ok = true;
    if (cat_pend == 1) {
        if (cat_qName[0]) {
            void* str = (void*)Il2CppString::Create(cat_qName);
            bool done = false;
            if (str && g_catsModel) {           // CatsModel.SetName(stack, nom) : voie officielle du jeu
                void* pr[2] = { t, str };
                Il2CppInvokeSafeRet(g_catsModel, "SetName", 2, pr, &done);
            }
            if (!done && str) done = Il2CppInvokeSafeObjArg(t, "SetName", str);
            ok &= done;
        }
        ok &= Il2CppInvokeSafeIntArg(t, "SetGender", cat_qGender);
        ok &= Il2CppInvokeSafeIntArg(t, "SetBreed",  cat_qBreed);
        ok &= Il2CppInvokeSafeIntArg(t, "SetColor",  cat_qColor);
    } else if (cat_pend == 2) {
        ok &= Il2CppInvokeSafeIntArg(t, "SetExperience", cat_qExp);
    }
    pet_statusId = ok ? TR(pet_applied) : TR(pet_failed);
    pet_statusSeq++;
}

static void PetFind() {
    std::vector<PetRow> rows;
    std::vector<std::pair<void*,int>> live;   // (stack, where)
    std::vector<void*> wbs;
    g_petSrc = PetCollectLiveStacks(live, wbs);
    g_petDbg = (int)live.size();

    std::unordered_map<int, size_t> byUid;
    for (auto& sw : live) {
        void* s = sw.first;
        if (!s || (uintptr_t)s < 0x10000) continue;
        int uid = Il2CppCallIntGetter(s, "get_Uid");
        if (uid == 0) continue;
        PetRow r;
        r.stack  = s; r.uid = uid; r.where = sw.second;
        r.name   = IBReadStr(Il2CppCallPtrGetter(s, "get_Name"));
        r.color  = IBReadStr(Il2CppCallPtrGetter(s, "get_Color"));
        r.id     = IBReadStr(Il2CppCallPtrGetter(s, "get_Id"));
        r.rank   = Il2CppCallIntGetter(s, "get_Rank");
        r.gender = Il2CppCallIntGetter(s, "get_Gender");
        r.perks  = Il2CppCallIntGetter(s, "get_PerksCount");
        PetReadStrList(Il2CppCallPtrGetter(s, "get_Perks"), r.curPerks);
        auto it = byUid.find(uid);
        if (it != byUid.end()) rows[it->second] = r;
        else { byUid[uid] = rows.size(); rows.push_back(r); }
    }
    void* refs = PetRefs();
    std::vector<std::string> colors, perks;
    PetDictKeys(refs, off_refs_petcolors, colors);
    PetDictKeys(refs, off_refs_petperks,  perks);
    std::unordered_map<std::string,std::string> colorNames;
    std::unordered_map<std::string, PetColorIcons> colorIcons;
    PetColorViewNames(refs, colorNames, colorIcons);
    // Vues des perks : cache du thread du jeu ; relues si la langue du menu change.
    static std::unordered_map<std::string, PerkView> s_perkViews;
    static int s_perkLang = -1;
    if (s_perkLang != selectedLanguage) { s_perkLang = selectedLanguage; s_perkViews.clear(); }
    PetLoadPerkViews(refs, s_perkViews);
    std::unordered_map<std::string, std::string> perkIcons, perkNames, perkDescs;
    for (const auto& kv : s_perkViews) {
        if (!kv.second.icon.empty()) perkIcons[kv.first] = kv.second.icon;
        if (!kv.second.name.empty()) perkNames[kv.first] = kv.second.name;
        if (!kv.second.desc.empty()) perkDescs[kv.first] = kv.second.desc;
    }
    std::vector<CatRow> cats; std::vector<CatBreed> catBreeds;
    std::vector<std::pair<int, std::string>> catColors; int catMaxExp = 0;
    CatFind(cats, catBreeds, catColors, catMaxExp);

    g_petWbDbg = (int)wbs.size();   // wbs deja trouves plus haut (chiots)
    double feed = 0.0;
    void* bw = nullptr;                                            // chenil le mieux nourri
    for (void* w : wbs) { if (PetPtrLive(w)) { double f = *(double*)((char*)w + off_pet_feed); if (!bw || f > feed) { feed = f; bw = w; } } }
    g_petFeed = feed;
    g_petFeedWb = bw;
    // Duree restante selon le JEU : GetFeedEndTs() - _lastUpdateTs (unite s ou ms
    // selon l'ordre de grandeur de l'horodatage). Sert a l'affichage et au MAX.
    double days = -1.0, perDay = 0.0;
    if (bw) {
        const double cons = *(double*)((char*)bw + off_pet_cons);
        const double last = (double)*(long long*)((char*)bw + off_pet_lastts);
        const double unitDay = (last > 1e11) ? 86400000.0 : 86400.0;
        bool ok = false;
        void* r = Il2CppInvokeSafeRet(bw, "GetFeedEndTs", 0, nullptr, &ok);
        if (ok && r && last > 0.0) {
            const double end = *(double*)((char*)r + 0x10);           // double boxe : valeur @0x10
            if (end > last) days = (end - last) / unitDay;
        }
        if (feed > 0.0 && days > 0.0 && days < 100000.0) perDay = feed / days;
        else if (cons > 0.0 && cons < 1e9)                 perDay = cons * unitDay;
    }
    g_petFeedDays = days;
    g_petFeedPerDay = perDay;

    std::lock_guard<std::mutex> lk(pet_mtx);
    g_petBack.swap(rows); g_petColorsBack.swap(colors); g_petPerksBack.swap(perks);
    g_petColorNamesBack.swap(colorNames);
    g_petColorIconsBack.swap(colorIcons);
    g_petPerkIconsBack.swap(perkIcons);
    g_petPerkNamesBack.swap(perkNames);
    g_petPerkDescsBack.swap(perkDescs);
    g_catBack.swap(cats); g_catBreedsBack.swap(catBreeds); g_catColorsBack.swap(catColors);
    g_catMaxExpBack = catMaxExp;
    g_petReady = true;
}

// Nourriture du chenil. Avant : seul le champ _feed etait ecrit -> le jeu ne
// recalculait pas la fin de nourriture ni l'ecran, et MAX (1e12) depassait
// les dates gerables. Maintenant : SetFeedValue (methode du jeu), puis
// CallUpdateView (rafraichit le chenil), verification par get_FeedValue et
// MarkToSynchronize (sauvegarde). Ecriture du champ seulement en repli.
static void PetSetFood() {
    // Le joueur veut la nourriture du KENNEL. On cible donc d'abord le
    // workbench principal detecte pendant PetFind() au lieu de diffuser sur
    // tous les objets trouves.
    std::vector<void*> targets;
    if (g_petFeedWb && PetPtrLive((void*)g_petFeedWb)) targets.push_back((void*)g_petFeedWb);
    if (targets.empty()) {
        std::vector<void*> wbs = Il2CppFindObjects(PET_IMG, PET_NSWB, "PetWorkbench");
        for (void* w : wbs) if (PetPtrLive(w)) { targets.push_back(w); break; }
    }
    int ok = 0;
    for (void* w : targets) {
        bool set = Il2CppInvokeSafeDoubleArg(w, "SetFeedValue", pet_qFood);
        if (!set) { *(double*)((char*)w + off_pet_feed) = pet_qFood; set = true; }
        Il2CppInvokeSafe0(w, "CallUpdateView");
        double now = 0.0;
        if (Il2CppInvokeSafeDoubleRet(w, "get_FeedValue", &now)) {
            if (now > pet_qFood - 1.0 && now < pet_qFood + 1.0) ok++;
            g_petFeed = now;
        } else if (set) {
            ok++;
            g_petFeed = pet_qFood;
        }
    }
    if (ok > 0) {
        if (g_petFeedPerDay > 0.0) g_petFeedDays = g_petFeed / g_petFeedPerDay;
        snprintf(pet_eFood, sizeof(pet_eFood), "%.0f", g_petFeed);
    }
    IbResync();
    pet_statusId = ok > 0 ? TR(pet_applied) : TR(pet_failed);
    pet_statusSeq++;
}

// Liste des perks du chien : champ _perks (List<string>) lu via la classe REELLE
// (generique : offset resolu sur l'objet) ; repli get_Perks.
static void* PetPerksList(void* t) {
    const size_t o = Il2CppGetFieldOffsetFromObject(t, "_perks");
    if (o != (size_t)-1 && o >= 0x10 && o < 0x400) {
        void* l = *(void**)((char*)t + o);
        if (l && (uintptr_t)l > 0x10000) return l;
    }
    return Il2CppCallPtrGetter(t, "get_Perks");
}
// Retire un perk de la List ET du HashSet du jeu. Avant, seul List.Remove etait
// fait : _perksHashset gardait le perk -> ContainsPerk restait vrai, le re-ajout
// etait refuse et le perk "revenait".
static bool PetRemovePerk(void* t, const std::string& id) {
    void* s = (void*)Il2CppString::Create(id.c_str());
    if (!s) return false;
    void* list = PetPerksList(t);
    const bool ok = list && Il2CppInvokeSafeObjArg(list, "Remove", s);
    const size_t o = Il2CppGetFieldOffsetFromObject(t, "_perksHashset");
    if (o != (size_t)-1 && o >= 0x10 && o < 0x400) {
        void* hs = *(void**)((char*)t + o);
        if (hs && (uintptr_t)hs > 0x10000) Il2CppInvokeSafeObjArg(hs, "Remove", s);
    }
    return ok;
}

// Ajoute des perks (ids complets). Un autre niveau de la MEME famille est retire
// d'abord (un chien n'a qu'un niveau par perk) ; un perk deja present est saute.
static bool PetAddPerks(void* t, const std::vector<std::string>& ids) {
    bool ok = true;
    std::vector<std::string> owned;
    PetReadStrList(PetPerksList(t), owned);
    for (const std::string& id : ids) {
        if (std::find(owned.begin(), owned.end(), id) != owned.end()) continue;   // deja ce niveau
        const std::string base = PetPerkBase(id);
        for (const std::string& o : owned)
            if (o != id && PetPerkBase(o) == base) ok &= PetRemovePerk(t, o);
        void* s = (void*)Il2CppString::Create(id.c_str());
        ok &= (s && Il2CppInvokeSafeObjArg(t, "AddPerk", s));
        PetReadStrList(PetPerksList(t), owned);                                  // etat reel apres l'ajout
    }
    return ok;
}

static void PetApply() {
    if (pet_pend == 3) { PetSetFood(); return; }   // statut pose par PetSetFood (verifie)

    // pointeur VIVANT re-resolu par UID a l'instant T (jamais un pointeur perime)
    void* t = PetFindLiveByUid(pet_uidSel);
    if (!t) { pet_qAddPerks.clear(); pet_qRmPerks.clear(); pet_statusId = TR(pet_failed); pet_statusSeq++; return; }
    pet_target = t;

    bool ok = true;
    if (pet_pend == 1) {
        if (pet_qName[0])  { void* s = (void*)Il2CppString::Create(pet_qName);  ok &= (s && Il2CppInvokeSafeObjArg(t, "SetName",  s)); }
        if (pet_qColor[0]) { void* s = (void*)Il2CppString::Create(pet_qColor); ok &= (s && Il2CppInvokeSafeObjArg(t, "SetColor", s)); }
        ok &= Il2CppInvokeSafeIntArg(t, "SetGender", pet_qGender);
    } else if (pet_pend == 5) {   // RANG isole
        Il2CppInvokeSafeIntArg(t, "SetMaxRank", pet_qRank);   // best-effort (absent sur certains stacks)
        ok &= Il2CppInvokeSafeIntArg(t, "SetRank", pet_qRank);
    } else if (pet_pend == 2) {   // AJOUT de perks (lot)
        ok &= PetAddPerks(t, pet_qAddPerks);
        pet_qAddPerks.clear();
        IbResync();
    } else if (pet_pend == 4) {   // RETRAIT de perks (lot) : List + HashSet
        for (const std::string& id : pet_qRmPerks) ok &= PetRemovePerk(t, id);
        pet_qRmPerks.clear();
        IbResync();
    } else if (pet_pend == 6) {   // REMPLACER : retire les perks choisis PUIS ajoute les nouveaux
        for (const std::string& id : pet_qRmPerks) ok &= PetRemovePerk(t, id);
        ok &= PetAddPerks(t, pet_qAddPerks);
        pet_qRmPerks.clear();
        pet_qAddPerks.clear();
        IbResync();
    }
    pet_statusId = ok ? TR(pet_applied) : TR(pet_failed);
    pet_statusSeq++;
}

// Apres une modif : le jeu applique la valeur puis (parfois) recree le stack via
// echo serveur. On sonde plusieurs fois (chaque refresh est desormais quasi
// gratuit grace aux ancres cachees) pour capter la mise a jour des qu'elle arrive.
static int pet_pollLeft = 0, pet_pollTick = 0;
static void PetTick() {
    PetResolve();
    if (pet_pend) { PetApply(); pet_pend = 0; pet_want = true; pet_pollLeft = 10; pet_pollTick = 6; return; }
    if (cat_pend) { CatApply(); cat_pend = 0; pet_want = true; pet_pollLeft = 6;  pet_pollTick = 6; return; }
    if (pet_pollLeft > 0 && --pet_pollTick <= 0) { pet_want = true; pet_pollTick = 6; pet_pollLeft--; }
    if (pet_want) { pet_want = false; PetFind(); }
}
void PetsEditorGameTick() { if (!pet_init) return; PetTick(); }

// ─────────────────────────────────────────────────────────────────────
//  UI
// ─────────────────────────────────────────────────────────────────────
// Champ tactile style ZUKE BR (tap -> clavier).
static void PetKbField(const char* id, char* buf, size_t sz, float w) {
    char fid[48];
    snprintf(fid, sizeof(fid), "###pf_%s", id);
    ZukeBR::Field(fid, buf, sz, w, "...");
}

// ── Icones : assets de l'APK (assets/ldoe_pets/{colors,perks,breeds}/<id>.png),
//    sinon fallback /sdcard/ldoe_pets/... . Chargees a la demande (render = GL) + cachees.
static std::unordered_map<std::string, ImTextureID> g_petIcons;

static ImTextureID PetTexUpload(unsigned char* data, int w, int h) {
    if (!data || w <= 0 || h <= 0) return (ImTextureID)0;
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    return (ImTextureID)(intptr_t)tex;
}
// Icone via les donnees EMBARQUEES (PetIcons.h) -> decode PNG -> texture GL.
static ImTextureID PetIcon(const char* folder, const std::string& id) {
    if (id.empty()) return (ImTextureID)0;
    std::string key = std::string(folder) + "/" + id;
    auto it = g_petIcons.find(key);
    if (it != g_petIcons.end()) return it->second;
    ImTextureID t = (ImTextureID)0;
    const unsigned char* d = nullptr; int len = 0;
    if (Emb_PetIconRaw(folder, id.c_str(), &d, &len) && d && len > 0) {
        int w = 0, h = 0, n = 0;
        stbi_uc* px = stbi_load_from_memory(d, len, &w, &h, &n, 4);
        if (px) { t = PetTexUpload(px, w, h); stbi_image_free(px); }
    }
    g_petIcons[key] = t;
    return t;
}
// ── Icones : sprite DU JEU d'abord (meme pipeline que les items), icone
//    embarquee (PetIcons.h) seulement si le jeu n'a pas ce sprite. *loading =
//    true tant que le sprite charge (afficher l'arc d'attente, pas le repli).
static ImTextureID PetTex(const std::string& sprite, bool guess, const char* folder,
                          const std::string& embeddedId, bool* loading) {
    if (loading) *loading = false;
    if (!sprite.empty()) {
        int st = ICN_NONE;
        ImTextureID t = IcnSpriteTexture(sprite, guess, &st);
        if (t) return t;
        if (st != ICN_FAILED) { if (loading) *loading = true; return (ImTextureID)0; }
    }
    return (folder && !embeddedId.empty()) ? PetIcon(folder, embeddedId) : (ImTextureID)0;
}

// Image carree (ou placeholder ZUKE BR anime tant que ca charge).
static void PetImage(ImTextureID t, bool loading, float size) {
    if (t) { ImGui::Image(t, ImVec2(size, size)); return; }
    IcnPlaceholderAt(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), ImVec2(size, size), !loading);
    ImGui::Dummy(ImVec2(size, size));
}

// Sprites des chiens / perks / chats (descriptions du jeu, lues par PetFind / CatFind).
static std::string PetDogSprite(const std::string& color, bool puppy) {
    auto it = g_petColorIcons.find(color);
    if (it == g_petColorIcons.end()) return "";
    return (puppy && !it->second.puppy.empty()) ? it->second.puppy : it->second.adult;
}
static std::string PetSwatchSprite(const std::string& color) {
    auto it = g_petColorIcons.find(color);
    return (it == g_petColorIcons.end()) ? std::string() : it->second.swatch;
}
// Les perks utilisent EXCLUSIVEMENT les sprites de la version du jeu en cours.
// Aucun fichier PNG de perk embarque : en cas de sprite absent, PerkIconRound
// affiche une patte neutre dessinee par Font Awesome (pas un asset de perk).
static ImTextureID PetPerkTex(const std::string& perk, bool* loading) {
    if (loading) *loading = false;
    const std::string base = PetPerkBase(perk);
    const std::string keys[3] = { perk, base, base + "_1" };
    for (const std::string& k : keys) {
        auto it = g_petPerkIcons.find(k);
        if (it != g_petPerkIcons.end() && !it->second.empty()) {
            bool oneLoading = false;
            ImTextureID tex = PetTex(it->second, false, nullptr, "", &oneLoading);
            if (tex) return tex;
            if (loading && oneLoading) *loading = true;
        }
    }
    // Certains jeux utilisent le nom de famille comme nom du sprite.
    bool fallbackLoading = false;
    ImTextureID tex = PetTex(base, true, nullptr, "", &fallbackLoading);
    if (loading && fallbackLoading) *loading = true;
    return tex;
}
static const CatBreed* CatBreedAt(int i) { return (i >= 0 && i < (int)g_catBreeds.size()) ? &g_catBreeds[i] : nullptr; }
static std::string CatSprite(int breed, bool kitten) {
    const CatBreed* b = CatBreedAt(breed);
    if (!b) return "";
    return (kitten && !b->kittenIcon.empty()) ? b->kittenIcon : b->icon;
}
// "cat_breed_tabby" -> "Tabby" (lisible, sans texte en dur).
static std::string CatBreedLabel(int i) {
    const CatBreed* b = CatBreedAt(i);
    if (!b || b->id.empty()) { char t[16]; snprintf(t, sizeof(t), "#%d", i); return t; }
    std::string s = b->id;
    const char* drop[] = { "cat_breed_", "breed_", "cat_" };
    for (const char* d : drop) if (s.rfind(d, 0) == 0) { s.erase(0, strlen(d)); break; }
    for (char& ch : s) if (ch == '_') ch = ' ';
    bool up = true;
    for (char& ch : s) { if (up && ch >= 'a' && ch <= 'z') ch = (char)(ch - 32); up = (ch == ' '); }
    return s;
}

// Case de grille (couleur, perk, race) : icone du jeu, rouge ZUKE BR si choisie.
// Tooltip = nom au survol / appui. fallback = texte si aucune icone.
static bool PetGridBtn(const char* idstr, ImTextureID t, bool loading, const char* fallback,
                       const char* tip, float sz, bool sel) {
    const float s = ZukeBR::S();
    ImGui::PushID(idstr);
    const float pad = 4.0f * s;
    const bool clicked = ImGui::InvisibleButton("##g", ImVec2(sz + pad * 2.0f, sz + pad * 2.0f));
    const bool hover = ImGui::IsItemHovered();
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = 9.0f * s;
    dl->AddRectFilled(a, b, sel ? IM_COL32(150, 16, 26, 245) : hover ? IM_COL32(58, 16, 23, 245) : IM_COL32(26, 10, 15, 235), rr);
    dl->AddRect(a, b, sel ? ZukeBR::kRedLight : hover ? ZukeBR::kRedLight : IM_COL32(110, 18, 26, 200), rr, 0, sel ? 2.0f : 1.0f);
    const ImVec2 ia(a.x + pad, a.y + pad), ib(b.x - pad, b.y - pad);
    if (t) dl->AddImage(t, ia, ib);
    else if (loading) IcnPlaceholderAt(dl, ia, ImVec2(ib.x - ia.x, ib.y - ia.y), false);
    else ImGui::RenderTextClipped(ia, ib, fallback, NULL, NULL, ImVec2(0.5f, 0.5f), NULL);
    if (hover || ImGui::IsItemActive()) ImGui::SetTooltip("%s", tip);
    ImGui::PopID();
    return clicked;
}

// Grille d'icones : retour a la ligne selon la largeur disponible.
static void PetGridNext(int i, float sz) {
    const float step = sz + 8.0f * ZukeBR::S() + ImGui::GetStyle().ItemSpacing.x;
    int perRow = (int)(ImGui::GetContentRegionAvail().x / step); if (perRow < 1) perRow = 1;
    if (i % perRow != 0) ImGui::SameLine();
}

// ────────────────────────────────
//  PERK MANAGER (maquette ZUKE BR)
//    3 modes : Ajouter / Remplacer / Supprimer.
//    gauche : perks actuels (cases) ; droite : panneau du mode ;
//    bas : Annuler | Supprimer la selection (confirmation) | Ajouter / Remplacer.
//  Icones, noms et descriptions = ceux du JEU (vues de perks, PetLoadPerkViews).
//  Familles lues dans le jeu (References.PetPerks) ; un perk deja possede
//  passe au niveau choisi (l'ancien niveau est retire).
// ────────────────────────────────
struct PerkFam { std::string base; int maxLvl; };            // maxLvl 0 = perk sans niveau
struct PerkReq { std::string base; int level; int maxLvl; };
enum { PK_ADD = 0, PK_REPLACE, PK_DELETE };
static std::vector<PerkFam>            g_perkFams;
static int                             pk_mode = PK_ADD;
static char                            pk_search[48] = "";       // picker "Ajouter"
static char                            pk_repSearch[48] = "";    // picker "Remplacer par"
static std::vector<PerkReq>            pk_sel;                   // a ajouter (un niveau chacun)
static std::unordered_set<std::string> pk_selSet;
static std::vector<PerkReq>            pk_rep;                   // remplacants (1, ou N en un-pour-un)
static std::unordered_set<std::string> pk_repSet;
static bool                            pk_oneForOne = false;     // false = tous par UN perk
static bool                            pk_repPick = true;        // liste "Remplacer par" ouverte
static std::unordered_set<std::string> pk_curSel;                // perks ACTUELS coches (ids complets)
static std::vector<std::string>        pk_delSnap;               // cibles du popup de suppression
static bool                            pk_wantDelConfirm = false;
static const int PET_PERKS_SAFE = 4;                             // au-dela, l'ecran du chien en jeu peut planter

static int PetPerkLevel(const std::string& id) {
    const std::string b = PetPerkBase(id);
    return (b.size() < id.size()) ? atoi(id.c_str() + b.size() + 1) : 0;
}
static std::string PetPerkId(const std::string& base, int level) {
    if (level <= 0) return base;
    char b[16]; snprintf(b, sizeof(b), "_%d", level);
    return base + b;
}
// Familles = ids du jeu groupes par base (niveau max = plus grand suffixe),
// completees par la liste connue (PET_PERKS) si le jeu ne donne pas les niveaux.
static void PetBuildFamilies() {
    std::unordered_map<std::string, int> lv;
    std::vector<std::string> order;
    for (const std::string& id : g_petPerks) {
        const std::string b = PetPerkBase(id);
        const int l = PetPerkLevel(id);
        auto it = lv.find(b);
        if (it == lv.end()) { lv[b] = l; order.push_back(b); }
        else if (l > it->second) it->second = l;
    }
    for (int i = 0; i < PET_PERKS_N; i++) {
        const std::string b = PET_PERKS[i].base;
        const int m = PET_PERKS[i].maxLvl > 1 ? PET_PERKS[i].maxLvl : 0;
        auto it = lv.find(b);
        if (it == lv.end()) { lv[b] = m; order.push_back(b); }
        else if (it->second == 0 && m > 0) it->second = m;
    }
    std::sort(order.begin(), order.end());
    g_perkFams.clear();
    for (const std::string& b : order) g_perkFams.push_back({ b, lv[b] });
}
static int PetFamMax(const std::string& base) {
    for (const PerkFam& f : g_perkFams) if (f.base == base) return f.maxLvl;
    return 0;
}
// "dog_perk_rottweiler_damage" -> "Rottweiler Damage" (repli si le jeu n'a pas donne de titre).
static std::string PetPrettyPerk(std::string s) {
    const char* drop[] = { "dog_perk_", "perk_", "dog_" };
    for (const char* d : drop) if (s.rfind(d, 0) == 0) { s.erase(0, strlen(d)); break; }
    if (s.size() > 5 && s.compare(s.size() - 5, 5, "_perk") == 0) s.erase(s.size() - 5);
    for (char& c : s) if (c == '_') c = ' ';
    bool up = true;
    for (char& c : s) { if (up && c >= 'a' && c <= 'z') c = (char)(c - 32); up = (c == ' '); }
    return s;
}
// Texte d'une carte (nom / description) : id exact, sa famille, puis le niveau 1.
static std::string PetPerkLookup(const std::unordered_map<std::string, std::string>& m, const std::string& id) {
    const std::string b = PetPerkBase(id);
    const std::string keys[3] = { id, b, b + "_1" };
    for (const std::string& k : keys) {
        auto it = m.find(k);
        if (it != m.end() && !it->second.empty()) return it->second;
    }
    return "";
}
static std::string PetPerkName(const std::string& id) {
    const std::string n = PetPerkLookup(g_petPerkNames, id);
    return n.empty() ? PetPrettyPerk(PetPerkBase(id)) : n;
}
static std::string PetPerkDesc(const std::string& id) { return PetPerkLookup(g_petPerkDescs, id); }

static void PkToggle(std::vector<PerkReq>& v, std::unordered_set<std::string>& set, const PerkFam& f, bool on) {
    if (on) { if (set.insert(f.base).second) v.push_back({ f.base, f.maxLvl, f.maxLvl }); return; }
    if (!set.erase(f.base)) return;
    for (size_t i = 0; i < v.size(); i++)
        if (v[i].base == f.base) { v.erase(v.begin() + i); return; }
}

// Icone de perk RONDE (comme dans le jeu) : disque sombre + anneau + sprite du
// jeu. Sans sprite : arc de chargement, ou une patte si le jeu n'en a pas.
static void PerkIconRound(ImDrawList* dl, const std::string& perk, ImVec2 a, float sz, bool accent) {
    using namespace ZukeBR;
    const ImVec2 c(a.x + sz * 0.5f, a.y + sz * 0.5f);
    const float r = sz * 0.5f;
    dl->AddCircleFilled(c, r, IM_COL32(30, 16, 22, 245), 32);
    bool ld = false;
    const ImTextureID t = PetPerkTex(perk, &ld);
    const float in = sz * 0.16f;
    if (t) {
        dl->AddImage(t, ImVec2(a.x + in, a.y + in), ImVec2(a.x + sz - in, a.y + sz - in));
    } else if (ld) {
        const float tt = (float)ImGui::GetTime() * 3.0f;
        dl->PathClear();
        dl->PathArcTo(c, r * 0.45f, tt, tt + IM_PI * 1.3f, 16);
        dl->PathStroke(IM_COL32(255, 90, 95, 190), 0, 2.0f);
    } else {
        const float gs = sz * 0.45f;
        const ImVec2 gz = ImGui::GetFont()->CalcTextSizeA(gs, FLT_MAX, 0.0f, ICON_FA_PAW);
        dl->AddText(ImGui::GetFont(), gs, ImVec2(c.x - gz.x * 0.5f, c.y - gz.y * 0.5f), kMuted, ICON_FA_PAW);
    }
    dl->AddCircle(c, r, accent ? kRedLight : IM_COL32(150, 30, 40, 200), 32, accent ? 1.8f : 1.2f);
}

// Ligne de perk tactile : [case] (o) nom + id ........ [pastille]. Retourne le clic.
static bool PetPerkRow(const char* idStr, const std::string& perk, const char* name, const char* sub,
                       const char* badge, bool badgeAccent, bool checked, bool showCheck, float h) {
    using namespace ZukeBR;
    const float s = S();
    ImGui::PushID(idStr);
    const ImVec2 a = ImGui::GetCursorScreenPos();
    const float w = ImMax(ImGui::GetContentRegionAvail().x, 60.0f * s);
    const bool clicked = ImGui::InvisibleButton("##row", ImVec2(w, h));
    const bool hover = ImGui::IsItemHovered();
    const ImVec2 b(a.x + w, a.y + h);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = 10.0f * s;
    dl->AddRectFilled(a, b, checked ? IM_COL32(88, 11, 19, 238) : hover ? IM_COL32(46, 13, 21, 236) : IM_COL32(19, 9, 13, 218), rr);
    dl->AddRect(a, b, checked ? kRedLight : IM_COL32(86, 16, 22, 175), rr, 0, checked ? 1.6f : 1.0f);
    float x = a.x + 10.0f * s;
    if (showCheck) {
        const float cs = 24.0f * s;
        CheckVisual(dl, ImVec2(x, a.y + (h - cs) * 0.5f), cs, checked, false, hover);
        x += cs + 10.0f * s;
    }
    const float ih = h - 10.0f * s;
    PerkIconRound(dl, perk, ImVec2(x, a.y + 5.0f * s), ih, checked);
    float bw = 0.0f;
    if (badge && badge[0]) {
        const ImVec2 ts = ImGui::CalcTextSize(badge);
        bw = ts.x + 16.0f * s;
        const float bh = ts.y + 8.0f * s;
        const ImVec2 p0(b.x - 10.0f * s - bw, a.y + (h - bh) * 0.5f);
        dl->AddRectFilled(p0, ImVec2(p0.x + bw, p0.y + bh), badgeAccent ? IM_COL32(52, 9, 16, 240) : IM_COL32(32, 18, 24, 235), 8.0f * s);
        dl->AddRect(p0, ImVec2(p0.x + bw, p0.y + bh), badgeAccent ? IM_COL32(200, 40, 50, 220) : kBorder, 8.0f * s, 0, 1.0f);
        dl->AddText(ImVec2(p0.x + 8.0f * s, p0.y + 4.0f * s), kText, badge);
    }
    const float tx = x + ih + 12.0f * s;
    const float fs = ImGui::GetFontSize();
    const float maxX = b.x - 18.0f * s - bw;
    if (sub && sub[0]) {
        TextAt(dl, ImVec2(tx, a.y + h * 0.5f - fs - 1.0f * s), kText, name, maxX);
        TextAt(dl, ImVec2(tx, a.y + h * 0.5f + 2.0f * s), kMuted, sub, maxX, 0.82f);
    } else {
        TextAt(dl, ImVec2(tx, a.y + (h - fs) * 0.5f), kText, name, maxX);
    }
    ImGui::PopID();
    return clicked;
}

// En-tete de panneau : icone rouge + titre ; bouton optionnel a droite (retourne
// son clic) ; sous-titre discret dessous.
static bool PmTitle(const char* icon, const char* title, const char* sub, const char* action = nullptr) {
    using namespace ZukeBR;
    const float s = S();
    bool hit = false;
    ImGui::SetWindowFontScale(1.12f);
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kRed), "%s", icon);
    ImGui::SameLine(0.0f, 10.0f * s);
    ImGui::TextColored(ColText(), "%s", title);
    ImGui::SetWindowFontScale(1.0f);
    if (action) {
        const float bw = ImGui::CalcTextSize(action, ImGui::FindRenderedTextEnd(action)).x + 30.0f * s;
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - bw));
        hit = Btn(action, ImVec2(bw, 0.0f), BTN_DANGER);
    }
    if (sub && sub[0]) Note(sub);
    return hit;
}

// Pastilles des perks choisis (icone ronde + nom + x), retour a la ligne auto.
// Toucher une pastille la retire : retourne son index (-1 sinon).
static int PerkChips(const char* tag, const std::vector<std::string>& ids) {
    using namespace ZukeBR;
    const float s = S();
    ImGui::PushID(tag);
    const float h = ImGui::GetFrameHeight() + 8.0f * s;
    const float avail = ImGui::GetContentRegionAvail().x;
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    const float xw = ImGui::CalcTextSize(ICON_FA_XMARK).x;
    float x = 0.0f;
    int hit = -1;
    for (int i = 0; i < (int)ids.size(); i++) {
        const std::string lbl = Ellipsize(PetPerkName(ids[i]).c_str(), ImMax(40.0f * s, avail - h - xw - 40.0f * s));
        const float w = h + 6.0f * s + ImGui::CalcTextSize(lbl.c_str()).x + 12.0f * s + xw + 12.0f * s;
        if (i > 0) { if (x + sp + w <= avail) { ImGui::SameLine(0.0f, sp); x += sp; } else x = 0.0f; }
        ImGui::PushID(i);
        if (ImGui::InvisibleButton("##chip", ImVec2(w, h))) hit = i;
        const bool hv = ImGui::IsItemHovered();
        const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(a, b, hv ? IM_COL32(60, 14, 22, 240) : IM_COL32(26, 10, 15, 235), h * 0.5f);
        dl->AddRect(a, b, IM_COL32(150, 22, 30, 210), h * 0.5f, 0, 1.2f);
        PerkIconRound(dl, ids[i], ImVec2(a.x + 4.0f * s, a.y + 4.0f * s), h - 8.0f * s, false);
        const float fs = ImGui::GetFontSize();
        dl->AddText(ImVec2(a.x + h + 6.0f * s, (a.y + b.y - fs) * 0.5f), kText, lbl.c_str());
        dl->AddText(ImVec2(b.x - 12.0f * s - xw, (a.y + b.y - fs) * 0.5f), kRedLight, ICON_FA_XMARK);
        ImGui::PopID();
        x += w;
    }
    ImGui::PopID();
    return hit;
}

// Familles visibles pour une recherche (nom affiche OU id).
static void PerkVisible(const char* search, std::vector<int>& vis) {
    vis.clear();
    for (int i = 0; i < (int)g_perkFams.size(); i++) {
        const PerkFam& f = g_perkFams[i];
        if (search[0] && !ZukeBR::IpContainsCI(f.base, search) && !ZukeBR::IpContainsCI(PetPerkName(f.base), search)) continue;
        vis.push_back(i);
    }
}

// Liste cherchable des perks du jeu. Retourne l'index de famille touche (-1 sinon).
static int PerkPicker(const char* tag, const PetRow* cur, char* search, size_t ss,
                      const std::unordered_set<std::string>& onSet, std::vector<int>& vis, float listH) {
    using namespace ZukeBR;
    const float s = S();
    ImGui::PushID(tag);
    Search("###s", search, ss, -1.0f);
    PerkVisible(search, vis);
    int hit = -1;
    BeginList("##l", ImVec2(0.0f, listH));
    {
        const float rh = 50.0f * s;
        ImGuiListClipper clip;
        clip.Begin((int)vis.size());
        while (clip.Step())
            for (int n = clip.DisplayStart; n < clip.DisplayEnd; n++) {
                const PerkFam& f = g_perkFams[vis[n]];
                int ownLv = -1;                                   // niveau deja possede (meme famille)
                for (const std::string& c : cur->curPerks) if (PetPerkBase(c) == f.base) { ownLv = PetPerkLevel(c); break; }
                char badge[40] = "";
                if (ownLv > 0)         snprintf(badge, sizeof(badge), ICON_FA_CHECK " %s %d", TR(pk_lv), ownLv);
                else if (ownLv == 0)   snprintf(badge, sizeof(badge), "%s", ICON_FA_CHECK);
                else if (f.maxLvl > 0) snprintf(badge, sizeof(badge), "%s 1-%d", TR(pk_lv), f.maxLvl);
                const std::string nm = PetPerkName(f.base);
                char rid[24]; snprintf(rid, sizeof(rid), "pf%d", vis[n]);
                if (PetPerkRow(rid, f.base, nm.c_str(), f.base.c_str(), badge, ownLv >= 0,
                               onSet.count(f.base) != 0, true, rh)) hit = vis[n];
            }
        if (vis.empty()) Note(TR(bp_none));
    }
    EndList();
    ImGui::PopID();
    return hit;
}

// Perks choisis avec un NIVEAU chacun : (o) [n.] nom ... [-] Lv x/y [+] [x].
static void PerkLevelList(const char* tag, std::vector<PerkReq>& v, std::unordered_set<std::string>& set, bool numbered) {
    using namespace ZukeBR;
    const float s = S();
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    ImGui::PushID(tag);
    int drop = -1;
    const float ih = 34.0f * s;
    const float bh = ImGui::GetFrameHeight() + 6.0f * s;
    const float lvW = 88.0f * s;
    for (int k = 0; k < (int)v.size(); k++) {
        PerkReq& r = v[k];
        ImGui::PushID(r.base.c_str());
        ImDrawList* dl = ImGui::GetWindowDrawList();
        PerkIconRound(dl, r.base, ImGui::GetCursorScreenPos(), ih, true);
        ImGui::Dummy(ImVec2(ih, ih));
        ImGui::SameLine();
        const float ctrlW = (r.maxLvl > 0 ? 2.0f * bh + lvW + 3.0f * sp : 0.0f) + bh;
        char nb[160];
        if (numbered) snprintf(nb, sizeof(nb), "%d. %s", k + 1, PetPerkName(r.base).c_str());
        else          snprintf(nb, sizeof(nb), "%s", PetPerkName(r.base).c_str());
        const std::string nm = Ellipsize(nb, ImGui::GetContentRegionAvail().x - ctrlW - sp);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(nm.c_str());
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - ctrlW));
        if (r.maxLvl > 0) {
            if (IconBtn(ICON_FA_MINUS "###lm", BTN_SECONDARY, r.level > 1)) r.level--;
            ImGui::SameLine();
            const ImVec2 q = ImGui::GetCursorScreenPos();
            ImGui::Dummy(ImVec2(lvW, bh));
            char lv[32]; snprintf(lv, sizeof(lv), "%s %d/%d", TR(pk_lv), r.level, r.maxLvl);
            const ImVec2 ts = ImGui::CalcTextSize(lv);
            dl->AddRectFilled(q, ImVec2(q.x + lvW, q.y + bh), IM_COL32(52, 9, 16, 235), 9.0f * s);
            dl->AddRect(q, ImVec2(q.x + lvW, q.y + bh), kRedLight, 9.0f * s, 0, 1.2f);
            dl->AddText(ImVec2(q.x + (lvW - ts.x) * 0.5f, q.y + (bh - ts.y) * 0.5f), kText, lv);
            ImGui::SameLine();
            if (IconBtn(ICON_FA_PLUS "###lp", BTN_PRIMARY, r.level < r.maxLvl)) r.level++;
            ImGui::SameLine();
        }
        if (IconBtn(ICON_FA_XMARK "###x", BTN_DANGER)) drop = k;
        ImGui::PopID();
    }
    if (drop >= 0 && drop < (int)v.size()) {
        set.erase(v[drop].base);
        v.erase(v.begin() + drop);
    }
    ImGui::PopID();
}

// ── Panneau gauche : perks ACTUELS ──
static void PmCurrent(const PetRow* cur, float sc) {
    using namespace ZukeBR;
    const int n = (int)cur->curPerks.size();
    BeginBox("##pm_cur");
    char t[64]; snprintf(t, sizeof(t), "%s (%d/%d)", TR(pet_current), n, PET_PERKS_SAFE);
    PmTitle(ICON_FA_PUZZLE_PIECE, t, pk_mode == PK_ADD ? TR(pm_cur_add) : pk_mode == PK_REPLACE ? TR(pm_cur_rep) : TR(pm_cur_del));
    if (n > PET_PERKS_SAFE) {
        ImGui::PushStyleColor(ImGuiCol_Text, ColBad());
        ImGui::TextWrapped(ICON_FA_TRIANGLE_EXCLAMATION "  %s", TR(pk_warn_max));
        ImGui::PopStyleColor();
    }
    if (n == 0) Note(TR(pk_none));
    const bool chk = (pk_mode != PK_ADD);
    for (int k = 0; k < n; k++) {
        const std::string& id = cur->curPerks[k];
        const int lv = PetPerkLevel(id);
        const int mx = PetFamMax(PetPerkBase(id));
        char badge[32] = "";
        if (lv > 0 && mx > 0) snprintf(badge, sizeof(badge), "%s %d/%d", TR(pk_lv), lv, mx);
        else if (lv > 0)      snprintf(badge, sizeof(badge), "%s %d", TR(pk_lv), lv);
        char rid[24]; snprintf(rid, sizeof(rid), "pc%d", k);
        const std::string nm = PetPerkName(id);
        const bool on = chk && pk_curSel.count(id) != 0;
        if (PetPerkRow(rid, id, nm.c_str(), id.c_str(), badge, true, on, chk, 50.0f * sc) && chk) {
            if (on) pk_curSel.erase(id); else pk_curSel.insert(id);
        }
    }
    EndBox();
}

// ── Panneau droit : AJOUTER ──
static void PmAdd(const PetRow* cur, float sc) {
    using namespace ZukeBR;
    BeginBox("##pm_add");
    PmTitle(ICON_FA_CIRCLE_PLUS, TR(pk_add_title), TR(pm_add_list));
    std::vector<int> vis;
    PerkVisible(pk_search, vis);
    {
        char cb[96]; snprintf(cb, sizeof(cb), ICON_FA_SQUARE_CHECK "  %s (%d)###pkchkall", TR(bp_check_found), (int)vis.size());
        if (Btn(cb, ImVec2(0.0f, 0.0f), BTN_SECONDARY, !vis.empty())) for (int i : vis) PkToggle(pk_sel, pk_selSet, g_perkFams[i], true);
        ImGui::SameLine();
        char ub[64]; snprintf(ub, sizeof(ub), "%s###pkunchk", TR(bp_uncheck_all));
        if (Btn(ub, ImVec2(0.0f, 0.0f), BTN_SECONDARY, !pk_sel.empty())) { pk_sel.clear(); pk_selSet.clear(); }
    }
    const int hit = PerkPicker("##pa", cur, pk_search, sizeof(pk_search), pk_selSet, vis, 230.0f * sc);
    if (hit >= 0) { const PerkFam& f = g_perkFams[hit]; PkToggle(pk_sel, pk_selSet, f, pk_selSet.count(f.base) == 0); }

    if (!pk_sel.empty()) {
        ImGui::Spacing();
        Header(ICON_FA_LAYER_GROUP, TR(pk_selected), (int)pk_sel.size());
        char mx[64]; snprintf(mx, sizeof(mx), ICON_FA_BOLT "  %s###pkallmax", TR(pk_all_max));
        if (Btn(mx)) for (PerkReq& r : pk_sel) r.level = r.maxLvl;
        PerkLevelList("##pal", pk_sel, pk_selSet, false);
        // Nombre de perks apres l'ajout (famille deja possedee = remplacee, pas ajoutee).
        int after = (int)cur->curPerks.size();
        for (const PerkReq& r : pk_sel) {
            bool owned = false;
            for (const std::string& c : cur->curPerks) if (PetPerkBase(c) == r.base) { owned = true; break; }
            if (!owned) after++;
        }
        Label(TR(pet_perks)); ImGui::SameLine();
        char tot[48]; snprintf(tot, sizeof(tot), "%d " ICON_FA_ARROW_RIGHT " %d", (int)cur->curPerks.size(), after);
        Badge(tot, after > PET_PERKS_SAFE);
        if (after > PET_PERKS_SAFE) {
            ImGui::PushStyleColor(ImGuiCol_Text, ColBad());
            ImGui::TextWrapped(ICON_FA_TRIANGLE_EXCLAMATION "  %s", TR(pk_warn_max));
            ImGui::PopStyleColor();
        }
        Note(TR(pk_replace_note));
    }
    EndBox();
}

// Carte du perk de remplacement : [x] (o) nom / id / description ... niveau.
static void PmChosenCard(PerkReq& r, float sc) {
    using namespace ZukeBR;
    BeginBox("##pm_chosen", 1, 10.0f);
    if (IconBtn(ICON_FA_XMARK "###pmrx", BTN_SECONDARY)) { pk_rep.clear(); pk_repSet.clear(); pk_repPick = true; EndBox(); return; }
    ImGui::SameLine();
    const float big = 52.0f * sc;
    PerkIconRound(ImGui::GetWindowDrawList(), r.base, ImGui::GetCursorScreenPos(), big, true);
    ImGui::Dummy(ImVec2(big, big));
    ImGui::SameLine(0.0f, 12.0f * sc);
    ImGui::BeginGroup();
    ImGui::SetWindowFontScale(1.08f);
    ImGui::TextColored(ColText(), "%s", PetPerkName(r.base).c_str());
    ImGui::SetWindowFontScale(1.0f);
    ImGui::TextColored(ColMuted(), "%s", r.base.c_str());
    const std::string d = PetPerkDesc(PetPerkId(r.base, r.level));
    if (!d.empty()) Note(d.c_str());
    ImGui::EndGroup();
    if (r.maxLvl > 0) {
        Label(TR(pk_level)); ImGui::SameLine();
        if (IconBtn(ICON_FA_MINUS "###pmlm", BTN_SECONDARY, r.level > 1)) r.level--;
        ImGui::SameLine();
        char lv[32]; snprintf(lv, sizeof(lv), "%s %d/%d", TR(pk_lv), r.level, r.maxLvl);
        Badge(lv, true);
        ImGui::SameLine();
        if (IconBtn(ICON_FA_PLUS "###pmlp", BTN_PRIMARY, r.level < r.maxLvl)) r.level++;
        ImGui::SameLine();
        char mxb[48]; snprintf(mxb, sizeof(mxb), "MAX###pmlmax");
        if (Btn(mxb, ImVec2(0.0f, 0.0f), BTN_SECONDARY, r.level < r.maxLvl)) r.level = r.maxLvl;
    }
    EndBox();
}

// ── Panneau droit : REMPLACER ──
static void PmReplace(const PetRow* cur, const std::vector<std::string>& selCur, float sc) {
    using namespace ZukeBR;
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    BeginBox("##pm_rep");
    char t[64]; snprintf(t, sizeof(t), "%s (%d)", TR(pm_selected), (int)selCur.size());
    char clr[64]; snprintf(clr, sizeof(clr), ICON_FA_XMARK "  %s###pmclr", TR(pm_clear));
    if (PmTitle(ICON_FA_LAYER_GROUP, t, TR(pm_sel_rep), selCur.empty() ? nullptr : clr)) pk_curSel.clear();
    if (selCur.empty()) Note(TR(pm_pick_left));
    else { const int h = PerkChips("##rc", selCur); if (h >= 0) pk_curSel.erase(selCur[h]); }
    ImGui::Spacing();

    // Remplacer par
    {
        ImGui::SetWindowFontScale(1.06f);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kRed), "%s", ICON_FA_MAGNIFYING_GLASS);
        ImGui::SameLine(0.0f, 10.0f * sc);
        ImGui::TextColored(ColText(), "%s", TR(it_replace_with));
        ImGui::SetWindowFontScale(1.0f);
        const float bw = ImGui::GetFrameHeight() + 6.0f * sc;
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - bw));
        if (IconBtn(pk_repPick ? ICON_FA_CHEVRON_UP "###pmpick" : ICON_FA_CHEVRON_DOWN "###pmpick", BTN_PRIMARY)) pk_repPick = !pk_repPick;
    }
    if (!pk_oneForOne) {
        if (!pk_rep.empty()) PmChosenCard(pk_rep[0], sc);
        else Note(TR(pm_choose_one));
    } else {
        if (!pk_rep.empty()) PerkLevelList("##rpl", pk_rep, pk_repSet, true);
        else Note(TR(pm_choose_many));
    }
    if (pk_repPick) {
        std::vector<int> vis;
        const int hit = PerkPicker("##rp", cur, pk_repSearch, sizeof(pk_repSearch), pk_repSet, vis, 200.0f * sc);
        if (hit >= 0) {
            const PerkFam& f = g_perkFams[hit];
            if (!pk_oneForOne) {                                  // un seul remplacant : on le prend et on replie
                pk_rep.clear(); pk_repSet.clear();
                PkToggle(pk_rep, pk_repSet, f, true);
                pk_repPick = false;
            } else {
                PkToggle(pk_rep, pk_repSet, f, pk_repSet.count(f.base) == 0);
            }
        }
    }
    ImGui::Spacing();

    // Options
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ColText(), "%s", TR(pm_options));
    {
        const float aw = ImGui::GetContentRegionAvail().x;
        const bool side = aw >= 440.0f * sc;
        const float cw = side ? (aw - sp) * 0.5f : aw;
        if (RadioCard("##pmo1", TR(pm_opt_one), TR(pm_opt_one_sub), !pk_oneForOne, cw)) {
            pk_oneForOne = false;
            while (pk_rep.size() > 1) { pk_repSet.erase(pk_rep.back().base); pk_rep.pop_back(); }
        }
        if (side) ImGui::SameLine();
        if (RadioCard("##pmo2", TR(pm_opt_map), TR(pm_opt_map_sub), pk_oneForOne, cw)) pk_oneForOne = true;
    }
    ImGui::Spacing();

    // Apercu : ancien -> nouveau (un-pour-un : "=" si pas de remplacant, le perk reste)
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ColText(), ICON_FA_EYE "  %s (%d)", TR(it_preview), (int)selCur.size());
    {
        const float cw = 150.0f * sc, ch = 52.0f * sc, ic = 38.0f * sc;
        const float avail = ImGui::GetContentRegionAvail().x;
        int perRow = (int)((avail + sp) / (cw + sp)); if (perRow < 1) perRow = 1;
        for (int i = 0; i < (int)selCur.size(); i++) {
            if (i % perRow != 0) ImGui::SameLine();
            ImGui::Dummy(ImVec2(cw, ch));
            const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
            ImDrawList* dl = ImGui::GetWindowDrawList();
            dl->AddRectFilled(a, b, IM_COL32(20, 9, 13, 225), 10.0f * sc);
            dl->AddRect(a, b, kBorder, 10.0f * sc, 0, 1.0f);
            const float y = a.y + (ch - ic) * 0.5f;
            PerkIconRound(dl, selCur[i], ImVec2(a.x + 10.0f * sc, y), ic, false);
            const ImVec2 az = ImGui::CalcTextSize(ICON_FA_ARROW_RIGHT);
            dl->AddText(ImVec2((a.x + b.x - az.x) * 0.5f, (a.y + b.y - az.y) * 0.5f), kRedLight, ICON_FA_ARROW_RIGHT);
            const PerkReq* nr = nullptr;
            if (!pk_oneForOne) { if (!pk_rep.empty()) nr = &pk_rep[0]; }
            else if (i < (int)pk_rep.size()) nr = &pk_rep[i];
            if (nr) PerkIconRound(dl, nr->base, ImVec2(b.x - 10.0f * sc - ic, y), ic, true);
            else {
                const ImVec2 ez = ImGui::CalcTextSize("=");
                dl->AddText(ImVec2(b.x - 10.0f * sc - ic * 0.5f - ez.x * 0.5f, (a.y + b.y - ez.y) * 0.5f), kMuted, "=");
            }
        }
    }
    EndBox();
}

// ── Panneau droit : SUPPRIMER ──
static void PmDelete(const std::vector<std::string>& selCur, float sc) {
    using namespace ZukeBR;
    BeginBox("##pm_del");
    char t[64]; snprintf(t, sizeof(t), "%s (%d)", TR(pm_to_delete), (int)selCur.size());
    char clr[64]; snprintf(clr, sizeof(clr), ICON_FA_XMARK "  %s###pmclr2", TR(pm_clear));
    if (PmTitle(ICON_FA_TRASH_CAN, t, TR(pm_del_sub), selCur.empty() ? nullptr : clr)) pk_curSel.clear();
    if (selCur.empty()) Note(TR(pm_pick_left));
    else { const int h = PerkChips("##dc", selCur); if (h >= 0) pk_curSel.erase(selCur[h]); }
    ImGui::Spacing();
    Note(TR(pm_del_note));
    EndBox();
}

// ── Barre d'actions : Annuler | Supprimer la selection | Ajouter / Remplacer ──
static void PmActions(const std::vector<std::string>& selCur, float sc) {
    using namespace ZukeBR;
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    const float W = ImGui::GetContentRegionAvail().x;
    const float bh = 58.0f * sc;
    const float cw = floorf((W - 2.0f * sp) * 0.24f);
    const float ow = floorf((W - 2.0f * sp - cw) * 0.5f);
    const float lw = W - cw - ow - 2.0f * sp;
    const int k = (int)selCur.size();
    char sub[96];
    if (ActionBtn("##pm_cancel", ICON_FA_XMARK, TR(bp_del_cancel), "", ImVec2(cw, bh))) {
        pk_curSel.clear(); pk_sel.clear(); pk_selSet.clear(); pk_rep.clear(); pk_repSet.clear(); pk_repPick = true;
    }
    ImGui::SameLine(0.0f, sp);
    snprintf(sub, sizeof(sub), TR(pm_n_perks), k);
    if (ActionBtn("##pm_delb", ICON_FA_TRASH_CAN, TR(it_delete_sel), sub, ImVec2(ow, bh), BTN_DANGER, k > 0 && pet_pend == 0)) {
        pk_delSnap = selCur;
        pk_wantDelConfirm = true;
    }
    ImGui::SameLine(0.0f, sp);
    if (pk_mode == PK_ADD) {
        snprintf(sub, sizeof(sub), TR(pm_n_perks), (int)pk_sel.size());
        if (ActionBtn("##pm_go", ICON_FA_PLUS, TR(pk_add_title), sub, ImVec2(lw, bh), BTN_PRIMARY, !pk_sel.empty() && pet_pend == 0)) {
            pet_qAddPerks.clear();
            for (const PerkReq& r : pk_sel)
                pet_qAddPerks.push_back(PetPerkId(r.base, r.maxLvl > 0 ? ImClamp(r.level, 1, r.maxLvl) : 0));
            pk_sel.clear(); pk_selSet.clear();
            pet_pend = 2;
        }
    } else {
        if (!pk_oneForOne && !pk_rep.empty()) snprintf(sub, sizeof(sub), ICON_FA_ARROW_RIGHT " %s", PetPerkName(pk_rep[0].base).c_str());
        else                                  snprintf(sub, sizeof(sub), TR(pm_n_perks), k);
        if (ActionBtn("##pm_go", ICON_FA_RIGHT_LEFT, TR(it_replace_sel), sub, ImVec2(lw, bh), BTN_PRIMARY,
                      k > 0 && !pk_rep.empty() && pet_pend == 0)) {
            pet_qRmPerks.clear(); pet_qAddPerks.clear();
            if (!pk_oneForOne) {                       // tous les perks coches -> UN perk
                pet_qRmPerks = selCur;
                const PerkReq& r = pk_rep[0];
                pet_qAddPerks.push_back(PetPerkId(r.base, r.maxLvl > 0 ? ImClamp(r.level, 1, r.maxLvl) : 0));
            } else {                                   // un pour un, dans l'ordre
                const int n = ImMin(k, (int)pk_rep.size());
                for (int i = 0; i < n; i++) {
                    pet_qRmPerks.push_back(selCur[i]);
                    const PerkReq& r = pk_rep[i];
                    pet_qAddPerks.push_back(PetPerkId(r.base, r.maxLvl > 0 ? ImClamp(r.level, 1, r.maxLvl) : 0));
                }
            }
            pk_curSel.clear(); pk_rep.clear(); pk_repSet.clear(); pk_repPick = true;
            pet_pend = 6;
        }
    }
}

// Popup de confirmation de suppression (meme fenetre/pile d'ID que l'ouverture).
static void PmDeletePopup(float sc) {
    using namespace ZukeBR;
    if (pk_wantDelConfirm) { pk_wantDelConfirm = false; ImGui::OpenPopup("##pmdel"); }
    ImGui::SetNextWindowSize(ImVec2(440.0f * sc, 0.0f), ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 16.0f * sc);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18.0f * sc, 16.0f * sc));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.06f, 0.022f, 0.035f, 0.99f));
    ImGui::PushStyleColor(ImGuiCol_Border,  ImVec4(0.95f, 0.25f, 0.28f, 0.80f));
    if (ImGui::BeginPopupModal("##pmdel", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextColored(ColBad(), ICON_FA_TRIANGLE_EXCLAMATION "  %s", TR(bp_del_title));
        ImGui::Spacing();
        char m[160]; snprintf(m, sizeof(m), TR(pm_del_msg), (int)pk_delSnap.size());
        ImGui::PushStyleColor(ImGuiCol_Text, ColText());
        ImGui::TextWrapped("%s", m);
        ImGui::PopStyleColor();
        PerkChips("##pdc", pk_delSnap);                     // rappel visuel (clics ignores)
        ImGui::Spacing();
        char ok[96]; snprintf(ok, sizeof(ok), ICON_FA_TRASH_CAN "  %s###pmdelok", TR(pk_remove_sel));
        if (Btn(ok, ImVec2(-1.0f, 44.0f * sc), BTN_DANGER, pet_pend == 0 && !pk_delSnap.empty())) {
            pet_qRmPerks = pk_delSnap;
            for (const std::string& id : pk_delSnap) pk_curSel.erase(id);
            pk_delSnap.clear();
            pet_pend = 4;
            ImGui::CloseCurrentPopup();
        }
        if (Btn(TR(bp_del_cancel), ImVec2(-1.0f, 38.0f * sc))) { pk_delSnap.clear(); ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);
}

// ── Perk Manager complet (dans la fiche du chien) ──
static void PetDrawPerkManager(const PetRow* cur, float sc) {
    using namespace ZukeBR;
    if (g_perkFams.empty()) PetBuildFamilies();
    for (auto it = pk_curSel.begin(); it != pk_curSel.end(); ) {   // coches perimees (perk retire / chien rafraichi)
        if (std::find(cur->curPerks.begin(), cur->curPerks.end(), *it) == cur->curPerks.end()) it = pk_curSel.erase(it);
        else ++it;
    }
    std::vector<std::string> selCur;                                 // coches, dans l'ordre affiche
    for (const std::string& id : cur->curPerks) if (pk_curSel.count(id)) selCur.push_back(id);
    const float sp = ImGui::GetStyle().ItemSpacing.x;

    BeginBox("##pm");
    // Titre + sous-titre
    {
        ImGui::SetWindowFontScale(1.3f);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kRed), "%s", ICON_FA_GEAR);
        ImGui::SameLine(0.0f, 12.0f * sc);
        ImGui::TextColored(ColText(), "%s", TR(pm_title));
        ImGui::SetWindowFontScale(1.0f);
        ImGui::SameLine(0.0f, 16.0f * sc);
        const std::string sub = Ellipsize(TR(pm_sub), ImGui::GetContentRegionAvail().x);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ColMuted(), "%s", sub.c_str());
    }
    // Cartes de mode
    {
        const float W = ImGui::GetContentRegionAvail().x;
        const float cw = floorf((W - 2.0f * sp) / 3.0f);
        const float ch = 60.0f * sc;
        if (ModeCard("##pm_m0", ICON_FA_CIRCLE_PLUS, TR(pm_add), TR(pm_add_sub), ImVec2(cw, ch), pk_mode == PK_ADD)) pk_mode = PK_ADD;
        ImGui::SameLine(0.0f, sp);
        if (ModeCard("##pm_m1", ICON_FA_RIGHT_LEFT, TR(pm_rep), TR(pm_rep_sub), ImVec2(cw, ch), pk_mode == PK_REPLACE)) pk_mode = PK_REPLACE;
        ImGui::SameLine(0.0f, sp);
        if (ModeCard("##pm_m2", ICON_FA_TRASH_CAN, TR(pm_del), TR(pm_del_sub), ImVec2(W - 2.0f * cw - 2.0f * sp, ch), pk_mode == PK_DELETE)) pk_mode = PK_DELETE;
    }
    ImGui::Spacing();
    // Deux panneaux (empiles si l'ecran est etroit)
    {
        const float W = ImGui::GetContentRegionAvail().x;
        const bool wide = W >= 620.0f * sc;
        const float lw = wide ? floorf((W - sp) * 0.48f) : W;
        BeginColumn(lw);
        PmCurrent(cur, sc);
        EndColumn();
        if (wide) ImGui::SameLine(0.0f, sp);
        BeginColumn(wide ? W - lw - sp : W);
        if (pk_mode == PK_ADD)          PmAdd(cur, sc);
        else if (pk_mode == PK_REPLACE) PmReplace(cur, selCur, sc);
        else                            PmDelete(selCur, sc);
        EndColumn();
    }
    ImGui::Spacing();
    PmActions(selCur, sc);
    EndBox();
    PmDeletePopup(sc);
}

// ────────────────────────────────
//  Fiche du chien (page dediee, ouverte par Edit ; retour = <)
// ────────────────────────────────
static void DrawPetDetailPage(const PetRow* cur, float sc) {
    using namespace ZukeBR;

    // barre du haut : retour + refresh + indicateur
    if (IconBtn(ICON_FA_ARROW_LEFT "###petback")) { pet_page = false; return; }
    ImGui::SameLine();
    if (IconBtn(ICON_FA_ARROWS_ROTATE "###petref2")) { pet_want = true; pet_forceAnchor = true; }
    if (pet_pend) { ImGui::SameLine(); ImGui::AlignTextToFramePadding(); ImGui::TextColored(ColWarn(), "%s", TR(bp_processing)); }

    BeginList("##petpage", ImVec2(0, 0));

    // ─ hero : portrait du jeu (race + couleur, chiot/adulte) + nom (crayon) + infos ─
    BeginBox("##pet_hero", 1);
    {
        bool ld = false;
        ImTextureID bi = PetTex(PetDogSprite(cur->color, cur->where == 2), false, "breeds", cur->id, &ld);
        PetImage(bi, ld, 84 * sc);
        ImGui::SameLine(0, 16 * sc);
        ImGui::BeginGroup();
        ImGui::SetWindowFontScale(1.3f);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ColText(), "%s", cur->name.empty() ? "-" : cur->name.c_str());
        ImGui::SetWindowFontScale(1.0f);
        ImGui::SameLine(0, 10 * sc);
        if (IconBtn(ICON_FA_PEN "###petprof", pet_editProfile ? BTN_PRIMARY : BTN_SECONDARY)) pet_editProfile = !pet_editProfile;
        ImGui::TextColored(ColMuted(), "%s  |  Uid %d", cur->id.c_str(), cur->uid);
        {
            char b[48];
            snprintf(b, sizeof(b), "%s %d/%d", TR(pet_rank), cur->rank, PET_RANK_MAX);
            Badge(b, true);
            ImGui::SameLine(); Badge(cur->gender == 0 ? "M" : "F");
            snprintf(b, sizeof(b), "%s: %d", TR(pet_perks), (int)cur->curPerks.size());
            ImGui::SameLine(); Badge(b);
            auto itn = g_petColorNames.find(cur->color);
            ImGui::SameLine();
            Badge(itn != g_petColorNames.end() ? itn->second.c_str() : (cur->color.empty() ? "-" : cur->color.c_str()));
            if (cur->where >= 0) {
                ImGui::SameLine();
                Badge(cur->where == 1 ? "WITH YOU" : (cur->where == 2 ? "PUPPY" : "BASE"), cur->where == 1);
            }
        }
        ImGui::EndGroup();
    }
    EndBox();
    ImGui::Spacing();

    // ─ profil (crayon) : nom + genre + rang + couleur ─
    if (pet_editProfile) {
    BeginBox("##pet_prof");
    const float col = 120.0f * sc;
    Label(TR(pet_name)); ImGui::SameLine(col);
    PetKbField("petname", pet_eName, sizeof(pet_eName), 240 * sc);

    Label(TR(pet_gender)); ImGui::SameLine(col);
    {
        const bool male = (pet_eGender == 0);      // fige AVANT les clics
        if (Btn("M###g0", ImVec2(64 * sc, 0), male ? BTN_PRIMARY : BTN_SECONDARY)) pet_eGender = 0;
        ImGui::SameLine();
        if (Btn("F###g1", ImVec2(64 * sc, 0), male ? BTN_SECONDARY : BTN_PRIMARY)) pet_eGender = 1;
    }

    Label(TR(pet_rank)); ImGui::SameLine(col);
    if (IconBtn(ICON_FA_MINUS "###rkm", BTN_SECONDARY, pet_eRank > 0)) pet_eRank--;
    ImGui::SameLine();
    { char rb[24]; snprintf(rb, sizeof(rb), "%d / %d", pet_eRank, PET_RANK_MAX); Badge(rb, true); }
    ImGui::SameLine();
    if (IconBtn(ICON_FA_PLUS "###rkp", BTN_SECONDARY, pet_eRank < PET_RANK_MAX)) pet_eRank++;
    ImGui::SameLine();
    if (Btn("SET###setrk", ImVec2(80 * sc, 0), BTN_PRIMARY, pet_pend == 0)) { pet_qRank = pet_eRank; pet_pend = 5; }

    ImGui::Spacing();
    {
        char ap[96]; snprintf(ap, sizeof(ap), ICON_FA_CHECK "  %s###petapply", TR(pet_apply));
        if (Btn(ap, ImVec2(-1.0f, 0.0f), BTN_PRIMARY, pet_pend == 0)) {
            snprintf(pet_qName,  sizeof(pet_qName),  "%s", pet_eName);
            snprintf(pet_qColor, sizeof(pet_qColor), "%s", pet_eColor);
            pet_qGender = pet_eGender; pet_pend = 1;
        }
    }

    // ─ couleurs (pastilles du jeu, tooltip = vrai nom) ─
    ImGui::Spacing();
    Header(ICON_FA_PALETTE, TR(pet_color));
    {
        auto itn = g_petColorNames.find(pet_eColor);
        if (itn != g_petColorNames.end()) ImGui::TextColored(ColText(), "%s  (#%s)", itn->second.c_str(), pet_eColor);
        else                              ImGui::TextColored(ColMuted(), "%s", pet_eColor[0] ? pet_eColor : "-");
    }
    {
        const float bs = 46 * sc;
        for (int i = 0; i < (int)g_petColors.size(); i++) {
            PetGridNext(i, bs);
            const std::string& id = g_petColors[i];
            char tip[96];
            auto itn = g_petColorNames.find(id);
            if (itn != g_petColorNames.end()) snprintf(tip, sizeof(tip), "%s (#%s)", itn->second.c_str(), id.c_str());
            else                              snprintf(tip, sizeof(tip), "Color %s", id.c_str());
            // Pastille du jeu ; a defaut, le portrait de cette couleur.
            std::string spr = PetSwatchSprite(id);
            if (spr.empty()) spr = PetDogSprite(id, false);
            bool ld = false;
            ImTextureID t = PetTex(spr, false, "colors", id, &ld);
            if (PetGridBtn(id.c_str(), t, ld, id.c_str(), tip, bs, id == pet_eColor))
                snprintf(pet_eColor, sizeof(pet_eColor), "%s", id.c_str());
        }
    }
    EndBox();
    ImGui::Spacing();
    }

    // ─ Perk Manager : ajouter / remplacer / supprimer (icones du jeu) ─
    PetDrawPerkManager(cur, sc);

    EndList();
}

// ────────────────────────────────
//  DESIGN ZUKE BR commun (chiens + chats) : cartes de liste, en-tetes de
//  panneau, fiche chat au meme format que la fiche chien (hero + manager a
//  cartes de mode + barre d'actions).
// ────────────────────────────────
struct PetBadge { std::string text; bool accent; };

// En-tete de panneau : icone rouge + titre ; bouton a icone optionnel a droite.
static bool PetPaneTitle(const char* icon, const char* title, const char* sub, const char* actionIcon = nullptr) {
    using namespace ZukeBR;
    const float s = S();
    bool hit = false;
    ImGui::SetWindowFontScale(1.15f);
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kRed), "%s", icon);
    ImGui::SameLine(0.0f, 10.0f * s);
    ImGui::TextColored(ColText(), "%s", title);
    ImGui::SetWindowFontScale(1.0f);
    if (actionIcon) {
        const float bw = ImGui::GetFrameHeight() + 6.0f * s;
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - bw));
        hit = IconBtn(actionIcon);
    }
    if (sub && sub[0]) Note(sub);
    return hit;
}

// Carte de liste : [portrait] Nom / sous-titre / pastilles ........ >
static bool PetCardRow(const char* idStr, ImTextureID tex, bool loading, const char* title, const char* sub,
                       const std::vector<PetBadge>& badges, bool focused,
                       const std::vector<std::string>* perkIds = nullptr) {
    using namespace ZukeBR;
    const float s = S();
    const float fs = ImGui::GetFontSize();
    const bool hasPerks = perkIds && !perkIds->empty();
    const float perkStrip = hasPerks ? (24.0f * s) : 0.0f;
    const float h = fs * 3.25f + 26.0f * s + perkStrip;
    ImGui::PushID(idStr);
    const ImVec2 a = ImGui::GetCursorScreenPos();
    const float w = ImMax(ImGui::GetContentRegionAvail().x, 80.0f * s);
    const bool clicked = ImGui::InvisibleButton("##card", ImVec2(w, h));
    const bool hover = ImGui::IsItemHovered();
    const ImVec2 b(a.x + w, a.y + h);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rr = 12.0f * s;
    if (focused) dl->AddRectFilled(ImVec2(a.x - 2.0f, a.y - 2.0f), ImVec2(b.x + 2.0f, b.y + 2.0f), IM_COL32(255, 20, 35, 42), rr + 2.0f);
    dl->AddRectFilled(a, b, hover ? IM_COL32(46, 13, 21, 238) : IM_COL32(20, 9, 13, 224), rr);
    dl->AddRect(a, b, (focused || hover) ? kRedLight : IM_COL32(110, 18, 26, 200), rr, 0, focused ? 1.6f : 1.0f);
    // portrait encadre
    const float ps = h - 14.0f * s;
    const ImVec2 pa(a.x + 8.0f * s, a.y + 7.0f * s);
    const ImVec2 pb(pa.x + ps, pa.y + ps);
    dl->AddRectFilled(pa, pb, IM_COL32(30, 10, 15, 240), 10.0f * s);
    if (tex) dl->AddImage(tex, ImVec2(pa.x + 3.0f * s, pa.y + 3.0f * s), ImVec2(pb.x - 3.0f * s, pb.y - 3.0f * s));
    else     IcnPlaceholderAt(dl, pa, ImVec2(ps, ps), !loading);
    dl->AddRect(pa, pb, IM_COL32(150, 22, 30, 210), 10.0f * s, 0, 1.2f);
    // textes
    const float tx = pb.x + 14.0f * s;
    const float maxX = b.x - 34.0f * s;
    TextAt(dl, ImVec2(tx, a.y + 8.0f * s), kText, title, maxX, 1.12f);
    TextAt(dl, ImVec2(tx, a.y + 10.0f * s + fs * 1.12f), kMuted, sub, maxX, 0.85f);
    if (hasPerks) {
        const float isz = 18.0f * s;
        float ix = tx;
        const float iy = a.y + 16.0f * s + fs * 1.95f;
        const int nIcons = ImMin((int)perkIds->size(), 4);
        for (int i = 0; i < nIcons; i++) {
            PerkIconRound(dl, (*perkIds)[i], ImVec2(ix, iy), isz, false);
            ix += isz + 6.0f * s;
        }
        if ((int)perkIds->size() > nIcons) {
            char more[12]; snprintf(more, sizeof(more), "+%d", (int)perkIds->size() - nIcons);
            dl->AddText(ImVec2(ix + 2.0f * s, iy + 1.0f * s), kMuted, more);
        }
    }
    // pastilles (s'arretent au bord)
    float bx = tx;
    const float bh = fs + 6.0f * s;
    const float by = b.y - 8.0f * s - bh;
    for (const PetBadge& bd : badges) {
        const ImVec2 ts = ImGui::CalcTextSize(bd.text.c_str());
        const float bw = ts.x + 16.0f * s;
        if (bx + bw > maxX) break;
        dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx + bw, by + bh), bd.accent ? IM_COL32(150, 14, 24, 235) : IM_COL32(45, 22, 28, 235), bh * 0.5f);
        dl->AddRect(ImVec2(bx, by), ImVec2(bx + bw, by + bh), bd.accent ? kRedLight : kBorder, bh * 0.5f, 0, 1.0f);
        dl->AddText(ImVec2(bx + 8.0f * s, by + 3.0f * s), kText, bd.text.c_str());
        bx += bw + 6.0f * s;
    }
    const ImVec2 cz = ImGui::CalcTextSize(ICON_FA_CHEVRON_RIGHT);
    dl->AddText(ImVec2(b.x - 18.0f * s - cz.x * 0.5f, (a.y + b.y - cz.y) * 0.5f), (hover || focused) ? kRedLight : kMuted, ICON_FA_CHEVRON_RIGHT);
    ImGui::PopID();
    return clicked;
}

// Grille de cartes : 2 par ligne si la place le permet. Retourne la largeur
// d'une carte et ouvre/ferme les colonnes autour de chaque carte.
static float PetCardWidth(int* perRow) {
    const float W = ImGui::GetContentRegionAvail().x;
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    *perRow = (W >= 640.0f * ZukeBR::S()) ? 2 : 1;
    return *perRow == 2 ? floorf((W - sp) * 0.5f) : W;
}

static const char* PetWhereLabel(int where) { return where == 1 ? "WITH YOU" : (where == 2 ? "PUPPY" : "BASE"); }

// ────────────────────────────────
//  CHATS : fiche au design ZUKE BR
//    hero (portrait, nom, pastilles) + "Gerenciador do gato" :
//    Perfil (nom, sexe, apercu) | Raca & cor (grilles du jeu) | Experiencia
//    + barre d'actions (Annuler | Appliquer / Definir XP).
// ────────────────────────────────
enum { CM_PROFILE = 0, CM_LOOK, CM_XP };
static int cm_mode = CM_PROFILE;

static void CatResetEdits(const CatRow* cur) {
    snprintf(cat_eName, sizeof(cat_eName), "%s", cur->name.c_str());
    cat_eGender = cur->gender; cat_eBreed = cur->breed; cat_eColor = cur->color;
    snprintf(cat_eExp, sizeof(cat_eExp), "%d", cur->exp);
}
// Liste des champs modifies (nom, sexe, race, couleur). Retourne leur nombre.
static int CatChanges(const CatRow* cur, std::string* list) {
    int n = 0;
    auto add = [&](const char* t) { if (list) { if (!list->empty()) *list += ", "; *list += t; } n++; };
    if (cur->name != cat_eName) add(TR(pet_name));
    if (cur->gender != cat_eGender) add(TR(pet_gender));
    if (cur->breed != cat_eBreed) add(TR(cat_breed));
    if (cur->color != cat_eColor) add(TR(pet_color));
    return n;
}
static std::string CatColorSprite(int color) {
    for (const auto& p : g_catColors) if (p.first == color) return p.second;
    return "";
}

static void CatHero(const CatRow* cur, float sc) {
    using namespace ZukeBR;
    BeginBox("##cat_hero", 1);
    bool ld = false;
    ImTextureID t = PetTex(CatSprite(cur->breed, cur->kitten), false, nullptr, "", &ld);
    PetImage(t, ld, 84 * sc);
    ImGui::SameLine(0, 16 * sc);
    ImGui::BeginGroup();
    ImGui::SetWindowFontScale(1.3f);
    ImGui::TextColored(ColText(), "%s", cur->name.empty() ? "-" : cur->name.c_str());
    ImGui::SetWindowFontScale(1.0f);
    ImGui::TextColored(ColMuted(), "%s  |  %s %d", CatBreedLabel(cur->breed).c_str(), TR(cat_xp), cur->exp);
    char b[48];
    snprintf(b, sizeof(b), "%s %d", TR(pet_rank), cur->rank);
    Badge(b, true);
    ImGui::SameLine(); Badge(cur->gender == 0 ? "M" : "F");
    if (cur->kitten) { ImGui::SameLine(); Badge(TR(cat_kitten)); }
    snprintf(b, sizeof(b), "%s #%d", TR(pet_color), cur->color);
    ImGui::SameLine(); Badge(b);
    ImGui::EndGroup();
    EndBox();
}

// Apercu des modifications (portrait de la race choisie, nom, pastilles).
static void CatPreviewBox(const CatRow* cur, float sc) {
    using namespace ZukeBR;
    BeginBox("##cm_prev");
    PetPaneTitle(ICON_FA_EYE, TR(it_preview), nullptr);
    bool ld = false;
    ImTextureID t = PetTex(CatSprite(cat_eBreed, cur->kitten), false, nullptr, "", &ld);
    PetImage(t, ld, 64 * sc);
    ImGui::SameLine(0, 14 * sc);
    ImGui::BeginGroup();
    ImGui::SetWindowFontScale(1.15f);
    ImGui::TextColored(ColText(), "%s", cat_eName[0] ? cat_eName : "-");
    ImGui::SetWindowFontScale(1.0f);
    Badge(cat_eGender == 0 ? ICON_FA_MARS " M" : ICON_FA_VENUS " F", true);
    ImGui::SameLine(); Badge(CatBreedLabel(cat_eBreed).c_str());
    {
        char cb[24]; snprintf(cb, sizeof(cb), "#%d", cat_eColor);
        ImGui::SameLine();
        const float sw = ImGui::GetFrameHeight();
        bool cl = false;
        ImTextureID ct = PetTex(CatColorSprite(cat_eColor), false, nullptr, "", &cl);
        PetImage(ct, cl, sw);
        ImGui::SameLine(); Badge(cb);
    }
    ImGui::EndGroup();
    std::string ch;
    const int n = CatChanges(cur, &ch);
    ImGui::Spacing();
    if (n > 0) { ImGui::TextColored(ColWarn(), "%s %s", TR(cm_changes), ch.c_str()); }
    else       Note(TR(cm_nochange));
    EndBox();
}

static void CatProfilePanel(const CatRow* cur, float sc) {
    using namespace ZukeBR;
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    BeginBox("##cm_prof");
    PetPaneTitle(ICON_FA_PEN, TR(cm_name_gender), TR(cm_profile_sub));
    Label(TR(pet_name));
    PetKbField("catname", cat_eName, sizeof(cat_eName), -1.0f);
    ImGui::Spacing();
    Label(TR(pet_gender));
    const float cw = (ImGui::GetContentRegionAvail().x - sp) * 0.5f;
    const bool male = (cat_eGender == 0);                         // fige AVANT les clics
    char m[64]; snprintf(m, sizeof(m), ICON_FA_MARS "  %s", TR(cm_male));
    char f[64]; snprintf(f, sizeof(f), ICON_FA_VENUS "  %s", TR(cm_female));
    if (RadioCard("##cm_g0", m, "M", male, cw)) cat_eGender = 0;
    ImGui::SameLine();
    if (RadioCard("##cm_g1", f, "F", !male, cw)) cat_eGender = 1;
    EndBox();
}

static void CatBreedPanel(const CatRow* cur, float sc) {
    using namespace ZukeBR;
    BeginBox("##cm_breed");
    char t[64]; snprintf(t, sizeof(t), "%s (%d)", TR(cat_breed), (int)g_catBreeds.size());
    PetPaneTitle(ICON_FA_CAT, t, CatBreedLabel(cat_eBreed).c_str());
    const float bs = 58 * sc;
    for (int i = 0; i < (int)g_catBreeds.size(); i++) {
        PetGridNext(i, bs);
        const std::string lbl = CatBreedLabel(i);
        char gid[24]; snprintf(gid, sizeof(gid), "cb%d", i);
        bool ld = false;
        ImTextureID t2 = PetTex(CatSprite(i, cur->kitten), false, nullptr, "", &ld);
        if (PetGridBtn(gid, t2, ld, lbl.c_str(), lbl.c_str(), bs, i == cat_eBreed)) cat_eBreed = i;
    }
    if (g_catBreeds.empty()) Note(TR(bp_none));
    EndBox();
}

static void CatColorPanel(float sc) {
    using namespace ZukeBR;
    BeginBox("##cm_color");
    char t[64]; snprintf(t, sizeof(t), "%s (%d)", TR(pet_color), (int)g_catColors.size());
    char s2[24]; snprintf(s2, sizeof(s2), "#%d", cat_eColor);
    PetPaneTitle(ICON_FA_PALETTE, t, s2);
    const float bs = 48 * sc;
    for (int i = 0; i < (int)g_catColors.size(); i++) {
        PetGridNext(i, bs);
        const int idx = g_catColors[i].first;
        char gid[24]; snprintf(gid, sizeof(gid), "cc%d", idx);
        char tip[24]; snprintf(tip, sizeof(tip), "#%d", idx);
        bool ld = false;
        ImTextureID t2 = PetTex(g_catColors[i].second, false, nullptr, "", &ld);
        if (PetGridBtn(gid, t2, ld, tip, tip, bs, idx == cat_eColor)) cat_eColor = idx;
    }
    if (g_catColors.empty()) Note(TR(bp_none));
    EndBox();
}

static void CatXpPanel(const CatRow* cur, float sc) {
    using namespace ZukeBR;
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    const int hi = g_catMaxExp > 0 ? g_catMaxExp : 9999999;
    BeginBox("##cm_xp");
    PetPaneTitle(ICON_FA_STAR, TR(cat_xp), TR(cm_xp_sub));
    BeginBox("##cm_xpamt", 0, 10.0f);
    {
        Label(TR(ev_cur));
        char cv[32]; snprintf(cv, sizeof(cv), "%d", cur->exp);
        ImGui::SetWindowFontScale(1.5f);
        const float vw = ImGui::CalcTextSize(cv).x;
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - vw));
        ImGui::TextColored(ColText(), "%s", cv);
        ImGui::SetWindowFontScale(1.0f);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kRedLight), ICON_FA_ARROW_RIGHT "  %s", TR(ev_new));
        QtyStepper("##cmxp", cat_eExp, sizeof(cat_eExp), 0, hi, true);
    }
    EndBox();
    static const char* const lbl[3] = { "+100###cx1", "+1K###cx2", "+10K###cx3" };
    static const int add[3] = { 100, 1000, 10000 };
    const float qw = floorf((ImGui::GetContentRegionAvail().x - 2.0f * sp) / 3.0f);
    for (int i = 0; i < 3; i++) {
        if (i) ImGui::SameLine(0.0f, sp);
        if (Btn(lbl[i], ImVec2(qw, 0.0f))) snprintf(cat_eExp, sizeof(cat_eExp), "%d", ImMin(hi, atoi(cat_eExp) + add[i]));
    }
    EndBox();
}

static void CatRankPanel(const CatRow* cur, float sc) {
    using namespace ZukeBR;
    BeginBox("##cm_rank");
    PetPaneTitle(ICON_FA_RANKING_STAR, TR(cm_rank_info), nullptr);
    char b[32];
    snprintf(b, sizeof(b), "%d", cur->rank);
    Label(TR(pet_rank)); ImGui::SameLine(); Badge(b, true);
    snprintf(b, sizeof(b), "%d", cur->exp);
    Label(TR(cat_xp)); ImGui::SameLine(); Badge(b);
    if (g_catMaxExp > 0) { snprintf(b, sizeof(b), "%d", g_catMaxExp); Label(TR(cm_max_xp)); ImGui::SameLine(); Badge(b); }
    if (cur->kitten) { ImGui::Spacing(); Badge(TR(cat_kitten), true); }
    ImGui::Spacing();
    Note(TR(cm_xp_note));
    EndBox();
}

static void DrawCatDetailPage(const CatRow* cur, float sc) {
    using namespace ZukeBR;
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    if (IconBtn(ICON_FA_ARROW_LEFT "###catback")) { cat_page = false; return; }
    ImGui::SameLine();
    if (IconBtn(ICON_FA_ARROWS_ROTATE "###catref2")) pet_want = true;
    if (cat_pend) { ImGui::SameLine(); ImGui::AlignTextToFramePadding(); ImGui::TextColored(ColWarn(), "%s", TR(bp_processing)); }

    BeginList("##catpage", ImVec2(0, 0));
    CatHero(cur, sc);
    ImGui::Spacing();

    BeginBox("##cm");
    {   // titre + sous-titre
        ImGui::SetWindowFontScale(1.3f);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(kRed), "%s", ICON_FA_GEAR);
        ImGui::SameLine(0.0f, 12.0f * sc);
        ImGui::TextColored(ColText(), "%s", TR(cm_title));
        ImGui::SetWindowFontScale(1.0f);
        ImGui::SameLine(0.0f, 16.0f * sc);
        const std::string sub = Ellipsize(TR(cm_sub), ImGui::GetContentRegionAvail().x);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ColMuted(), "%s", sub.c_str());
    }
    {   // cartes de mode
        const float W = ImGui::GetContentRegionAvail().x;
        const float cw = floorf((W - 2.0f * sp) / 3.0f), ch = 60.0f * sc;
        if (ModeCard("##cm_m0", ICON_FA_PEN, TR(cm_profile), TR(cm_profile_sub), ImVec2(cw, ch), cm_mode == CM_PROFILE)) cm_mode = CM_PROFILE;
        ImGui::SameLine(0.0f, sp);
        if (ModeCard("##cm_m1", ICON_FA_PALETTE, TR(cm_look), TR(cm_look_sub), ImVec2(cw, ch), cm_mode == CM_LOOK)) cm_mode = CM_LOOK;
        ImGui::SameLine(0.0f, sp);
        if (ModeCard("##cm_m2", ICON_FA_STAR, TR(cat_xp), TR(cm_xp_sub), ImVec2(W - 2.0f * cw - 2.0f * sp, ch), cm_mode == CM_XP)) cm_mode = CM_XP;
    }
    ImGui::Spacing();
    {   // deux panneaux (empiles si etroit)
        const float W = ImGui::GetContentRegionAvail().x;
        const bool wide = W >= 620.0f * sc;
        const float lw = wide ? floorf((W - sp) * 0.5f) : W;
        BeginColumn(lw);
        if (cm_mode == CM_PROFILE)   CatProfilePanel(cur, sc);
        else if (cm_mode == CM_LOOK) CatBreedPanel(cur, sc);
        else                         CatXpPanel(cur, sc);
        EndColumn();
        if (wide) ImGui::SameLine(0.0f, sp);
        BeginColumn(wide ? W - lw - sp : W);
        if (cm_mode == CM_PROFILE)   CatPreviewBox(cur, sc);
        else if (cm_mode == CM_LOOK) CatColorPanel(sc);
        else                         CatRankPanel(cur, sc);
        EndColumn();
    }
    ImGui::Spacing();
    {   // barre d'actions
        const float W = ImGui::GetContentRegionAvail().x;
        const float cw = floorf((W - sp) * 0.32f), lw = W - cw - sp, bh = 58.0f * sc;
        if (ActionBtn("##cm_cancel", ICON_FA_XMARK, TR(bp_del_cancel), TR(cm_cancel_sub), ImVec2(cw, bh))) CatResetEdits(cur);
        ImGui::SameLine(0.0f, sp);
        if (cm_mode == CM_XP) {
            const int hi = g_catMaxExp > 0 ? g_catMaxExp : 9999999;
            const int v = ImClamp(atoi(cat_eExp), 0, hi);
            char sub[64]; snprintf(sub, sizeof(sub), ICON_FA_ARROW_RIGHT " %d", v);
            if (ActionBtn("##cm_go", ICON_FA_STAR, TR(cm_set_xp), sub, ImVec2(lw, bh), BTN_PRIMARY, cat_pend == 0 && cat_eExp[0] != '\0')) {
                cat_qExp = v; cat_pend = 2;
            }
        } else {
            std::string ch;
            const int n = CatChanges(cur, &ch);
            if (ActionBtn("##cm_go", ICON_FA_CHECK, TR(cm_apply), n > 0 ? ch.c_str() : TR(cm_nochange), ImVec2(lw, bh), BTN_PRIMARY, cat_pend == 0 && n > 0)) {
                snprintf(cat_qName, sizeof(cat_qName), "%s", cat_eName);
                cat_qGender = cat_eGender; cat_qBreed = cat_eBreed; cat_qColor = cat_eColor;
                cat_pend = 1;
            }
        }
    }
    EndBox();
    EndList();
}

// ── Onglet Chats : cartes + fiche ──
static void DrawCatsTab(float sc) {
    using namespace ZukeBR;
    if (cat_page) {
        const CatRow* cur = nullptr;
        for (const CatRow& r : g_catRows) if (r.stack == cat_target) { cur = &r; break; }
        if (!cur) cat_page = false;                  // chat disparu -> retour liste
        else { DrawCatDetailPage(cur, sc); return; }
    }
    BeginList("##catlist", ImVec2(0, 0));
    BeginBox("##cats");
    char t[64]; snprintf(t, sizeof(t), "%s (%d)", TR(cat_title), (int)g_catRows.size());
    if (PetPaneTitle(ICON_FA_CAT, t, TR(cat_list_sub), ICON_FA_ARROWS_ROTATE "###catref")) pet_want = true;
    int perRow = 1;
    const float cw = PetCardWidth(&perRow);
    for (int i = 0; i < (int)g_catRows.size(); i++) {
        const CatRow& r = g_catRows[i];
        if (i % perRow != 0) ImGui::SameLine();
        BeginColumn(cw);
        bool ld = false;
        ImTextureID tx = PetTex(CatSprite(r.breed, r.kitten), false, nullptr, "", &ld);
        std::vector<PetBadge> bd;
        char b[48];
        snprintf(b, sizeof(b), "%s %d", TR(pet_rank), r.rank); bd.push_back({ b, true });
        bd.push_back({ r.gender == 0 ? "M" : "F", false });
        if (r.kitten) bd.push_back({ TR(cat_kitten), false });
        snprintf(b, sizeof(b), "#%d", r.color); bd.push_back({ b, false });
        char sub[96]; snprintf(sub, sizeof(sub), "%s  |  %s %d", CatBreedLabel(r.breed).c_str(), TR(cat_xp), r.exp);
        char cid[24]; snprintf(cid, sizeof(cid), "cat%d", i);
        if (PetCardRow(cid, tx, ld, r.name.empty() ? "-" : r.name.c_str(), sub, bd, r.stack == cat_target)) {
            cat_target = r.stack; cat_page = true; cm_mode = CM_PROFILE;
            CatResetEdits(&r);
        }
        EndColumn();
    }
    if (g_catRows.empty()) Note(TR(cat_none));
    EndBox();
    EndList();
}

void DrawPetsEditor() {
    using namespace ZukeBR;
    ImGui::PushID("ldoe_pets");
    if (!pet_init) { pet_init = true; pet_want = true; }
    if (g_petReady) {
        std::lock_guard<std::mutex> lk(pet_mtx);
        g_petRows = g_petBack; g_petColors = g_petColorsBack; g_petPerks = g_petPerksBack;
        g_petColorNames = g_petColorNamesBack;
        g_petColorIcons = g_petColorIconsBack;
        g_petPerkIcons  = g_petPerkIconsBack;
        g_petPerkNames  = g_petPerkNamesBack;
        g_petPerkDescs  = g_petPerkDescsBack;
        PetBuildFamilies();                  // familles de perks du jeu (References.PetPerks)
        g_catRows = g_catBack; g_catBreeds = g_catBreedsBack; g_catColors = g_catColorsBack;
        g_catMaxExp = g_catMaxExpBack;
        g_petReady = false;
    }
    if (pet_statusSeq != pet_statusSeen) {
        pet_statusSeen = pet_statusSeq;
        if (pet_statusId != nullptr) ShowToast(pet_statusId, pet_statusId == TR(pet_applied));
    }
    const float sc = g_MenuScale;

    // ── Sous-onglets Chiens / Chats ──
    {
        static const int ids[] = { 0, 1 };
        static const char* const icons[] = { ICON_FA_DOG, ICON_FA_CAT };
        const char* const labels[] = { TR(pet_tab_dogs), TR(pet_tab_cats) };
        const int prev = pet_tab;
        PagePills(ids, icons, labels, 2, &pet_tab);
        if (pet_tab != prev) { pet_page = false; cat_page = false; pet_want = true; }
    }
    if (pet_tab == 1) { DrawCatsTab(sc); ImGui::PopID(); return; }

    // ── PAGE CHIEN : fiche complete quand une carte est ouverte ──
    if (pet_page) {
        const PetRow* cur = nullptr;
        for (const PetRow& r : g_petRows) if (r.uid == pet_uidSel) { cur = &r; break; }
        if (!cur || !pet_target) pet_page = false;   // pet disparu -> retour liste
        else {
            if (cur->stack != pet_target && pet_pend == 0)
                pet_target = cur->stack;             // re-accroche a l'instance vivante
            DrawPetDetailPage(cur, sc);
            ImGui::PopID();
            return;
        }
    }

    BeginList("##doglist", ImVec2(0, 0));
    // ── Outils : croissance instantanee + nourriture (PetWorkbench._feed) ──
    BeginBox("##dog_tools");
    PetPaneTitle(ICON_FA_SCREWDRIVER_WRENCH, TR(pet_tools), nullptr);
    if (RowToggle("##doggrow", TR(cb_skip_dog_grow), &var.CheckGrown)) {
        ShowToastToggle(TR(cb_skip_dog_grow), var.CheckGrown);
        SaveConfig();
        ApplyPresets();
    }
    // Nourriture : valeur + duree restante (calcul du jeu), saisie bornee,
    // raccourcis en JOURS (consommation reelle des chiens) ; MAX = 30 jours.
    {
        const double perDay = g_petFeedPerDay;
        const double days   = g_petFeedDays;
        const double cap    = perDay > 0.0 ? perDay * 365.0 : 1e9;   // jamais de valeur hors des dates du jeu
        const double maxV   = perDay > 0.0 ? perDay * 30.0 : 100000.0;
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ColMuted(), ICON_FA_BONE "  %s", TR(pet_food));
        ImGui::SameLine();
        { char fv[32]; snprintf(fv, sizeof(fv), "%.0f", (double)g_petFeed); Badge(fv, true); }
        if (days >= 0.0 && days < 100000.0) {
            char dl[48]; snprintf(dl, sizeof(dl), "~%.1f %s", days, TR(pet_days));
            ImGui::SameLine(); Badge(dl);
        }
        const float sp = ImGui::GetStyle().ItemSpacing.x;
        char fa[64]; snprintf(fa, sizeof(fa), ICON_FA_CHECK "  %s###petfapply", TR(pet_apply));
        char mx[64]; snprintf(mx, sizeof(mx), "MAX (30 %s)###petfmax", TR(pet_days));
        const float aw = ImGui::CalcTextSize(fa, ImGui::FindRenderedTextEnd(fa)).x + 30.0f * sc;
        const float mw = ImGui::CalcTextSize(mx, ImGui::FindRenderedTextEnd(mx)).x + 30.0f * sc;
        PetKbField("petfood", pet_eFood, sizeof(pet_eFood), ImMax(110.0f * sc, ImGui::GetContentRegionAvail().x - aw - mw - 2.0f * sp));
        ImGui::SameLine();
        if (Btn(fa, ImVec2(aw, 0.0f), BTN_PRIMARY, pet_pend == 0)) { pet_qFood = ImClamp(atof(pet_eFood), 0.0, cap); pet_pend = 3; }
        ImGui::SameLine();
        if (Btn(mx, ImVec2(mw, 0.0f), BTN_SECONDARY, pet_pend == 0)) {
            pet_qFood = maxV; pet_pend = 3;
            snprintf(pet_eFood, sizeof(pet_eFood), "%.0f", maxV);
        }
        if (perDay > 0.0) {                                       // +1 / +7 jours
            static const int addDays[2] = { 1, 7 };
            for (int i = 0; i < 2; i++) {
                if (i) ImGui::SameLine();
                char ab[48]; snprintf(ab, sizeof(ab), "+%d %s###petfd%d", addDays[i], TR(pet_days), i);
                if (Btn(ab, ImVec2(0.0f, 0.0f), BTN_SECONDARY, pet_pend == 0)) {
                    pet_qFood = ImClamp((double)g_petFeed + perDay * addDays[i], 0.0, cap);
                    pet_pend = 3;
                }
            }
        }
        Note(TR(pet_food_note));
    }
    EndBox();
    ImGui::Spacing();

    // ── Cartes des chiens ──
    BeginBox("##dogs");
    char t[64]; snprintf(t, sizeof(t), "%s (%d)", TR(pet_title), (int)g_petRows.size());
    if (PetPaneTitle(ICON_FA_DOG, t, TR(pet_list_sub), ICON_FA_ARROWS_ROTATE "###petref")) {
        pet_want = true; pet_forceAnchor = true;
    }
    int perRow = 1;
    const float cw = PetCardWidth(&perRow);
    for (int i = 0; i < (int)g_petRows.size(); i++) {
        const PetRow& r = g_petRows[i];
        if (i % perRow != 0) ImGui::SameLine();
        BeginColumn(cw);
        bool ld = false;
        ImTextureID tx = PetTex(PetDogSprite(r.color, r.where == 2), false, "breeds", r.id, &ld);
        std::vector<PetBadge> bd;
        char b[64];
        snprintf(b, sizeof(b), "%s %d/%d", TR(pet_rank), r.rank, PET_RANK_MAX); bd.push_back({ b, true });
        bd.push_back({ r.gender == 0 ? "M" : "F", false });
        snprintf(b, sizeof(b), "%s: %d", TR(pet_perks), r.perks); bd.push_back({ b, false });
        auto itn = g_petColorNames.find(r.color);
        if (itn != g_petColorNames.end()) bd.push_back({ itn->second, false });
        if (r.where >= 0) bd.push_back({ PetWhereLabel(r.where), r.where == 1 });
        char sub[96]; snprintf(sub, sizeof(sub), "%s  |  Uid %d", r.id.c_str(), r.uid);
        char cid[24]; snprintf(cid, sizeof(cid), "dog%d", r.uid);
        if (PetCardRow(cid, tx, ld, r.name.empty() ? "-" : r.name.c_str(), sub, bd, r.uid == pet_uidSel, &r.curPerks)) {
            pet_target = r.stack; pet_uidSel = r.uid; pet_page = true;
            snprintf(pet_eName,  sizeof(pet_eName),  "%s", r.name.c_str());
            snprintf(pet_eColor, sizeof(pet_eColor), "%s", r.color.c_str());
            pet_eRank = r.rank; pet_eGender = r.gender;
        }
        EndColumn();
    }
    if (g_petRows.empty()) Note(TR(pet_none));
    if (pet_pend) ImGui::TextColored(ColWarn(), "%s", TR(bp_processing));
    EndBox();
    EndList();
    ImGui::PopID();
}
