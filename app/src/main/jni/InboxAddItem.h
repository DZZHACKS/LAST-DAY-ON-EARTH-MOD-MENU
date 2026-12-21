// =====================================================================
//  InboxAddItem.h — INBOX reclamable (ShopInbox) : AJOUT + GESTION.
//
//  Dump LastDay-v1.49.5 (Client.dll) :
//    Assets.Core.Models.Users.Player : Entity   -> get_ShopInbox() (le
//        Player EST l'IEntity demande)
//    Assets.Core.Models.Shop.ShopInbox.ShopInbox
//        Add(string id, int count, IEntity player, IDictionary initNode)  slot 11
//        RemoveItem(IShopInboxItem item)                                  slot 13
//        List<IShopInboxItem> _items @0x30
//    Assets.Core.Models.Shop.ShopInboxItem.ShopInboxItem
//        get_Count() slot 9 | <Uid> @0x28 | _description @0x38
//        -> ShopInboxItemDescription._stackId @0x28  (= l'item id)
//
//  Modifier quantite / remplacer = RemoveItem + Add (fiable, pas
//  d'IntPrivate a ecrire). Suppression protegee par une popup
//  IRREVERSIBLE : maintenir 10 s + bouton Annuler.
//
//  Tout le travail IL2CPP tourne sur le THREAD DU JEU (InboxGameTick,
//  appele depuis Hooks.h::new_camera). Fournit aussi le PICKER partage
//  (g_ibItemIds...) reutilise par BackpackManager.h.
//
//  Inclure APRES Languages.h (GetText) + Toast.h (ShowToast) + Globals.h
//  (g_MenuScale) + Brand/ZukeBRItems.h (page a deux panneaux), et AVANT
//  BackpackManager.h.
// =====================================================================
#pragma once

#include <vector>
#include <string>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <unordered_set>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include "AutoUpdate/Il2CppLiveness.h"

// ─────────────────────────────────────────────────────────────────────
//  Picker d'items (PARTAGE avec BackpackManager.h)
// ─────────────────────────────────────────────────────────────────────
static std::vector<std::string> g_ibItemIds;
static std::vector<int>         g_ibIdFiltered;
// Sous-ensemble reellement accepté par ShopInbox. Le catalogue d'inventaire
// reste complet pour le Backpack, mais l'Inbox ne doit jamais promettre les
// milliers d'IDs qui ne peuvent pas devenir des messages.
static std::vector<int>         g_ibInboxFiltered;
static char  g_ibIdSearch[64]  = "", g_ibIdSearchPrev[64] = "\x01";
static char  g_ibAddId[64]     = "";
static char  g_ibAddCntBuf[16] = "1";
static bool  g_ibAddInit = false;
// Etapes du flux d'ajout : catalogue (choix) puis selection (quantites et
// envoi). Cette separation evite le panneau droit surcharge.
static int   g_ibAddStage = 0;
// 0=all, 1=consumable, 2=material, 3=resource, 4=component, 5=weapon,
// 6=equipment, 7=other.
static int   g_ibAddCategory = 0;
// La selection des categories est un popup flottant : aucune ligne de liste
// ne se deplace a l'ouverture ou a la fermeture du filtre.

// Catalogue REEL de l'inbox : ShopInbox.Description.Items est un
// Dictionary<string, ShopInboxItemDescription>. ShopInbox.Add() echoue en
// SILENCE pour tout id absent de ce dictionnaire -> le picker montrait 2649
// items alors qu'une poignee seulement est acceptee. On filtre dessus.
// stackId d'inventaire -> vrai itemId de ShopInbox.Description.Items.
// Le dump confirme que ShopInbox.Add(string) attend l'ID Inbox, qui n'est
// pas necessairement le StackId de l'objet affiche dans le catalogue.
static std::unordered_map<std::string, std::string> g_ibEligible;
static int g_ibCompatibleTypes = 0;
static bool g_ibEligibleBuilt = false;
// Repli technique pour une pile construite depuis une entree officielle. Le
// picker Inbox reste volontairement limite aux descriptions ShopInbox que le
// jeu accepte reellement ; le catalogue complet demeure dans Backpack.
static void* g_ibStackTemplateDesc = nullptr;
static void* g_ibStackTemplateGroup = nullptr;

static std::vector<std::string> g_ibItemIdsBack;
// id -> ContentCategoryTag fourni par le jeu (Material, Consumable, ...).
// Comme les IDs, ce snapshot est publie seulement une fois complet.
static std::unordered_map<std::string, std::string> g_ibItemCats, g_ibItemCatsBack;
static bool          g_ibIdsBuilt = false;
static volatile bool g_ibIdsReady = false;

// ── ShopInbox (add) ──
static bool   ib_resolved = false;
static void*  g_ibPlayer = nullptr;   // Player (= IEntity)
static void* (*fn_get_shopinbox)(void*, void*)                     = nullptr; static void* mi_get_shopinbox = nullptr;
static void  (*fn_shop_add)(void*, void*, int, void*, void*, void*) = nullptr; static void* mi_shop_add      = nullptr;

// ── ShopInbox (gestion) ──
static void  (*fn_ib_removeitem)(void*, void*, void*) = nullptr; static void* mi_ib_removeitem = nullptr; // RemoveItem(item)
static void* (*fn_ib_getdesc)(void*, void*)          = nullptr; static void* mi_ib_getdesc  = nullptr; // ShopInbox.get_Description
static void* (*fn_ib_getitems)(void*, void*)         = nullptr; static void* mi_ib_getitems = nullptr; // ShopInboxItemsDescription.get_Items
static double (*fn_ib_expts)(void*, void*, void*)    = nullptr; static void* mi_ib_expts    = nullptr; // GetExpiringTs(IEntity)
static bool   (*fn_ib_isexp)(void*, void*, void*)    = nullptr; static void* mi_ib_isexp    = nullptr; // IsExpirable(IEntity)
static int   (*fn_ib_getcount)(void*, void*)          = nullptr; static void* mi_ib_getcount   = nullptr; // ShopInboxItem.get_Count()
// Offsets de champs : resolus en AUTO par IL2CPP (InboxResolveMethods). Valeurs = repli.
static size_t IB_OFF_ITEMS  = 0;   // ShopInbox._items
static size_t IB_OFF_UID    = 0;   // ShopInboxItem.<Uid>
static size_t IB_OFF_DESC   = 0;   // ShopInboxItem._description
static size_t IB_OFF_SID    = 0;   // ShopInboxItemDescription._stackId
static size_t IB_OFF_DESCID = 0;
static size_t IB_OFF_INBOX_GROUPS = 0;
static size_t IB_OFF_IBDESC_ID = 0, IB_OFF_IBDESC_FILTERS = 0, IB_OFF_IBDESC_REQ = 0;
static size_t IB_OFF_IBDESC_STACK = 0, IB_OFF_IBDESC_GROUP = 0, IB_OFF_IBDESC_EXP = 0;
static size_t IB_OFF_DESC_CAT = 0; // InventoryStackDescription.ContentCategoryTag
static void*  mi_ib_stack_ctor = nullptr;
static void*  mi_ib_add_item = nullptr;
static void*  mi_ib_change_amount = nullptr;

// ── Statut (StringID, traduit + toast) ──
static const char*   g_ibStatusId = nullptr;
// Message de resultat construit a la fin d'un envoi progressif. Sa duree de
// vie est statique car il est lu par le thread de rendu via IB_STATUS.
static char          g_ibStatusBuf[160] = "";
static bool  g_ibStatusOk = false;
static volatile int g_ibStatusSeq = 0;
static int   g_ibStatusSeen = 0;
#define IB_STATUS(id, ok) do { g_ibStatusId = (id); g_ibStatusOk = (ok); g_ibStatusSeq++; } while (0)

// ── File de requete (render -> jeu) ──
// kind 3=add | 4=remove one | 5=remove all | 6=set qty | 7=replace
//      8=batch remove | 9=batch set qty | 10=multi add | 11=batch replace
static char         g_ibPendId[64] = "";
static volatile int g_ibPendCount  = 0;
static volatile int g_ibPendKind   = 0;
static void* volatile g_ibPendItem = nullptr;
static volatile bool  g_ibPendKeep = false;   // batch replace : chaque item garde sa quantite
// Vrai pendant qu'une operation tourne sur le thread du jeu : le rendu ne doit
// pas reecrire g_ibBatch tant que le jeu le parcourt (cf. IbBusy).
static std::atomic<bool> g_ibWorking{false};

// ── Vue des items (snapshot jeu -> rendu) ──
// expireTs : instant d'expiration (Unix, s). 0 = pas d'expiration.
struct IbItem { void* item; long uid; std::string stackId; int count; double expireTs; bool expirable; };
static std::vector<IbItem> g_ibViewRows, g_ibViewBack;
static std::mutex          g_ibViewMtx;
static volatile bool       g_ibViewReady = false, g_ibViewWant = false;
static bool                g_ibViewInit = false;

// ── Popup de confirmation (tout supprimer) ──
static bool        g_ibConfirmAll = false;

// ── Multi-AJOUT : items coches dans le picker + quantite par item ──
// Quantite en BUFFER TEXTE : saisie via le clavier natif.
struct IbAddReq { std::string id; char qty[16]; };
static std::vector<IbAddReq> g_ibMultiSel;
static std::vector<IbAddReq> g_ibMultiJob;
// Position de lecture du lot. Garder le vecteur intact evite le erase(begin())
// quadratique quand l'utilisateur coche plusieurs centaines d'items.
static size_t                 g_ibMultiJobNext = 0;
// done = tentatives traitees ; accepted = types vraiment presents dans
// ShopInbox apres Add(). Les deux valeurs sont volontairement distinctes :
// ShopInbox.Add est void et peut refuser silencieusement un id non supporte.
static std::atomic<int>       g_ibMultiDone{0}, g_ibMultiTotal{0}, g_ibMultiFailed{0}, g_ibMultiAccepted{0};
static char g_ibMultiQtyAll[16] = "1";
// Index O(1) (cf. BackpackManager) : le balayage lineaire faisait geler
// "tout cocher" sur plusieurs milliers d'items.
static std::unordered_set<std::string> g_ibMultiSet;
static bool ibMultiHas(const std::string& id) { return g_ibMultiSet.count(id) != 0; }
static void ibMultiToggle(const std::string& id, bool on) {
    if (on) {
        if (g_ibMultiSet.insert(id).second) {
            IbAddReq r; r.id = id; snprintf(r.qty, sizeof(r.qty), "1");
            g_ibMultiSel.push_back(r);
        }
        return;
    }
    if (!g_ibMultiSet.erase(id)) return;
    for (size_t k = 0; k < g_ibMultiSel.size(); k++)
        if (g_ibMultiSel[k].id == id) { g_ibMultiSel.erase(g_ibMultiSel.begin() + k); return; }
}
static void ibMultiClear() { g_ibMultiSel.clear(); g_ibMultiSet.clear(); }

// ── Lot (batch) : items coches au clic -> traites sur le thread du jeu ──
// (la selection elle-meme vit dans la page : g_ibPage, plus bas)
static std::vector<void*> g_ibBatch;          // snapshot au clic -> traite sur le jeu
static double g_ibDelOpen    = 0.0;           // ImGui::GetTime() a l'ouverture du popup

// ─────────────────────────────────────────────────────────────────────
//  Helpers (PARTAGES)
// ─────────────────────────────────────────────────────────────────────
static std::string IBReadStr(void* s) {
    if (!s) return "";
    Il2CppString* str = (Il2CppString*)s;
    int len = str->length;
    if (len <= 0 || len > 96) return "";
    const uint16_t* c = &str->start_char;
    std::string out; out.reserve(len);
    for (int i = 0; i < len; i++) { uint16_t ch = c[i]; out += (ch >= 32 && ch < 127) ? (char)ch : '?'; }
    return out;
}
static bool IBContainsCI(const std::string& hay, const char* needle) {
    if (!needle || !needle[0]) return true;
    size_t nl = 0; while (needle[nl]) nl++;
    if (nl > hay.size()) return false;
    for (size_t k = 0; k + nl <= hay.size(); k++) {
        size_t j = 0;
        for (; j < nl; j++) { char a=hay[k+j],b=needle[j]; if(a>='A'&&a<='Z')a+=32; if(b>='A'&&b<='Z')b+=32; if(a!=b)break; }
        if (j == nl) return true;
    }
    return false;
}

// Convertit le ContentCategoryTag interne du jeu en libelle court pour les
// listes. Si une vieille entree Inbox n'a plus sa description chargee, le
// repli par ID garde tout de meme une indication utile au lieu d'une colonne
// vide.
static std::string IBItemCategory(const std::string& id) {
    std::string raw;
    auto it = g_ibItemCats.find(id);
    if (it != g_ibItemCats.end()) raw = it->second;
    std::string key = raw + " " + id;
    for (char& c : key) { if (c >= 'A' && c <= 'Z') c += 32; if (c == '_' || c == '-' || c == '.') c = ' '; }
    auto has = [&](const char* t) { return key.find(t) != std::string::npos; };
    if (has("weapon") || has("gun") || has("rifle") || has("pistol") || has("machete")) return "Weapon";
    if (has("armor") || has("cloth") || has("helmet") || has("boots")) return "Equipment";
    if (has("consum") || has("food") || has("water") || has("med") || has("aid") || has("gift")) return "Consumable";
    if (has("component") || has("engine") || has("wire") || has("bolt") || has("part")) return "Component";
    if (has("material") || has("plank") || has("bar") || has("ingot") || has("hide") || has("scrap")) return "Material";
    if (has("resource") || has("ore") || has("sulfur") || has("charcoal") || has("stone") || has("wood")) return "Resource";
    // Les tags peu specifiques restent fideles a la categorie du jeu, mais
    // dans un format exploitable (ex. "building_resources" -> "Item").
    return "Item";
}
static int IBCategoryIndex(const std::string& id) {
    const std::string c = IBItemCategory(id);
    if (c == "Consumable") return 1;
    if (c == "Material")   return 2;
    if (c == "Resource")   return 3;
    if (c == "Component")  return 4;
    if (c == "Weapon")     return 5;
    if (c == "Equipment")  return 6;
    return 7;
}
static bool IBMatchesAddCategory(const std::string& id) {
    return g_ibAddCategory == 0 || IBCategoryIndex(id) == g_ibAddCategory;
}
// Les libelles suivent la langue du menu ; l'index reste stable pour le filtre.
static const char* IBCategoryLabel(int index) {
    switch (index) {
        case 1: return TR(ib_ui_cat_consumables);
        case 2: return TR(ib_ui_cat_materials);
        case 3: return TR(ib_ui_cat_resources);
        case 4: return TR(ib_ui_cat_components);
        case 5: return TR(ib_ui_cat_weapons);
        case 6: return TR(ib_ui_cat_equipment);
        case 7: return TR(ib_ui_cat_other);
        default: return TR(ib_ui_cat_all);
    }
}
// Declare avant les boutons de categorie : ils mettent a jour la vue tout de
// suite, sans attendre une nouvelle frappe dans la recherche.
static void IBFilterIds();

static float IBCategoryRowHeight() {
    return ImMax(40.0f * ZukeBR::S(), ImGui::GetFrameHeight() + 6.0f * ZukeBR::S());
}

// Une categorie par ligne : les libelles restent lisibles sur un petit panneau.
// Le Backpack garde sa recherche complete et independante.
static void IBDrawInboxCategories() {
    using namespace ZukeBR;
    const float rowH = IBCategoryRowHeight();
    for (int i = 0; i < 8; ++i) {
        char id[128];
        snprintf(id, sizeof(id), "%s###ibcat%d", IBCategoryLabel(i), i);
        if (Btn(id, ImVec2(-1.0f, rowH),
                g_ibAddCategory == i ? BTN_PRIMARY : BTN_SECONDARY)) {
            if (g_ibAddCategory != i) { g_ibAddCategory = i; IBFilterIds(); }
            ImGui::CloseCurrentPopup();
        }
    }
}

// BeginPopup auto-resizes by default. Full-width buttons inside an auto-width
// popup form a feedback loop: their -1 width removes a pixel on every frame.
// Set BOTH dimensions every frame from the anchor, labels and visible display.
static void IBDrawCategoryPopup(const ImVec2& anchorMin, const ImVec2& anchorMax) {
    if (!ImGui::IsPopupOpen("##ibcatpopup")) return;
    const float s = ZukeBR::S();
    const ImVec2 padding(12.0f * s, 10.0f * s), spacing(8.0f * s, 6.0f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, padding);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, spacing);
    ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.06f, 0.022f, 0.035f, 1.0f));

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const float margin = ImMax(8.0f * s, ImGui::GetStyle().DisplaySafeAreaPadding.x);
    const ImVec2 lo(viewport->WorkPos.x + margin, viewport->WorkPos.y + margin);
    const ImVec2 hi(viewport->WorkPos.x + viewport->WorkSize.x - margin,
                    viewport->WorkPos.y + viewport->WorkSize.y - margin);
    float labelW = 0.0f;
    for (int i = 0; i < 8; ++i) labelW = ImMax(labelW, ImGui::CalcTextSize(IBCategoryLabel(i)).x);
    const float border = ImGui::GetStyle().PopupBorderSize;
    // Reserve scrollbar space even before it appears, so labels never change
    // width when a short landscape screen needs vertical scrolling.
    const float contentW = labelW + 34.0f * s + 2.0f * padding.x
                         + ImGui::GetStyle().ScrollbarSize + 2.0f * border;
    const float anchorW = ImMin(anchorMax.x - anchorMin.x, 460.0f * s);
    const float width = ImMin(ceilf(ImMax(anchorW, contentW)), ImMax(1.0f, floorf(hi.x - lo.x)));
    const float rowH = IBCategoryRowHeight();
    const float desiredH = 8.0f * rowH + 7.0f * spacing.y + 2.0f * padding.y + 2.0f * border;
    const float gap = 3.0f * s;
    const float below = ImMax(0.0f, hi.y - anchorMax.y - gap);
    const float above = ImMax(0.0f, anchorMin.y - gap - lo.y);
    const bool useBelow = below >= desiredH || below >= above;
    const float height = ImMax(1.0f, floorf(ImMin(desiredH, useBelow ? below : above)));
    const float x = ImClamp(anchorMin.x, lo.x, ImMax(lo.x, hi.x - width));
    const float y = ImClamp(useBelow ? anchorMax.y + gap : anchorMin.y - gap - height,
                           lo.y, ImMax(lo.y, hi.y - height));
    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(width, height), ImGuiCond_Always);
    if (ImGui::BeginPopup("##ibcatpopup", ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize)) {
        IBDrawInboxCategories();
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}
static void IBFilterIds() {
    g_ibIdFiltered.clear();
    g_ibInboxFiltered.clear();
    g_ibIdFiltered.reserve(g_ibItemIds.size());
    g_ibInboxFiltered.reserve(g_ibEligible.size());
    g_ibCompatibleTypes = 0;
    for (int i = 0; i < (int)g_ibItemIds.size(); i++) {
        if (g_ibEligibleBuilt && g_ibEligible.count(g_ibItemIds[i])) ++g_ibCompatibleTypes;
        // Recherche sur l'ID *ou* le NOM traduit : l'utilisateur tape ce qu'il
        // voit a l'ecran ("Sac militaire"), pas l'identifiant interne.
        // NamePeek ne cree pas d'entree -> aucun cout cache par frappe.
        if (!IBContainsCI(g_ibItemIds[i], g_ibIdSearch) &&
            !IBContainsCI(IcnItemNamePeek(g_ibItemIds[i]), g_ibIdSearch)) continue;
        g_ibIdFiltered.push_back(i);
        // Le picker Inbox montre uniquement les descriptions que le jeu sait
        // materialiser. Les autres IDs restent disponibles dans Backpack.
        if (g_ibEligibleBuilt && g_ibEligible.count(g_ibItemIds[i]) && IBMatchesAddCategory(g_ibItemIds[i]))
            g_ibInboxFiltered.push_back(i);
    }
}
static int IBClampAtoi(const char* buf, int lo, int hi) { int v = atoi(buf); if (v<lo) v=lo; if (v>hi) v=hi; return v; }

// Champ numerique tactile (style ZUKE BR) : tap -> clavier. Utilise par toutes les pages.
static void IBNumericField(const char* id, char* buf, size_t bufSize, float w = 130.0f) {
    char fid[48];
    snprintf(fid, sizeof(fid), "###nf_%s", id);
    ZukeBR::Field(fid, buf, bufSize, w, "0");
}

// Ligne d'item : icone + nom (+ id discret), hauteur tactile. Retourne le clic.
static bool IBItemRow(const std::string& id, bool selected, float ih, bool showCheck) {
    using namespace ZukeBR;
    ImGuiWindow* win = ImGui::GetCurrentWindow();
    const ImVec2 a = win->DC.CursorPos;
    const float s = S();
    const float w = ImMax(ImGui::GetContentRegionAvail().x, 80.0f * s);
    const bool clicked = ImGui::InvisibleButton("##ibpickrow", ImVec2(w, ih));
    const bool hover = ImGui::IsItemHovered();
    const ImVec2 b(a.x + w, a.y + ih);
    ImDrawList* dl = win->DrawList;
    const float rr = 9.0f * s;
    dl->AddRectFilled(a, b, selected ? IM_COL32(88, 11, 19, 238) : hover ? IM_COL32(46, 13, 21, 236) : IM_COL32(19, 9, 13, 218), rr);
    dl->AddRect(a, b, selected ? kRedLight : IM_COL32(100, 18, 25, 180), rr, 0, selected ? 1.5f : 1.0f);
    float left = a.x + 9.0f * s;
    if (showCheck) {
        const float checkSize = 23.0f * s;
        CheckVisual(dl, ImVec2(left, a.y + (ih - checkSize) * 0.5f), checkSize, selected, false, hover);
        left += checkSize + 8.0f * s;
    }
    const float icon = ih - 12.0f * s;
    ItemIconAt(dl, id, ImVec2(left, a.y + 6.0f * s), icon);
    const float textX = left + icon + 11.0f * s;
    const std::string type = IBItemCategory(id);
    const float typeW = (w >= 320.0f * s) ? ImClamp(w * 0.24f, 80.0f * s, 120.0f * s) : 0.0f;
    const float textMax = b.x - (typeW > 0 ? typeW + 14.0f * s : 8.0f * s);
    if (typeW > 0) {
        // Couleur fondee sur la categorie canonique, texte traduit.
        ItemTypePillAt(dl, type, ImVec2(b.x - typeW - 7.0f * s, a.y + (ih - 24.0f * s) * 0.5f),
                       typeW, 24.0f * s, IBCategoryLabel(IBCategoryIndex(id)));
    }
    const std::string nm = IcnItemLabel(id);
    TextAt(dl, ImVec2(textX, a.y + 7.0f * s), kText, nm.c_str(), textMax, 1.0f);
    // Identifiant discret : utile pour distinguer deux objets au nom similaire.
    if (nm != id) TextAt(dl, ImVec2(textX, a.y + 28.0f * s), ImGui::ColorConvertFloat4ToU32(ColMuted()), id.c_str(), textMax, 0.78f);
    return clicked;
}
// Picker reutilisable (recherche + liste clippee). Ecrit l'id dans outId.
static void IBDrawPickerCore(const char* tag, char* outId, size_t outSz, float height, bool multi, bool inboxOnly) {
    ImGui::PushID(tag);
    ZukeBR::Search("###s", g_ibIdSearch, sizeof(g_ibIdSearch), -1.0f);
    // Re-filtre si le texte change OU si de nouveaux noms viennent d'etre
    // resolus (ils arrivent en differe : sans ca une recherche tapee trop tot
    // resterait incomplete).
    static int s_ibNameVer = -1;
    if (strcmp(g_ibIdSearch, g_ibIdSearchPrev) != 0 || s_ibNameVer != IcnNameVersion()) {
        snprintf(g_ibIdSearchPrev, sizeof(g_ibIdSearchPrev), "%s", g_ibIdSearch);
        s_ibNameVer = IcnNameVersion();
        IBFilterIds();
    }
    // Hauteur fixe : le choix de categorie apparait en pop-up superpose a
    // la liste. Pas de recalcul de la hauteur du catalogue lors du clic.
    if (inboxOnly) {
        char catBtn[160];
        snprintf(catBtn, sizeof(catBtn), ICON_FA_FILTER "  %s: %s   " ICON_FA_CHEVRON_DOWN "###ibcatbar",
                 TR(ib_ui_catalogue), IBCategoryLabel(g_ibAddCategory));
        if (ZukeBR::Btn(catBtn, ImVec2(-1.0f, 0.0f), g_ibAddCategory ? ZukeBR::BTN_PRIMARY : ZukeBR::BTN_SECONDARY))
            ImGui::OpenPopup("##ibcatpopup");
        IBDrawCategoryPopup(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    }
    // L'inbox n'accepte que les IDs exposes par ShopInbox.Description.Items.
    // Attendre ce catalogue evite les appels Add() invalides qui pouvaient
    // bloquer le thread du jeu quand "tout" etait coche trop tot.
    if (inboxOnly && (!g_ibEligibleBuilt || !g_ibStackTemplateDesc || !g_ibStackTemplateGroup)) {
        ZukeBR::Note(TR(ib_not_ready));
        ZukeBR::BeginList("##wait", ImVec2(0, height < 0.0f ? ImMax(90.0f * g_MenuScale, ImGui::GetContentRegionAvail().y - 16.0f * g_MenuScale) : height));
        ZukeBR::EndList();
        ImGui::PopID();
        return;
    }

    // Le même catalogue est partage avec Backpack ; l'Inbox utilise sa vue
    // valide (93 dans la version capturee), Backpack conserve tous les IDs.
    const std::vector<int>& filtered = inboxOnly ? g_ibInboxFiltered : g_ibIdFiltered;

    // Cocher d'un coup TOUT le resultat de la recherche courante.
    if (multi) {
        const int nFound = (int)filtered.size();
        char cb[64]; snprintf(cb, sizeof(cb), ICON_FA_SQUARE_CHECK "  %s (%d)###ibckfound", TR(bp_check_found), nFound);
        if (ZukeBR::Btn(cb, ImVec2(0, 0), ZukeBR::BTN_SECONDARY, nFound > 0))
            for (int idx : filtered) ibMultiToggle(g_ibItemIds[idx], true);
        ImGui::SameLine();
        if (ZukeBR::Btn(TR(bp_uncheck_all), ImVec2(0, 0), ZukeBR::BTN_SECONDARY, !g_ibMultiSel.empty())) ibMultiClear();
    }
    if (inboxOnly) {
        ImGui::SetWindowFontScale(0.84f);
        ImGui::TextColored(ZukeBR::ColMuted(), "%s", TR(ib_ui_col_item));
        const float tw = ImGui::CalcTextSize(TR(ib_ui_col_type)).x;
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - tw));
        ImGui::TextColored(ZukeBR::ColMuted(), "%s", TR(ib_ui_col_type));
        ImGui::SetWindowFontScale(1.0f);
    }
    ZukeBR::BeginList("##l", ImVec2(0, height < 0.0f ? ImMax(90.0f * g_MenuScale, ImGui::GetContentRegionAvail().y - 20.0f * g_MenuScale) : height));
    {
        const float ih = (inboxOnly ? 53.0f : 40.0f) * g_MenuScale;
        ImGuiListClipper clip; clip.Begin((int)filtered.size());
        while (clip.Step())
            for (int row = clip.DisplayStart; row < clip.DisplayEnd; row++) {
                const std::string& id = g_ibItemIds[filtered[row]];
                ImGui::PushID(id.c_str());        // ID stable (liste filtrable)
                if (multi && !inboxOnly) {
                    bool sel = ibMultiHas(id);
                    if (ImGui::Checkbox("##m", &sel)) ibMultiToggle(id, sel);
                    ImGui::SameLine();
                }
                const bool picked = multi ? ibMultiHas(id) : (strcmp(id.c_str(), outId) == 0);
                if (IBItemRow(id, picked, ih, multi && inboxOnly)) {
                    snprintf(outId, outSz, "%s", id.c_str());
                    // La ligne entiere est tactile : dans le catalogue, on
                    // peut donc cocher/decocher sans viser la petite case.
                    if (multi) ibMultiToggle(id, !picked);
                }
                ImGui::PopID();
            }
    }
    ZukeBR::EndList();
    ImGui::PopID();
}
// Picker generique conserve pour le Backpack : il peut proposer tout le
// catalogue d'inventaire. L'inbox utilise le wrapper filtre ci-dessous.
static void IBDrawPicker(const char* tag, char* outId, size_t outSz, float height, bool multi = false) {
    IBDrawPickerCore(tag, outId, outSz, height, multi, false);
}
static void IBDrawInboxPicker(const char* tag, char* outId, size_t outSz, float height, bool multi = false) {
    IBDrawPickerCore(tag, outId, outSz, height, multi, true);
}

// ─────────────────────────────────────────────────────────────────────
//  Resolution + recherche (THREAD DU JEU)
// ─────────────────────────────────────────────────────────────────────
// Resout un offset de champ via IL2CPP ; repli (fb) si echec / valeur aberrante.
static size_t IBFieldOff(const char* ns, const char* cls, const char* field, size_t fb) {
    size_t o = Il2CppGetFieldOffset("Client.dll", ns, cls, field);
    return (o == (size_t)-1 || o < 0x10 || o > 0x400) ? fb : o;
}
static void InboxResolveMethods() {
    if (ib_resolved) return;
    ib_resolved = true;
    const char* IMG = "Client.dll";
    // --- offsets de champs : 100% auto (IL2CPP), repli = valeur connue ---
    IB_OFF_ITEMS  = IBFieldOff("Assets.Core.Models.Shop.ShopInbox",     "ShopInbox",                "_items",              0x30);
    IB_OFF_UID    = IBFieldOff("Assets.Core.Models.Shop.ShopInboxItem", "ShopInboxItem",            "<Uid>k__BackingField", 0x28);
    IB_OFF_DESC   = IBFieldOff("Assets.Core.Models.Shop.ShopInboxItem", "ShopInboxItem",            "_description",        0x38);
    IB_OFF_SID    = IBFieldOff("Assets.Core.Models.Shop.ShopInboxItem", "ShopInboxItemDescription", "_stackId",            0x28);
    IB_OFF_DESCID = IBFieldOff("Assets.Core.Models.InventoryModels.InventoryStack", "InventoryStackDescription", "_id",     0x10);
    IB_OFF_DESC_CAT = IBFieldOff("Assets.Core.Models.InventoryModels.InventoryStack", "InventoryStackDescription", "<ContentCategoryTag>k__BackingField", 0x48);
    IB_OFF_INBOX_GROUPS   = IBFieldOff("Assets.Core.Models.Shop.ShopInboxItem", "ShopInboxItemsDescription", "<Groups>k__BackingField", 0x20);
    IB_OFF_IBDESC_ID      = IBFieldOff("Assets.Core.Models.Description", "Description", "<Id>k__BackingField", 0x10);
    IB_OFF_IBDESC_FILTERS = IBFieldOff("Assets.Core.Models.Shop.ShopInboxItem", "ShopInboxItemDescription", "<InboxFilterTags>k__BackingField", 0x18);
    IB_OFF_IBDESC_REQ     = IBFieldOff("Assets.Core.Models.Shop.ShopInboxItem", "ShopInboxItemDescription", "<TakeRequirement>k__BackingField", 0x20);
    IB_OFF_IBDESC_STACK   = IBFieldOff("Assets.Core.Models.Shop.ShopInboxItem", "ShopInboxItemDescription", "_stackId", 0x28);
    IB_OFF_IBDESC_GROUP   = IBFieldOff("Assets.Core.Models.Shop.ShopInboxItem", "ShopInboxItemDescription", "_groupId", 0x30);
    IB_OFF_IBDESC_EXP     = IBFieldOff("Assets.Core.Models.Shop.ShopInboxItem", "ShopInboxItemDescription", "_expiringTsDescription", 0x38);
    fn_get_shopinbox = (void*(*)(void*,void*)) Il2CppGetMethodOffset(IMG, "Assets.Core.Models.Users", "Player", "get_ShopInbox", 0);
    mi_get_shopinbox =                         Il2CppGetMethod      (IMG, "Assets.Core.Models.Users", "Player", "get_ShopInbox", 0);
    fn_shop_add = (void(*)(void*,void*,int,void*,void*,void*)) Il2CppGetMethodOffset(IMG, "Assets.Core.Models.Shop.ShopInbox", "ShopInbox", "Add", 4);
    mi_shop_add =                                              Il2CppGetMethod      (IMG, "Assets.Core.Models.Shop.ShopInbox", "ShopInbox", "Add", 4);
    fn_ib_removeitem = (void(*)(void*,void*,void*)) Il2CppGetMethodOffset(IMG, "Assets.Core.Models.Shop.ShopInbox", "ShopInbox", "RemoveItem", 1);
    mi_ib_removeitem =                              Il2CppGetMethod      (IMG, "Assets.Core.Models.Shop.ShopInbox", "ShopInbox", "RemoveItem", 1);
    fn_ib_getcount = (int(*)(void*,void*)) Il2CppGetMethodOffset(IMG, "Assets.Core.Models.Shop.ShopInboxItem", "ShopInboxItem", "get_Count", 0);
    // Catalogue de l'inbox (items reellement acceptes par Add).
    fn_ib_getdesc  = (void*(*)(void*,void*)) Il2CppGetMethodOffset(IMG, oxorany("Assets.Core.Models.Shop.ShopInbox"), oxorany("ShopInbox"), oxorany("get_Description"), 0);
    mi_ib_getdesc  =                         Il2CppGetMethod      (IMG, oxorany("Assets.Core.Models.Shop.ShopInbox"), oxorany("ShopInbox"), oxorany("get_Description"), 0);
    fn_ib_getitems = (void*(*)(void*,void*)) Il2CppGetMethodOffset(IMG, oxorany("Assets.Core.Models.Shop.ShopInboxItem"), oxorany("ShopInboxItemsDescription"), oxorany("get_Items"), 0);
    mi_ib_getitems =                         Il2CppGetMethod      (IMG, oxorany("Assets.Core.Models.Shop.ShopInboxItem"), oxorany("ShopInboxItemsDescription"), oxorany("get_Items"), 0);
    // Expiration : GetExpiringTs(IEntity) -> instant ; IsExpirable(IEntity) -> l'item expire-t-il.
    fn_ib_expts = (double(*)(void*,void*,void*)) Il2CppGetMethodOffset(IMG, oxorany("Assets.Core.Models.Shop.ShopInboxItem"), oxorany("ShopInboxItem"), oxorany("GetExpiringTs"), 1);
    mi_ib_expts =                                Il2CppGetMethod      (IMG, oxorany("Assets.Core.Models.Shop.ShopInboxItem"), oxorany("ShopInboxItem"), oxorany("GetExpiringTs"), 1);
    fn_ib_isexp = (bool(*)(void*,void*,void*))   Il2CppGetMethodOffset(IMG, oxorany("Assets.Core.Models.Shop.ShopInboxItem"), oxorany("ShopInboxItem"), oxorany("IsExpirable"), 1);
    mi_ib_isexp =                                Il2CppGetMethod      (IMG, oxorany("Assets.Core.Models.Shop.ShopInboxItem"), oxorany("ShopInboxItem"), oxorany("IsExpirable"), 1);
    mi_ib_getcount =                       Il2CppGetMethod      (IMG, "Assets.Core.Models.Shop.ShopInboxItem", "ShopInboxItem", "get_Count", 0);
    mi_ib_stack_ctor = Il2CppGetMethod(IMG, "Assets.Core.Models.Shop.ShopInboxItem", "ShopInboxStackItem", ".ctor", 3);
    mi_ib_add_item   = Il2CppGetMethod(IMG, "Assets.Core.Models.Shop.ShopInbox", "ShopInbox", "Add", 2);
    mi_ib_change_amount = Il2CppGetMethod(IMG, "Assets.Core.Models.Shop.ShopInboxItem", "ShopInboxItem", "ChangeAmount", 2);
}

static void InboxFindPlayer() {
    if (g_ibPlayer) return;
    std::vector<void*> ps = Il2CppFindObjects("Client.dll", "Assets.Core.Models.Users", "Player");
    for (void* p : ps) {
        if (!p || (uintptr_t)p < 0x10000) continue;
        if (fn_get_shopinbox) { void* si = fn_get_shopinbox(p, mi_get_shopinbox); if (si) { g_ibPlayer = p; return; } }
        else { g_ibPlayer = p; return; }
    }
}

static void* InboxShopInbox() {
    if (!g_ibPlayer) InboxFindPlayer();
    return (g_ibPlayer && fn_get_shopinbox) ? fn_get_shopinbox(g_ibPlayer, mi_get_shopinbox) : nullptr;
}

static void InboxBuildIds() {
    if (g_ibIdsBuilt) return;
    // Throttle : Il2CppFindObjects fait un stop_gc_world (couteux). Tant que le scan
    // revient vide, on ne retente qu'1 fois /15 ticks (evite un GC-pause par frame).
    static int s_ibScanTick = 0;
    if (s_ibScanTick++ % 15 != 0) return;
    // FIX: resoudre les offsets AVANT de lire l'id. InboxResolveMethods() n'etait
    // appele que dans le tick de l'Inbox ; si on ouvre le Backpack sans jamais avoir
    // ouvert l'Inbox, IB_OFF_DESCID restait a 0 -> on lisait le header de l'objet au
    // lieu de l'id -> chaine vide -> catalogue vide. (InboxResolveMethods est garde
    // par ib_resolved : appels multiples sans effet.)
    InboxResolveMethods();
    std::vector<void*> descs = Il2CppFindObjects("Client.dll", "Assets.Core.Models.InventoryModels.InventoryStack", "InventoryStackDescription");
    g_ibItemIdsBack.clear();
    g_ibItemCatsBack.clear();
    g_ibItemIdsBack.reserve(descs.size());
    g_ibItemCatsBack.reserve(descs.size());
    for (void* d : descs) {
        if (!d) continue;
        std::string id = IBReadStr(*(void**)((char*)d + IB_OFF_DESCID));
        if (id.empty()) continue;
        g_ibItemIdsBack.push_back(id);
        const std::string cat = IBReadStr(*(void**)((char*)d + IB_OFF_DESC_CAT));
        if (!cat.empty()) g_ibItemCatsBack[id] = cat;
    }
    // Rien trouve (descriptions pas encore chargees / trop tot) : on NE marque PAS
    // "built" -> nouvelle tentative au prochain tick, au lieu de rester vide a vie.
    if (g_ibItemIdsBack.empty()) return;
    std::sort(g_ibItemIdsBack.begin(), g_ibItemIdsBack.end());
    g_ibItemIdsBack.erase(std::unique(g_ibItemIdsBack.begin(), g_ibItemIdsBack.end()), g_ibItemIdsBack.end());
    g_ibIdsReady = true;
    g_ibIdsBuilt = true;
    // Demande les NOMS de tout le catalogue (leger, sans GPU) : sans ca la
    // recherche par nom ne trouverait que les items deja affiches une fois.
    IcnRequestNames(g_ibItemIdsBack);
}

// id (stackId) d'un ShopInboxItem via les champs (rapide, fiable).
static std::string IbItemStackId(void* it) {
    if (!it) return "";
    void* desc = *(void**)((char*)it + IB_OFF_DESC);
    return desc ? IBReadStr(*(void**)((char*)desc + IB_OFF_SID)) : "";
}

// ── Snapshot de la vue (THREAD DU JEU) ──
static void InboxBuildView() {
    std::vector<IbItem> rows;
    void* si = InboxShopInbox();
    if (si) {
        auto items = (Il2CppList<void*>*)*(void**)((char*)si + IB_OFF_ITEMS);
        int n = (items && items->items) ? items->size : 0;
        if (n < 0 || n > 10000) n = 0;
        for (int i = 0; i < n; i++) {
            void* it = (*items)[i];
            if (!it) continue;
            IbItem r;
            r.item    = it;
            r.uid     = *(long*)((char*)it + IB_OFF_UID);
            r.stackId = IbItemStackId(it);
            r.count   = fn_ib_getcount ? fn_ib_getcount(it, mi_ib_getcount) : 0;
            // Expiration (thread du jeu) : necessite l'entite joueur.
            r.expirable = false; r.expireTs = 0.0;
            if (g_ibPlayer) {
                if (fn_ib_isexp) r.expirable = fn_ib_isexp(it, g_ibPlayer, mi_ib_isexp);
                if (r.expirable && fn_ib_expts) r.expireTs = fn_ib_expts(it, g_ibPlayer, mi_ib_expts);
            }
            rows.push_back(r);
        }
    }
    std::lock_guard<std::mutex> lk(g_ibViewMtx);
    g_ibViewBack.swap(rows);
    g_ibViewReady = true;
}

// Force une resynchronisation client/serveur. SANS cet appel, les
// modifications ne vivent que dans le modele client : le menu les affiche,
// le jeu les ignore et le serveur ne les voit jamais. Le DroneController de
// ce projet fait deja exactement ca apres ses ecritures.
// Nombre d'items REELLEMENT presents dans l'inbox du jeu.
// -1 si illisible. Sert a detecter la saturation (la boite a une capacite
// maximale : au-dela, ShopInbox.Add ne fait plus rien, SANS erreur).
static int IbLiveCount(void* si) {
    if (!si || !IB_OFF_ITEMS) return -1;
    auto items = (Il2CppList<void*>*)*(void**)((char*)si + IB_OFF_ITEMS);
    if (!items || (uintptr_t)items < 0x10000) return -1;
    int n = items->size;
    return (n >= 0 && n <= 100000) ? n : -1;
}

// ShopInbox.Add() ne retourne aucun resultat. Verifier la presence du stackId
// juste apres l'appel est donc le seul accusé de reception fiable, sans
// toucher a la liste interne ni a la sauvegarde. Cette verification reste sur
// le thread du jeu et le lot n'ajoute qu'un item par tick.
static bool IbHasStackId(void* si, const std::string& wanted) {
    if (!si || !IB_OFF_ITEMS || wanted.empty()) return false;
    auto items = (Il2CppList<void*>*)*(void**)((char*)si + IB_OFF_ITEMS);
    if (!items || (uintptr_t)items < 0x10000 || !items->items) return false;
    const int n = items->size;
    if (n < 0 || n > 100000) return false;
    for (int i = 0; i < n; ++i) {
        void* it = (*items)[i];
        if (it && IbItemStackId(it) == wanted) return true;
    }
    return false;
}

// Mesure une acceptation reelle : la simple presence du StackId ne suffit
// pas si le jeu a silencieusement refuse un ajout a cause d'une limite.
static long long IbStackTotalQty(void* si, const std::string& wanted) {
    if (!si || !IB_OFF_ITEMS || wanted.empty()) return -1;
    auto items = (Il2CppList<void*>*)*(void**)((char*)si + IB_OFF_ITEMS);
    if (!items || (uintptr_t)items < 0x10000 || !items->items) return -1;
    const int n = items->size;
    if (n < 0 || n > 100000) return -1;
    long long total = 0;
    for (int i = 0; i < n; ++i) {
        void* it = (*items)[i];
        if (it && IbItemStackId(it) == wanted) {
            const int qty = fn_ib_getcount ? fn_ib_getcount(it, mi_ib_getcount) : -1;
            if (qty < 0) return -1;
            total += qty;
        }
    }
    return total;
}

// Valeur d'un Dictionary<string, T> IL2CPP. Le layout est le meme que celui
// deja utilise pour le catalogue d'inbox juste en dessous.
static void* IBDictFindValue(void* dict, const std::string& wanted) {
    if (!dict || (uintptr_t)dict < 0x10000 || wanted.empty()) return nullptr;
    void* entries = *(void**)((char*)dict + 0x18);
    int count = *(int*)((char*)dict + 0x20);
    if (!entries || (uintptr_t)entries < 0x10000 || count <= 0 || count > 20000) return nullptr;
    char* data = (char*)entries + 0x20;
    for (int i = 0; i < count; i++) {
        char* e = data + (size_t)i * 0x18;
        if (*(int*)(e + 0x0) < 0) continue;
        if (IBReadStr(*(void**)(e + 0x08)) == wanted) return *(void**)(e + 0x10);
    }
    return nullptr;
}

static void IbResync() {
    Il2CppCallStaticVoid0(oxorany("Client.dll"),
                          oxorany("Assets.Core.Models.InventoryModels.SyncSynchronization"),
                          oxorany("SyncSynchronizer"), oxorany("MarkToSynchronize"));
}

// Lit les CLES de ShopInbox.Description.Items -> ids acceptes par Add().
// ABI .NET/il2cpp : Dictionary._entries @0x18, _count @0x20 ;
// Entry{hash@0,next@4,key@8,val@0x10} de 0x18 ; donnees du tableau a +0x20.
// Ce sont des invariants de runtime, pas des offsets de jeu.
static void InboxBuildEligible() {
    if (g_ibEligibleBuilt) return;
    void* si = InboxShopInbox();
    if (!si || !fn_ib_getdesc || !fn_ib_getitems) return;
    void* desc = fn_ib_getdesc(si, mi_ib_getdesc);
    if (!desc || (uintptr_t)desc < 0x10000) return;
    void* dict = fn_ib_getitems(desc, mi_ib_getitems);
    if (!dict || (uintptr_t)dict < 0x10000) return;

    void* entries = *(void**)((char*)dict + 0x18);
    int   count   = *(int*)((char*)dict + 0x20);
    if (!entries || (uintptr_t)entries < 0x10000 || count <= 0 || count > 20000) return;

    void* groups = *(void**)((char*)desc + IB_OFF_INBOX_GROUPS);
    std::unordered_map<std::string, std::string> out;
    char* data = (char*)entries + 0x20;
    for (int i = 0; i < count; i++) {
        char* e = data + (size_t)i * 0x18;
        if (*(int*)(e + 0x0) < 0) continue;              // slot libere
        void* key = *(void**)(e + 0x08);
        void* itemDesc = *(void**)(e + 0x10);
        std::string id = IBReadStr(key);
        // Dans le dump, Description.Items est indexe par itemId Inbox,
        // tandis que ShopInboxItemDescription expose un StackId distinct.
        // La comparaison sur les seules cles ignorait donc certains objets.
        if (!id.empty() && itemDesc && (uintptr_t)itemDesc >= 0x10000) {
            const std::string stackId = IBReadStr(*(void**)((char*)itemDesc + IB_OFF_IBDESC_STACK));
            if (!stackId.empty() && !out.count(stackId)) out.emplace(stackId, id);
        }
        // Conserve un descripteur + groupe officiels comme patron immutable.
        // Chaque ajout hors-catalogue recoit ensuite son propre clone.
        if (!g_ibStackTemplateDesc && itemDesc) {
            std::string groupId = IBReadStr(*(void**)((char*)itemDesc + IB_OFF_IBDESC_GROUP));
            void* group = IBDictFindValue(groups, groupId);
            if (group) { g_ibStackTemplateDesc = itemDesc; g_ibStackTemplateGroup = group; }
        }
    }
    if (out.empty() || !g_ibStackTemplateDesc || !g_ibStackTemplateGroup) return;
    g_ibEligible.swap(out);
    g_ibEligibleBuilt = true;
    IBFilterIds();                                       // remet a jour la recherche courante
}

// Cree un ShopInboxStackItem pour une stack connue du jeu mais absente du
// dictionnaire shop. On clone uniquement les champs immutables du patron et
// remplace Id/StackId : aucun des 103 descripteurs officiels n'est modifie.
static bool InboxAddGenericStack(void* si, const std::string& id, int qty) {
    if (!si || !g_ibStackTemplateDesc || !g_ibStackTemplateGroup || !mi_ib_stack_ctor || !mi_ib_add_item || !mi_ib_change_amount) return false;
    void* sid = (void*)Il2CppString::Create(id.c_str());
    void* desc = Il2CppCreateClassInstance("Client.dll", "Assets.Core.Models.Shop.ShopInboxItem", "ShopInboxItemDescription");
    if (!sid || !desc) return false;
    // Description.Id, tags, requirement, StackId, GroupId, expiration.
    *(void**)((char*)desc + IB_OFF_IBDESC_ID)      = sid;
    *(void**)((char*)desc + IB_OFF_IBDESC_FILTERS) = *(void**)((char*)g_ibStackTemplateDesc + IB_OFF_IBDESC_FILTERS);
    *(void**)((char*)desc + IB_OFF_IBDESC_REQ)     = *(void**)((char*)g_ibStackTemplateDesc + IB_OFF_IBDESC_REQ);
    *(void**)((char*)desc + IB_OFF_IBDESC_STACK)   = sid;
    *(void**)((char*)desc + IB_OFF_IBDESC_GROUP)   = *(void**)((char*)g_ibStackTemplateDesc + IB_OFF_IBDESC_GROUP);
    *(void**)((char*)desc + IB_OFF_IBDESC_EXP)     = *(void**)((char*)g_ibStackTemplateDesc + IB_OFF_IBDESC_EXP);

    void* item = Il2CppCreateClassInstance("Client.dll", "Assets.Core.Models.Shop.ShopInboxItem", "ShopInboxStackItem");
    if (!item) return false;
    void* ctorArgs[3] = { nullptr, g_ibStackTemplateGroup, desc };
    bool ok = false;
    Il2CppInvokeSafeMi(item, mi_ib_stack_ctor, ctorArgs, &ok);
    if (!ok) return false;
    // Add(string, count, ...) initialise exactement cette valeur avant de
    // ranger l'item. Le chemin stack generique reproduit cette etape au lieu
    // de creer une pile vide ou toujours a 1.
    void* amountArgs[2] = { g_ibPlayer, &qty };
    Il2CppInvokeSafeMi(item, mi_ib_change_amount, amountArgs, &ok);
    if (!ok) return false;
    // Le constructeur reprend le chemin normal du jeu ; Add(item, player)
    // attribue l'UID, fusionne les piles et emet les evenements de l'inbox.
    void* addArgs[2] = { item, g_ibPlayer };
    Il2CppInvokeSafeMi(si, mi_ib_add_item, addArgs, &ok);
    return ok;
}

// ── Operations (THREAD DU JEU) ──
// Traitement PAR LOTS : "cocher tout le resultat" peut selectionner des
// milliers d'items. Un seul ajout maximum par tick : ShopInbox.Add peut
// declencher des allocations/synchronisations lourdes dans le jeu. La file
// avance sans aucun pic de frame, meme pour "tout selectionner".
static const int IB_MULTI_BUDGET = 1;
static void InboxDoAddMulti() {
    void* si = InboxShopInbox();
    if (!si || !fn_shop_add) {
        g_ibMultiJob.clear(); g_ibMultiJobNext = 0;
        IB_STATUS(TR(ib_not_ready), false); return;
    }
    if (g_ibMultiJob.empty() || g_ibMultiJobNext >= g_ibMultiJob.size()) {
        g_ibMultiJob.clear(); g_ibMultiJobNext = 0;
        IB_STATUS(TR(ib_choose), false); return;
    }
    if (!g_ibEligibleBuilt || !g_ibStackTemplateDesc || !g_ibStackTemplateGroup) {
        g_ibMultiJob.clear(); g_ibMultiJobNext = 0;
        IB_STATUS(TR(ib_not_ready), false); return;
    }
    int budget = IB_MULTI_BUDGET;
    while (g_ibMultiJobNext < g_ibMultiJob.size() && budget-- > 0) {
        const IbAddReq& req = g_ibMultiJob[g_ibMultiJobNext++];
        int qty = IBClampAtoi(req.qty, 1, 999999);
        // Un id deja present peut etre fusionne par le jeu : dans ce cas le
        // type est bien disponible, meme si aucune nouvelle ligne n'apparait.
        const long long qtyBefore = IbStackTotalQty(si, req.id);
        bool added = false;
        const auto eligible = g_ibEligible.find(req.id);
        if (eligible != g_ibEligible.end()) {
            void* s2 = (void*)Il2CppString::Create(eligible->second.c_str());
            if (s2) {
                // Chemin officiel pour les 103 items shop connus.
                fn_shop_add(si, s2, qty, g_ibPlayer, nullptr, mi_shop_add);
                added = true;
            }
        } else {
            added = InboxAddGenericStack(si, req.id, qty);
        }
        // L'appel est void : "added" indique seulement qu'il n'a pas leve
        // d'exception. Le jeu rejette silencieusement les ids Inventory qui
        // ne sont pas des descriptions ShopInbox valides. Ne jamais les
        // compter comme envoyes sans cette verification concrete.
        const long long qtyAfter = IbStackTotalQty(si, req.id);
        const bool materialized = added && qtyBefore >= 0 && qtyAfter > qtyBefore;
        if (materialized) g_ibMultiAccepted.fetch_add(1);
        else              g_ibMultiFailed.fetch_add(1);
        g_ibMultiDone.fetch_add(1);
    }
    if (g_ibMultiJobNext < g_ibMultiJob.size()) { g_ibPendKind = 10; return; }
    const int total = g_ibMultiTotal.load();
    const int accepted = g_ibMultiAccepted.load();
    g_ibMultiJob.clear(); g_ibMultiJobNext = 0;
    IbResync();                                                 // une seule resync, lot termine
    snprintf(g_ibStatusBuf, sizeof(g_ibStatusBuf),
             "Inbox: %d / %d item types accepted", accepted, total);
    IB_STATUS(g_ibStatusBuf, accepted == total);
}

static void InboxDoAdd() {
    void* si = InboxShopInbox();
    if (!si || !fn_shop_add) { IB_STATUS(TR(ib_not_ready), false); return; }
    if (!g_ibPendId[0]) { IB_STATUS(TR(ib_choose), false); return; }
    bool added = false;
    const auto eligible = g_ibEligible.find(g_ibPendId);
    if (eligible != g_ibEligible.end()) {
        void* s = (void*)Il2CppString::Create(eligible->second.c_str());
        if (s) { fn_shop_add(si, s, g_ibPendCount, g_ibPlayer, nullptr, mi_shop_add); added = true; }
    } else {
        added = InboxAddGenericStack(si, g_ibPendId, g_ibPendCount);
    }
    if (!added) { IB_STATUS(TR(bp_st_alloc_fail), false); return; }
    IbResync();
    IB_STATUS(TR(ib_sent), true);
}
static void InboxDoRemoveOne() {
    void* si = InboxShopInbox();
    if (!si || !fn_ib_removeitem || !g_ibPendItem) { IB_STATUS(TR(ib_not_ready), false); return; }
    fn_ib_removeitem(si, g_ibPendItem, mi_ib_removeitem);
    IbResync();
    IbResync();
    IB_STATUS(TR(bp_st_removed), true);
}
static void InboxDoRemoveAll() {
    void* si = InboxShopInbox();
    if (!si || !fn_ib_removeitem) { IB_STATUS(TR(ib_not_ready), false); return; }
    auto items = (Il2CppList<void*>*)*(void**)((char*)si + IB_OFF_ITEMS);
    int n = (items && items->items) ? items->size : 0;
    if (n < 0 || n > 10000) n = 0;
    std::vector<void*> all;
    for (int i = 0; i < n; i++) { void* it = (*items)[i]; if (it) all.push_back(it); }
    for (void* it : all) fn_ib_removeitem(si, it, mi_ib_removeitem);   // retire d'une copie -> pas d'invalidation
    IbResync();
    IB_STATUS(TR(ib_cleared), true);
}
static void InboxDoSetQty() {
    void* si = InboxShopInbox();
    if (!si || !fn_ib_removeitem || !fn_shop_add || !g_ibPendItem) { IB_STATUS(TR(ib_not_ready), false); return; }
    std::string sid = IbItemStackId(g_ibPendItem);
    if (sid.empty()) { IB_STATUS(TR(bp_st_invalid_id), false); return; }
    const auto eligible = g_ibEligible.find(sid);
    const std::string inboxId = eligible != g_ibEligible.end() ? eligible->second : sid;
    fn_ib_removeitem(si, g_ibPendItem, mi_ib_removeitem);
    void* s = (void*)Il2CppString::Create(inboxId.c_str());
    if (s) fn_shop_add(si, s, g_ibPendCount, g_ibPlayer, nullptr, mi_shop_add);
    IbResync();
    IB_STATUS(TR(bp_st_qty_changed), true);
}
static void InboxDoReplace() {
    void* si = InboxShopInbox();
    if (!si || !fn_ib_removeitem || !fn_shop_add || !g_ibPendItem || !g_ibPendId[0]) { IB_STATUS(TR(ib_not_ready), false); return; }
    const auto eligible = g_ibEligible.find(g_ibPendId);
    const std::string inboxId = eligible != g_ibEligible.end() ? eligible->second : std::string(g_ibPendId);
    fn_ib_removeitem(si, g_ibPendItem, mi_ib_removeitem);
    void* s = (void*)Il2CppString::Create(inboxId.c_str());
    if (s) fn_shop_add(si, s, g_ibPendCount, g_ibPlayer, nullptr, mi_shop_add);
    IbResync();
    IB_STATUS(TR(bp_st_replaced), true);
}
// ── BATCH (multi-selection) : retrait / changement de qte sur les items coches ──
// Garde uniquement les items ENCORE presents dans l'inbox du jeu : le lot vient
// d'un snapshot du rendu, un item reclame entre-temps ne doit jamais etre passe
// a RemoveItem (pointeur perime).
static void IbKeepLive(void* si, std::vector<void*>& v) {
    std::unordered_set<void*> live;
    auto items = (Il2CppList<void*>*)*(void**)((char*)si + IB_OFF_ITEMS);
    int n = (items && items->items) ? items->size : 0;
    if (n < 0 || n > 10000) n = 0;
    for (int i = 0; i < n; i++) { void* it = (*items)[i]; if (it) live.insert(it); }
    for (size_t k = 0; k < v.size(); ) { if (!live.count(v[k])) v.erase(v.begin() + k); else k++; }
}
static void InboxDoBatchRemove() {
    void* si = InboxShopInbox();
    if (!si || !fn_ib_removeitem || g_ibBatch.empty()) { g_ibBatch.clear(); IB_STATUS(TR(ib_not_ready), false); return; }
    IbKeepLive(si, g_ibBatch);
    for (void* it : g_ibBatch) if (it) fn_ib_removeitem(si, it, mi_ib_removeitem);   // copie -> pas d'invalidation
    g_ibBatch.clear();
    IbResync();
    IB_STATUS(TR(bp_st_removed), true);
}
// Remplace chaque item du lot par g_ibPendId. AJOUT D'ABORD : si le jeu refuse
// (boite pleine / item hors catalogue de l'inbox, Add echoue en silence), la
// liste ne grandit pas -> on GARDE l'ancien item au lieu de le perdre.
static void InboxDoBatchReplace() {
    void* si = InboxShopInbox();
    if (!si || !fn_ib_removeitem || !fn_shop_add || g_ibBatch.empty() || !g_ibPendId[0]) {
        g_ibBatch.clear(); IB_STATUS(TR(ib_not_ready), false); return;
    }
    if (g_ibEligibleBuilt && !g_ibEligible.count(g_ibPendId)) { g_ibBatch.clear(); IB_STATUS(TR(it_st_replace_part), false); return; }
    IbKeepLive(si, g_ibBatch);
    const auto eligible = g_ibEligible.find(g_ibPendId);
    const std::string inboxId = eligible != g_ibEligible.end() ? eligible->second : std::string(g_ibPendId);
    void* s = (void*)Il2CppString::Create(inboxId.c_str());
    if (!s) { g_ibBatch.clear(); IB_STATUS(TR(bp_st_alloc_fail), false); return; }
    int failed = 0;
    for (void* it : g_ibBatch) {
        if (!it) continue;
        int qty = g_ibPendKeep ? (fn_ib_getcount ? fn_ib_getcount(it, mi_ib_getcount) : 1) : g_ibPendCount;
        if (qty < 1) qty = 1;
        const int before = IbLiveCount(si);
        fn_shop_add(si, s, qty, g_ibPlayer, nullptr, mi_shop_add);
        const int after = IbLiveCount(si);
        if (before >= 0 && after >= 0 && after <= before) { failed++; continue; }
        fn_ib_removeitem(si, it, mi_ib_removeitem);
    }
    g_ibBatch.clear();
    IbResync();
    if (failed) IB_STATUS(TR(it_st_replace_part), false);
    else        IB_STATUS(TR(bp_st_replaced), true);
}
static void InboxDoBatchSetQty() {
    void* si = InboxShopInbox();
    if (!si || !fn_ib_removeitem || !fn_shop_add || g_ibBatch.empty()) { g_ibBatch.clear(); IB_STATUS(TR(ib_not_ready), false); return; }
    IbKeepLive(si, g_ibBatch);
    for (void* it : g_ibBatch) {
        if (!it) continue;
        std::string sid = IbItemStackId(it);
        if (sid.empty()) continue;
        const auto eligible = g_ibEligible.find(sid);
        const std::string inboxId = eligible != g_ibEligible.end() ? eligible->second : sid;
        fn_ib_removeitem(si, it, mi_ib_removeitem);
        void* s = (void*)Il2CppString::Create(inboxId.c_str());
        if (s) fn_shop_add(si, s, g_ibPendCount, g_ibPlayer, nullptr, mi_shop_add);
    }
    g_ibBatch.clear();
    IbResync();
    IB_STATUS(TR(bp_st_qty_changed), true);
}

// ── TICK game-thread ─────────────────────────────────────────────────
static void InboxAddTick() {
    InboxResolveMethods();
    int k = g_ibPendKind;
    if (k) {
        g_ibWorking = true;          // AVANT de liberer la file : le rendu reste "occupe"
        g_ibPendKind = 0;
        switch (k) {
            case 3: InboxDoAdd();          break;
            case 10: InboxDoAddMulti();    break;
            case 4: InboxDoRemoveOne();    break;
            case 5: InboxDoRemoveAll();    break;
            case 6: InboxDoSetQty();       break;
            case 7: InboxDoReplace();      break;
            case 8: InboxDoBatchRemove();  break;
            case 9: InboxDoBatchSetQty();  break;
            case 11: InboxDoBatchReplace(); break;
            default: break;
        }
        // Une vue complete parcourt toute l'inbox. Pendant un lot de milliers
        // d'items, ne pas la reconstruire a chaque frame : cela transformait
        // l'ajout progressif en ralentissement quadratique. Rafraichissement
        // toutes les 32 stacks, puis obligatoirement a la fin du lot.
        if (k != 10 || g_ibMultiJob.empty() || (g_ibMultiJobNext % 32u) == 0u)
            g_ibViewWant = true;
    }
    if (!g_ibIdsBuilt) InboxBuildIds();
    InboxBuildEligible();   // catalogue reel de l'inbox (no-op une fois lu)
    if (g_ibViewWant) { g_ibViewWant = false; InboxBuildView(); }
    g_ibWorking = false;    // snapshot a jour publie : le rendu peut reprendre la main
}

void InboxGameTick() {
    if (!g_ibAddInit) return;
    InboxAddTick();
}

// Toast a chaque nouveau resultat d'operation (partage par les 2 onglets).
static void IbFireStatusToast() {
    if (g_ibStatusSeq != g_ibStatusSeen) {
        g_ibStatusSeen = g_ibStatusSeq;
        if (g_ibStatusId != nullptr) ShowToast(g_ibStatusId, g_ibStatusOk);
    }
}

// ─────────────────────────────────────────────────────────────────────
//  UI — page Inbox (deux panneaux ZUKE BR, cf. Brand/ZukeBRItems.h)
//    gauche : items de l'inbox (recherche, filtre, tri, cases a cocher,
//             Remplacer / Supprimer) ; droite : fiche + actions, panneau
//             Remplacer ou panneau Ajouter.
// ─────────────────────────────────────────────────────────────────────
static ZukeBR::ItemsPage  g_ibPage;
static int                g_ibRowsVer = 0;
static std::vector<void*> g_ibDelTargets;      // cibles du popup de suppression
static bool               g_ibWantConfirm = false;

// Une operation est en file OU en cours sur le thread du jeu.
static bool IbBusy() { return g_ibPendKind != 0 || g_ibWorking.load(); }

// Snapshot du jeu -> lignes generiques (expiration en 3e colonne).
// Groupes du filtre : 0 = avec expiration, 1 = sans expiration.
static void IbBuildRows(std::vector<ZukeBR::ItemRow>& out) {
    out.clear();
    out.reserve(g_ibViewRows.size());
    const double now = (double)time(nullptr);
    for (const IbItem& r : g_ibViewRows) {
        ZukeBR::ItemRow v;
        v.key = r.item; v.id = r.stackId; v.qty = r.count;
        v.category = IBItemCategory(r.stackId);
        v.categoryDisplay = IBCategoryLabel(IBCategoryIndex(r.stackId));
        if (!r.expirable || r.expireTs <= 0.0) {
            v.sub = TR(ib_no_expire); v.subCol = ZukeBR::ColMuted(); v.group = 1; v.sortKey = 1e18;
        } else {
            const double left = r.expireTs - now;
            v.group = 0; v.sortKey = r.expireTs;
            if (left <= 0.0) { v.sub = TR(ib_expired); v.subCol = ZukeBR::ColBad(); }
            else {
                char t[32]; ZukeBR::FmtLeftShort(left, t, sizeof(t));
                v.sub = t; v.subCol = left < 3600.0 ? ZukeBR::ColBad() : ZukeBR::ColTitle();
            }
        }
        out.push_back(v);
    }
}

static void IbQueueSendSelection() {
    const int nSel = (int)g_ibMultiSel.size();
    if (!(g_ibEligibleBuilt && g_ibStackTemplateDesc && g_ibStackTemplateGroup) || nSel <= 0) return;
    g_ibMultiJob.clear();
    g_ibMultiJob.swap(g_ibMultiSel);
    g_ibMultiSet.clear();
    g_ibMultiJobNext = 0;
    g_ibMultiDone = 0;
    g_ibMultiFailed = 0;
    g_ibMultiAccepted = 0;
    g_ibMultiTotal = (int)g_ibMultiJob.size();
    g_ibPendKind = 10;
    g_ibAddStage = 0;
    g_ibPage.panel = ZukeBR::IP_PANEL_DETAIL;
}

static void IbCloseAddFlow(ZukeBR::ItemsPage& p, bool clearSelection = true) {
    if (clearSelection) ibMultiClear();
    g_ibAddStage = 0;
    p.panel = ZukeBR::IP_PANEL_DETAIL;
}

static void IbDrawSelectionPanel(bool busy, float w, float h) {
    using namespace ZukeBR;
    const float s = S();
    BeginCard("##ib_left_selection", ImVec2(w, h));
    PaneTitle(ICON_FA_PAPER_PLANE, TR(ib_ui_review_title), (int)g_ibMultiSel.size());
    {
        const float clearW = ImMax(160.0f * s, ImGui::CalcTextSize(TR(bp_uncheck_all)).x + 34.0f * s);
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - clearW));
        char cl[80]; snprintf(cl, sizeof(cl), ICON_FA_TRASH_CAN "  %s###ibselclear", TR(bp_uncheck_all));
        if (Btn(cl, ImVec2(clearW, 0.0f), BTN_SECONDARY, !busy && !g_ibMultiSel.empty())) ibMultiClear();
    }
    Note(TR(ib_ui_review_help));
    const float footH = 2.0f * ImGui::GetFrameHeight() + 20.0f * s + ImGui::GetStyle().ItemSpacing.y;
    SelectedQtyList("ibmulti_left", g_ibMultiSel, g_ibMultiSet, g_ibMultiQtyAll, sizeof(g_ibMultiQtyAll),
                    ImMax(120.0f * s, ImGui::GetContentRegionAvail().y - footH), true);
    const bool canSend = g_ibEligibleBuilt && g_ibStackTemplateDesc && g_ibStackTemplateGroup && !g_ibMultiSel.empty();
    char send[96]; snprintf(send, sizeof(send), ICON_FA_INBOX "  %s (%d)###ibsendleft", TR(ib_ui_send_action), (int)g_ibMultiSel.size());
    if (Btn(send, ImVec2(-1.0f, 0.0f), BTN_PRIMARY, !busy && canSend)) IbQueueSendSelection();
    EndCard();
}

static void IbDrawCatalogPanel(ZukeBR::ItemsPage& p, bool busy, float w, float h, bool showSelection) {
    using namespace ZukeBR;
    const float s = S();
    BeginCard("##ib_catalogue", ImVec2(w, h));
    PaneTitle(ICON_FA_BOX_OPEN, TR(ib_ui_catalog_title), (int)g_ibInboxFiltered.size());
    {
        const float closeW = ImGui::GetFrameHeight() + 4.0f * s;
        ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - closeW));
        if (IconBtn(ICON_FA_XMARK "###ibaddclose", BTN_SECONDARY)) {
            IbCloseAddFlow(p, true);
            EndCard();
            return;
        }
    }
    {
        // Affiche le nombre d'objets dont un StackId correspond a une
        // description officielle de l'Inbox, et non les 2000+ IDs inventaire.
        char coverage[160];
        snprintf(coverage, sizeof(coverage), TR(ib_ui_eligible_total),
                 g_ibCompatibleTypes, (int)g_ibItemIds.size());
        Note(coverage);
    }
    if (showSelection) {
        char note[96]; snprintf(note, sizeof(note), "%s: %d", TR(ib_ui_review_title), (int)g_ibMultiSel.size());
        Note(note);
    }
    IBDrawInboxPicker("addpick", g_ibAddId, sizeof(g_ibAddId), -1.0f, true);
    EndCard();
}

// Panneau droit "Ajouter" : un vrai flux a deux etapes. Le catalogue ne
// contient que des types de messages que ShopInbox accepte, puis la revue des
// quantites est separee avant l'envoi. Cela donne de la place aux noms/types
// et evite de melanger catalogue, selection et action irreversible.
static void IbDrawAddPanel(ZukeBR::ItemsPage& p, bool busy) {
    using namespace ZukeBR;
    const float s = S();
    if (IconBtn(ICON_FA_ARROW_LEFT "###ibaddback")) { g_ibAddStage = 0; p.panel = IP_PANEL_DETAIL; return; }
    ImGui::SameLine();
    PaneTitle(ICON_FA_PLUS, TR(it_add_items), -1, 1.18f);

    const int nSel = (int)g_ibMultiSel.size();
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    const float half = (ImGui::GetContentRegionAvail().x - gap) * 0.5f;
    char catalog[72], review[88];
    snprintf(catalog, sizeof(catalog), ICON_FA_LIST "  %s###ibaddcatalog", TR(ib_ui_catalogue));
    snprintf(review, sizeof(review), ICON_FA_LAYER_GROUP "  %s (%d)###ibaddreview", TR(ib_ui_selected), nSel);
    if (Btn(catalog, ImVec2(half, 0.0f), g_ibAddStage == 0 ? BTN_PRIMARY : BTN_SECONDARY, !busy))
        g_ibAddStage = 0;
    ImGui::SameLine(0.0f, gap);
    if (Btn(review, ImVec2(-1.0f, 0.0f), g_ibAddStage == 1 ? BTN_PRIMARY : BTN_SECONDARY, !busy && nSel > 0))
        g_ibAddStage = 1;
    RowSeparator();

    // Contenu defilant ; les controles de navigation et le bouton d'action
    // restent fixes en bas, meme quand une grande liste est ouverte.
    const float footH = ImGui::GetFrameHeight() + 8.0f * s + ImGui::GetStyle().ItemSpacing.y + 2.0f;
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::BeginChild("##ibaddscroll", ImVec2(0.0f, ImMax(ImGui::GetContentRegionAvail().y - footH, 90.0f * s)), false);
    ImGui::PopStyleColor();
    if (g_ibAddStage == 0) {
        BeginBox("##ibaddcatalogbox", 1);
        Header(ICON_FA_LIST, TR(ib_ui_catalog_title), (int)g_ibInboxFiltered.size());
        Note(TR(ib_ui_catalog_help));
        ImGui::Spacing();
        // Le picker obtient presque toute la hauteur : sur tablette, beaucoup
        // plus d'items sont lisibles sans que les quantites les compressent.
        IBDrawInboxPicker("addpick", g_ibAddId, sizeof(g_ibAddId), -1.0f, true);
        EndBox();
    } else {
        BeginBox("##ibaddreviewbox", 1);
        Header(ICON_FA_LAYER_GROUP, TR(ib_ui_review_title), nSel);
        Note(TR(ib_ui_review_help));
        ImGui::Spacing();
        if (nSel > 0) {
            const float listH = ImMax(90.0f * s, ImGui::GetContentRegionAvail().y - 118.0f * s);
            SelectedQtyList("ibmulti", g_ibMultiSel, g_ibMultiSet, g_ibMultiQtyAll, sizeof(g_ibMultiQtyAll), listH, true);
        } else {
            Note(TR(ib_ui_review_empty));
        }
        EndBox();
    }
    const int total = g_ibMultiTotal.load(), done = g_ibMultiDone.load();
    if (busy && total > 0 && done < total) {
        char progress[80]; snprintf(progress, sizeof(progress), "%s  %d / %d", TR(bp_processing), done, total);
        Note(progress);
    } else if (total > 0 && done >= total) {
        const int accepted = g_ibMultiAccepted.load();
        const int rejected = g_ibMultiFailed.load();
        char result[112];
        snprintf(result, sizeof(result), "%s: %d / %d", TR(ib_ui_result_accepted), accepted, total);
        Note(result);
        if (rejected > 0) {
            char reason[128];
            snprintf(reason, sizeof(reason), "%s: %d", TR(ib_ui_result_rejected), rejected);
            Note(reason);
        }
    }
    ImGui::EndChild();

    if (g_ibAddStage == 0) {
        char next[96];
        snprintf(next, sizeof(next), ICON_FA_ARROW_RIGHT "  %s (%d)###ibaddnext", TR(ib_ui_review_action), nSel);
        if (Btn(next, ImVec2(-1.0f, 0.0f), BTN_PRIMARY, !busy && nSel > 0)) g_ibAddStage = 1;
        return;
    }

    const float backW = ImMax(118.0f * s, (ImGui::GetContentRegionAvail().x - gap) * 0.35f);
    char backLabel[96]; snprintf(backLabel, sizeof(backLabel), ICON_FA_ARROW_LEFT "  %s###ibaddbackcatalog", TR(ib_ui_back_catalog));
    if (Btn(backLabel, ImVec2(backW, 0.0f), BTN_SECONDARY, !busy))
        g_ibAddStage = 0;
    ImGui::SameLine(0.0f, gap);
    char ok[96];
    snprintf(ok, sizeof(ok), ICON_FA_INBOX "  %s (%d)###ibaddok", TR(ib_ui_send_action), nSel);
    const bool canSend = g_ibEligibleBuilt && g_ibStackTemplateDesc && g_ibStackTemplateGroup && nSel > 0;
    if (Btn(ok, ImVec2(-1.0f, 0.0f), BTN_PRIMARY, !busy && canSend)) {
        // Transfert sans copie : avec une grande selection, dupliquer des
        // milliers de std::string ici pouvait provoquer un gros pic RAM et
        // un freeze juste avant le premier ajout.
        IbQueueSendSelection();
    }
}

// ── Popup de confirmation IRREVERSIBLE (bouton actif apres 5 s + Annuler) ──
static void IbDrawConfirmPopup() {
    using namespace ZukeBR;
    const float sc = g_MenuScale;
    ImGui::SetNextWindowSize(ImVec2(440 * sc, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 16.0f * sc);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18 * sc, 16 * sc));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.06f, 0.022f, 0.035f, 0.99f));
    ImGui::PushStyleColor(ImGuiCol_Border,  ImVec4(0.95f, 0.25f, 0.28f, 0.80f));
    if (ImGui::BeginPopupModal("##ibconfirm", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize)) {

        ImGui::TextColored(ColBad(), ICON_FA_TRIANGLE_EXCLAMATION "  %s", TR(ib_confirm_title));
        ImGui::Spacing();
        {
            const int cnt = g_ibConfirmAll ? (int)g_ibViewRows.size() : (int)g_ibDelTargets.size();
            char m[160]; snprintf(m, sizeof(m), TR(bp_del_msg), cnt);
            ImGui::PushStyleColor(ImGuiCol_Text, ColText());
            ImGui::TextWrapped("%s", m);
            ImGui::PopStyleColor();
        }
        ImGui::Spacing(); ImGui::Spacing();

        // Timer de securite 5 s : le bouton de confirmation est desactive puis s'active.
        const double remain = 5.0 - (ImGui::GetTime() - g_ibDelOpen);
        if (remain > 0.0) {
            char b[64]; snprintf(b, sizeof(b), TR(bp_del_wait), (int)remain + 1);
            char bid[80]; snprintf(bid, sizeof(bid), "%s###ibdelwait", b);
            Btn(bid, ImVec2(-1.0f, 46 * sc), BTN_DANGER, false);
        } else {
            char cl[96]; snprintf(cl, sizeof(cl), ICON_FA_TRASH_CAN "  %s###ibdelok", TR(bp_del_confirm));
            if (Btn(cl, ImVec2(-1.0f, 46 * sc), BTN_DANGER, !IbBusy())) {
                if (g_ibConfirmAll) {
                    g_ibPendKind = 5;                                   // tout supprimer
                    IpClearChecked(g_ibPage);
                } else if (!g_ibDelTargets.empty()) {
                    g_ibBatch = g_ibDelTargets;                         // cases cochees / item ouvert
                    for (void* k : g_ibDelTargets) IpSetChecked(g_ibPage, k, false);
                    g_ibPendKind = 8;
                }
                g_ibDelTargets.clear(); g_ibConfirmAll = false;
                ImGui::CloseCurrentPopup();
            }
        }

        ImGui::Spacing();
        if (Btn(TR(bp_del_cancel), ImVec2(-1.0f, 38 * sc))) {
            g_ibDelTargets.clear(); g_ibConfirmAll = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);
}

// Editable Inbox details: reuse the Backpack quantity/delete controls.
// The actual operations are queued on the game thread by DrawInboxPage.
static ZukeBR::DetailActions IbDrawItemInfo(ZukeBR::ItemsPage& p,
        const std::vector<ZukeBR::ItemRow>& rows, float w, float h, bool busy) {
    using namespace ZukeBR;
    BeginCard("##ib_item_info", ImVec2(w, h));
    PaneTitle(ICON_FA_BOX_OPEN, TR(it_inv_items));
    const DetailActions actions = DrawItemDetail(p, rows, ICON_FA_ENVELOPE, 1, busy, nullptr);
    EndCard();
    return actions;
}

void DrawInboxPage() {
    using namespace ZukeBR;
    ImGui::PushID("ldoe_inbox_page");
    if (!g_ibAddInit)  g_ibAddInit = true;
    if (!g_ibViewInit) { g_ibViewInit = true; g_ibViewWant = true; }
    if (g_ibViewReady) {
        std::lock_guard<std::mutex> lk(g_ibViewMtx);
        g_ibViewRows = g_ibViewBack; g_ibViewReady = false; g_ibRowsVer++;
    }
    if (g_ibIdsReady)  {
        g_ibItemIds = std::move(g_ibItemIdsBack);
        g_ibItemCats = std::move(g_ibItemCatsBack);
        g_ibIdsReady = false;
        IBFilterIds();
    }
    IbFireStatusToast();

    static std::vector<ItemRow> rows;
    IbBuildRows(rows);
    ItemsPage& p = g_ibPage;
    IpPurge(p, rows);
    const bool busy = IbBusy();

    const bool showSelection = !g_ibMultiSel.empty();
    const bool showAddPanel = (p.panel == IP_PANEL_ADD) || showSelection;
    const bool showReplacePanel = (!showSelection && p.panel == IP_PANEL_REPLACE);
    ListActions la;

    if (!showAddPanel && !showReplacePanel) {
        ListSpec ls;
        ls.icon = ICON_FA_ENVELOPE;
        static char inboxNowTitle[128];
        snprintf(inboxNowTitle, sizeof(inboxNowTitle), "%s (%s)", TR(ib_view_title), TR(ib_ui_current));
        ls.title = inboxNowTitle;
        ls.canRemoveAll = true;
        const char* flt[2] = { TR(it_flt_expiring), TR(ib_no_expire) };
        ls.filterNames = flt; ls.filterCount = 2;
        ls.pageSortName = TR(it_sort_expiry);
        ls.emptyNote = TR(ib_empty);
        ls.rowHeight = 44.0f;
        ls.showType = true;
        ls.footerCountItems = true;
        const Split sp = SplitPanes();
        la = DrawItemList(p, rows, g_ibRowsVer, ls, sp.leftW, sp.leftH, busy);
        if (sp.wide) ImGui::SameLine();
        const DetailActions da = IbDrawItemInfo(p, rows, sp.rightW, sp.rightH, busy);
        if (da.add) { g_ibAddStage = 0; p.panel = IP_PANEL_ADD; }
        if (da.setQty) {
            g_ibBatch = IpTargets(p);
            g_ibPendCount = IBClampAtoi(p.qty, 1, ITEM_QTY_MAX);
            if (!g_ibBatch.empty()) g_ibPendKind = 9;
        }
        if (da.del) {
            g_ibDelTargets = IpTargets(p);
            g_ibConfirmAll = false;
            g_ibWantConfirm = !g_ibDelTargets.empty();
        }
    } else {
        const Split sp = SplitPanes(0.56f); // colonnes stables pendant l'ajout/remplacement
        if (showSelection) {
            IbDrawSelectionPanel(busy, sp.leftW, sp.leftH);
        } else {
            ListSpec ls;
            ls.icon = ICON_FA_ENVELOPE;
            static char inboxNowTitle[128];
            snprintf(inboxNowTitle, sizeof(inboxNowTitle), "%s (%s)", TR(ib_view_title), TR(ib_ui_current));
            ls.title = inboxNowTitle;
            ls.canRemoveAll = true;
            const char* flt[2] = { TR(it_flt_expiring), TR(ib_no_expire) };
            ls.filterNames = flt; ls.filterCount = 2;
            ls.pageSortName = TR(it_sort_expiry);
            ls.emptyNote = TR(ib_empty);
            ls.rowHeight = 44.0f;
            ls.showType = true;
            ls.footerCountItems = true;
            la = DrawItemList(p, rows, g_ibRowsVer, ls, sp.leftW, sp.leftH, busy);
        }
        if (sp.wide) ImGui::SameLine();

        if (showReplacePanel) {
            BeginCard("##ib_right", ImVec2(sp.rightW, sp.rightH));
            const ReplaceActions ra = DrawReplacePanel(p, rows, IBDrawInboxPicker, busy);
            if (ra.cancel) p.panel = IP_PANEL_DETAIL;
            if (ra.confirm) {
                g_ibBatch = IpTargets(p);
                snprintf(g_ibPendId, sizeof(g_ibPendId), "%s", p.repId);
                g_ibPendCount = IBClampAtoi(p.repQty, 1, ITEM_QTY_MAX);
                g_ibPendKeep  = p.repKeep;
                g_ibPendKind  = 11;
                IpClearChecked(p);
                p.panel = IP_PANEL_DETAIL;
            }
            EndCard();
        } else {
            IbDrawCatalogPanel(p, busy, sp.rightW, sp.rightH, showSelection);
        }
    }

    if (la.refresh) g_ibViewWant = true;
    if (la.add) { g_ibAddStage = 0; p.panel = IP_PANEL_ADD; }
    if (!showSelection && la.replace) { p.panel = IP_PANEL_REPLACE; p.repPick = (p.repId[0] == '\0'); }
    if (la.del) { g_ibDelTargets = IpTargets(p); g_ibConfirmAll = false; g_ibWantConfirm = true; }
    if (la.removeAll) { g_ibDelTargets.clear(); g_ibConfirmAll = true; g_ibWantConfirm = true; }
    // Popup ouvert ICI (meme pile d'ID que BeginPopupModal), pas dans un panneau.
    if (g_ibWantConfirm) { g_ibWantConfirm = false; g_ibDelOpen = ImGui::GetTime(); ImGui::OpenPopup("##ibconfirm"); }
    IbDrawConfirmPopup();
    ImGui::PopID();
}

// "Inbox Controller" (Game Manager > Inbox) : liste + ajout dans une seule page.
void DrawInboxCombined() { DrawInboxPage(); }

void InitInboxAdd() { }
