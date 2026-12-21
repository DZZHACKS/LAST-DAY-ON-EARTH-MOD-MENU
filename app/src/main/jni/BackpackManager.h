#pragma once

#include <vector>
#include <string>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <unordered_set>
#include <mutex>
#include <atomic>
#include "AutoUpdate/Il2Cpp.h"
#include "AutoUpdate/Il2CppLiveness.h"

// ─────────────────────────────────────────────────────────────────────
//  Etat partage render <-> jeu
// ─────────────────────────────────────────────────────────────────────
enum BpOp { BP_NONE = 0, BP_ADD, BP_SETQTY, BP_REMOVE, BP_REPLACE, BP_BATCH_SETQTY, BP_BATCH_REMOVE, BP_ADD_MULTI, BP_BATCH_REPLACE };

// Multi-ajout : items coches dans le picker + quantite par item.
// Quantite en BUFFER TEXTE : sur Android la saisie passe par le clavier
// natif (ActivateKeyboard), pas par un widget ImGui clavier-dependant.
struct BpAddReq { std::string id; char qty[16]; };
static std::vector<BpAddReq> g_bpMultiSel;
static std::vector<BpAddReq> g_bpMultiJob;
// Un seul objet place par tick : evite les freezes lors des grandes selections.
static size_t g_bpMultiJobNext = 0;
static int g_bpMultiPlaced = 0, g_bpMultiRejected = 0;
static std::unordered_set<void*> g_bpMultiUsedCells;
static char g_bpMultiResult[160] = "";
static char g_bpMultiQtyAll[16] = "1";
// Index O(1) tenu en parallele du vecteur. Sans lui, "tout cocher" faisait un
// balayage lineaire par item : 2649 items => ~3,5 M de comparaisons de chaines
// dans UNE seule frame, d'ou le gel. Le vecteur garde l'ordre d'ajout.
static std::unordered_set<std::string> g_bpMultiSet;
static bool bpMultiHas(const std::string& id) { return g_bpMultiSet.count(id) != 0; }
static void bpMultiToggle(const std::string& id, bool on) {
    if (on) {
        if (g_bpMultiSet.insert(id).second) {
            BpAddReq r; r.id = id; snprintf(r.qty, sizeof(r.qty), "1");
            g_bpMultiSel.push_back(r);
        }
        return;
    }
    if (!g_bpMultiSet.erase(id)) return;
    for (size_t k = 0; k < g_bpMultiSel.size(); k++)
        if (g_bpMultiSel[k].id == id) { g_bpMultiSel.erase(g_bpMultiSel.begin() + k); return; }
}
static void bpMultiClear() { g_bpMultiSel.clear(); g_bpMultiSet.clear(); }

// Ligne du tableau (case occupee).
struct BpRow {
    void*       cell  = nullptr;   // IInventoryCell*  (live tant qu'affiche)
    void*       inv   = nullptr;   // IInventories* parent
    std::string part;              // nom lisible (backpack/vest/coffre/inv#N)
    int         inventoryIndex = -1;
    int         cellIndex = 0;
    std::string itemId;
    int         amount = 0;
};

// Inventaire ouvert distinct (pour l'entete + cible d'ajout).
struct BpInvEntry {
    void*       inv = nullptr;
    std::string name;
    int         inventoryIndex = -1;
    int         cells = 0;         // cases occupees
    int         total = 0;         // cases totales
};

static std::mutex              g_bpMtx;
static std::vector<BpRow>      g_bpRows,  g_bpRowsBack;
static std::vector<BpInvEntry> g_bpInvs,  g_bpInvsBack;
static volatile bool           g_bpSnapReady = false;

// File de requetes (render -> jeu).
static volatile int g_bpOp       = BP_NONE;
static char         g_bpOpId[64] = "";
static int          g_bpOpAmount = 1;
static void*        g_bpOpCell   = nullptr;   // case cible (setqty/remove/replace)
static int          g_bpOpInvIndex = -1;
static void*        g_bpOpInv    = nullptr;   // inventaire cible (add)
static bool         g_bpOpKeep   = false;     // batch replace : chaque case garde sa quantite
// Vrai pendant qu'une operation tourne sur le thread du jeu : le rendu ne doit
// pas reecrire g_bpBatch tant que le jeu le parcourt (cf. BpBusy).
static std::atomic<bool> g_bpWorking{false};

// Etat interne (jeu).
static bool   g_bpInit = false;               // 1er Draw -> active le tick
static bool   g_bpHooksOk = false;
static int    g_bpFrame = 0;
static volatile bool g_capDirty = true;
static const char*    g_bpStatusId = nullptr;     // StringID du dernier statut (-1 = aucun)
static bool   g_bpStatusOk = false;  // true = succes (vert), false = avertissement (orange)
static volatile int g_bpStatusSeq = 0;  // incremente a chaque set -> declenche un toast cote rendu
#define BP_STATUS(id, ok) do { g_bpStatusId = (id); g_bpStatusOk = (ok); g_bpStatusSeq++; } while (0)

// Buffer des cases affichees (game-thread uniquement ; rempli par les hooks).
struct BpCap { void* vm; void* ctrl; void* cell; };
static std::vector<BpCap> g_cap;

// Offsets de champs : resolus en AUTO par IL2CPP (au resolve). Valeurs = repli.
static size_t bp_off_parts = 0, bp_off_invId = 0;
static size_t bp_off_stackId = 0;   // InventoryStack.<Id>     (item id)
static size_t bp_off_cellStack = 0; // InventoryCell.<Stack>   (case vide si null)

// Methodes (fn + MethodInfo).
static void* (*m_get_inv)(void*, void*)   = nullptr; static void* mi_get_inv  = nullptr;
static int   (*m_get_ii)(void*, void*)    = nullptr; static void* mi_get_ii   = nullptr;
static int   (*m_get_ic)(void*, void*)    = nullptr; static void* mi_get_ic   = nullptr;
static void* (*m_get_stack)(void*, void*) = nullptr; static void* mi_get_stack= nullptr;

static void*    (*m_getstack_fac)(void*, void*, int, void*) = nullptr; static void* mi_getstack_fac = nullptr; // References.GetInventoryStack
static uint64_t (*m_inv_add)(void*, void*, void*)           = nullptr; static void* mi_inv_add      = nullptr; // Inventories.Add
static void     (*m_inv_changed)(void*, void*)              = nullptr; static void* mi_inv_changed  = nullptr; // CallInventoriesChanged
static void     (*m_cell_clear)(void*, void*)               = nullptr; static void* mi_cell_clear   = nullptr; // InventoryCell.Clear
static void     (*m_cell_add)(void*, void*, void*)          = nullptr; static void* mi_cell_add     = nullptr; // InventoryCell.Add

// Lecture amount/setamount : methode CONCRETE par type (dispatch par nom de
// classe). PAS de vtable (struct Il2CppClass non fiable -> freeze).
static int (*m_lim_getamt)(void*, void*)      = nullptr; static void* mi_lim_getamt = nullptr; // LimitedInventoryStack.GetAmount
static int (*m_lim_setamt)(void*, int, void*) = nullptr; static void* mi_lim_setamt = nullptr; // LimitedInventoryStack.SetAmount
static void*    g_bpRefs = nullptr;                                                                            // References singleton

// Picker (reutilise g_ibItemIds de InboxAddItem.h).
static std::vector<int> g_bpFiltered;
static char  g_bpSearch[64] = "", g_bpSearchPrev[64] = "\x01";
static char  g_bpAddId[64]  = "";  static char g_bpAddCnt[16] = "1";
static int   g_bpAddInvSel  = 0;   // cible d'ajout (index dans g_bpInvs)

// ── Lot (batch) : cases visees au clic -> traitees sur le thread du jeu ──
// (la selection elle-meme vit dans la page : g_bpPage, plus bas)
struct BpBatchItem { void* cell; void* inv; };
static std::vector<BpBatchItem> g_bpBatch;            // snapshot (cell,inv) au clic
// Popup de confirmation delete (securite : timer 5s avant que le bouton s'active)
static double g_bpDelOpen    = 0.0;                    // ImGui::GetTime() a l'ouverture

// ─────────────────────────────────────────────────────────────────────
//  Helpers IL2CPP  (AUCUN vtable : tout par champ fiable ou methode resolue)
// ─────────────────────────────────────────────────────────────────────
// Nom de classe IL2CPP d'un objet : Il2CppObject.klass @0 -> Il2CppClass.name @0x10.
// Ces deux offsets sont surs (Il2CppGetMethodOffset s'en sert deja pour matcher).
static const char* BpClassName(void* obj) {
    if (!obj || (uintptr_t)obj < 0x10000) return "";
    void* klass = *(void**)obj;
    if (!klass || (uintptr_t)klass < 0x10000) return "";
    const char* n = *(const char**)((char*)klass + 0x10);
    return n ? n : "";
}
// Item id : champ <Id>k__BackingField @0x20 de InventoryStack<T> (string, non
// obfusque). IBReadStr borne la longueur -> aucun crash si l'offset differe.
static std::string BpStackId(void* stack) {
    if (!stack || (uintptr_t)stack < 0x10000) return "";
    return IBReadStr(*(void**)((char*)stack + bp_off_stackId));
}
// Amount : la valeur est un IntPrivate (obfusque) -> obligatoirement via la
// methode concrete. On dispatch par NOM de classe (pas de vtable).
static int BpStackAmount(void* stack) {
    if (!stack) return 0;
    const char* kn = BpClassName(stack);
    if (kn[0] && strcmp(kn, "LimitedInventoryStack") == 0 && m_lim_getamt)
        return m_lim_getamt(stack, mi_lim_getamt);
    return 1;   // SingleInventoryStack et autres : item unique
}
static void BpStackSetAmount(void* stack, int amt) {
    if (!stack) return;
    const char* kn = BpClassName(stack);
    if (kn[0] && strcmp(kn, "LimitedInventoryStack") == 0 && m_lim_setamt)
        m_lim_setamt(stack, amt, mi_lim_setamt);
}
static int BpClampAtoi(const char* b, int lo, int hi) {
    // strtoll evite le depassement silencieux de atoi pour les grandes quantites.
    long long v = b ? strtoll(b, nullptr, 10) : lo;
    if (v < lo) v = lo;
    if (v > hi) v = hi;
    return (int)v;
}

// Un offset non resolu vaut 0 : lire +0 reviendrait a lire le pointeur
// de classe IL2CPP, et ferait croire que TOUTES les cases sont occupees.
static void* BpReadCellStack(void* cell) {
    if (!cell) return nullptr;
    if (m_get_stack) return m_get_stack(cell, mi_get_stack);
    if (bp_off_cellStack >= 0x10 && bp_off_cellStack <= 0x400)
        return *(void**)((char*)cell + bp_off_cellStack);
    return nullptr;
}

// Nom lisible de la partie (best-effort via offsets ; sinon "inv#N").
static std::string BpPartName(void* inv, int idx) {
    if (idx < 0) return "?";
    char fb[24]; snprintf(fb, sizeof(fb), "inv#%d", idx);
    if (!inv || (uintptr_t)inv < 0x10000) return fb;
    auto parts = (Il2CppList<void*>*)*(void**)((char*)inv + bp_off_parts);
    if (!parts || (uintptr_t)parts < 0x10000 || !parts->items ||
        (uintptr_t)parts->items < 0x10000 || idx >= parts->size || parts->size > 64) return fb;
    void* part = (*parts)[idx];
    if (!part || (uintptr_t)part < 0x10000) return fb;
    std::string id = IBReadStr(*(void**)((char*)part + bp_off_invId));
    return id.empty() ? std::string(fb) : id;
}

// ─────────────────────────────────────────────────────────────────────
//  HOOKS du registre d'UI (game-thread). Reflete _slots a tout instant.
// ─────────────────────────────────────────────────────────────────────
static void (*o_AddSlot)(void*, void*, void*, void*) = nullptr;
static void hk_AddSlot(void* self, void* cell, void* ctrl, void* mi) {
    o_AddSlot(self, cell, ctrl, mi);
    if (!cell || g_cap.size() >= (size_t)1024) return;
    for (auto& e : g_cap) if (e.cell == cell) { e.vm = self; e.ctrl = ctrl; g_capDirty = true; return; }
    g_cap.push_back({ self, ctrl, cell });
    g_capDirty = true;
}
static void (*o_RemoveSlot)(void*, void*, void*) = nullptr;
static void hk_RemoveSlot(void* self, void* cell, void* mi) {
    for (auto it = g_cap.begin(); it != g_cap.end(); ++it)
        if (it->cell == cell) { g_cap.erase(it); g_capDirty = true; break; }
    o_RemoveSlot(self, cell, mi);
}
static void (*o_ClearSlots)(void*, void*) = nullptr;
static void hk_ClearSlots(void* self, void* mi) {
    for (auto it = g_cap.begin(); it != g_cap.end(); )
        if (it->vm == self) { it = g_cap.erase(it); g_capDirty = true; } else ++it;
    o_ClearSlots(self, mi);
}
// Filet de securite : si un controleur est detruit sans passer par
// RemoveSlot/ClearSlots, on retire ses entrees avant qu'il soit libere.
static void (*o_cellDispose)(void*, void*) = nullptr;
static void hk_cellDispose(void* self, void* mi) {
    for (auto it = g_cap.begin(); it != g_cap.end(); )
        if (it->ctrl == self) { it = g_cap.erase(it); g_capDirty = true; } else ++it;
    o_cellDispose(self, mi);
}

// ─────────────────────────────────────────────────────────────────────
//  Resolution + pose des hooks (game-thread, depuis hack_thread)
// ─────────────────────────────────────────────────────────────────────
void BackpackInstallHooks() {
    if (g_bpHooksOk) return;
    // Ne pas declarer les hooks actifs avant la resolution IL2CPP.
    // Un echec temporaire doit pouvoir etre retente.

    const char* IMG  = "Client.dll";
    const char* NSVM = "Assets.Core.Game.Dialogs.Inventory.InventoryEventHandlers";
    const char* NSCC = "Assets.Core.Game.Dialogs.Inventory";
    const char* NSCELL = "Assets.Core.Models.InventoryModels.InventoryCell";
    const char* NSINV  = "Assets.Core.Models.InventoryModels";

    // -- getters de lecture --
    m_get_inv   = (void*(*)(void*,void*)) Il2CppGetMethodOffset(IMG, NSCC, "InventoryCellController", "get_Inventories", 0);
    mi_get_inv  =                         Il2CppGetMethod      (IMG, NSCC, "InventoryCellController", "get_Inventories", 0);
    m_get_ii    = (int(*)(void*,void*))   Il2CppGetMethodOffset(IMG, NSCC, "InventoryCellController", "get_InventoryIndex", 0);
    mi_get_ii   =                         Il2CppGetMethod      (IMG, NSCC, "InventoryCellController", "get_InventoryIndex", 0);
    m_get_ic    = (int(*)(void*,void*))   Il2CppGetMethodOffset(IMG, NSCC, "InventoryCellController", "get_InventoryCell", 0);
    mi_get_ic   =                         Il2CppGetMethod      (IMG, NSCC, "InventoryCellController", "get_InventoryCell", 0);
    m_get_stack = (void*(*)(void*,void*)) Il2CppGetMethodOffset(IMG, NSCELL, "InventoryCell", "get_Stack", 0);
    mi_get_stack=                         Il2CppGetMethod      (IMG, NSCELL, "InventoryCell", "get_Stack", 0);

    // -- operations --
    m_getstack_fac = (void*(*)(void*,void*,int,void*)) Il2CppGetMethodOffset(IMG, "Client.Models.References", "References", "GetInventoryStack", 2);
    mi_getstack_fac=                                   Il2CppGetMethod      (IMG, "Client.Models.References", "References", "GetInventoryStack", 2);
    m_inv_add      = (uint64_t(*)(void*,void*,void*))  Il2CppGetMethodOffset(IMG, NSINV, "Inventories", "Add", 1);
    mi_inv_add     =                                   Il2CppGetMethod      (IMG, NSINV, "Inventories", "Add", 1);
    m_inv_changed  = (void(*)(void*,void*))            Il2CppGetMethodOffset(IMG, NSINV, "Inventories", "CallInventoriesChanged", 0);
    mi_inv_changed =                                   Il2CppGetMethod      (IMG, NSINV, "Inventories", "CallInventoriesChanged", 0);
    m_cell_clear   = (void(*)(void*,void*))            Il2CppGetMethodOffset(IMG, NSCELL, "InventoryCell", "Clear", 0);
    mi_cell_clear  =                                   Il2CppGetMethod      (IMG, NSCELL, "InventoryCell", "Clear", 0);
    m_cell_add     = (void(*)(void*,void*,void*))      Il2CppGetMethodOffset(IMG, NSCELL, "InventoryCell", "Add", 1);
    mi_cell_add    =                                   Il2CppGetMethod      (IMG, NSCELL, "InventoryCell", "Add", 1);

    // -- lecture/ecriture de quantite (type concret, dispatch par nom) --
    const char* NSSTK = "Assets.Core.Models.InventoryModels.InventoryStack";
    m_lim_getamt = (int(*)(void*,void*))      Il2CppGetMethodOffset(IMG, NSSTK, "LimitedInventoryStack", "GetAmount", 0);
    mi_lim_getamt=                            Il2CppGetMethod      (IMG, NSSTK, "LimitedInventoryStack", "GetAmount", 0);
    m_lim_setamt = (int(*)(void*,int,void*))  Il2CppGetMethodOffset(IMG, NSSTK, "LimitedInventoryStack", "SetAmount", 1);
    mi_lim_setamt=                            Il2CppGetMethod      (IMG, NSSTK, "LimitedInventoryStack", "SetAmount", 1);

    // -- offsets best-effort pour le nom de la partie --
    { size_t o = Il2CppGetFieldOffset(IMG, NSINV, "Inventories", "<InventoryParts>k__BackingField"); if (o && o <= 0x1000u) bp_off_parts = o; }
    { size_t o = Il2CppGetFieldOffset(IMG, "Assets.Core.Models.InventoryModels.Inventory", "Inventory", "<Id>k__BackingField"); if (o && o <= 0x1000u) bp_off_invId = o; }
    { size_t o = Il2CppGetFieldOffset(IMG, NSSTK,  "LimitedInventoryStack", "<Id>k__BackingField");    if (o && o <= 0x1000u) bp_off_stackId   = o; }
    { size_t o = Il2CppGetFieldOffset(IMG, NSCELL, "InventoryCell",         "<Stack>k__BackingField"); if (o && o <= 0x1000u) bp_off_cellStack = o; }

    // -- pose des hooks sur le registre d'UI --
    void* add  = Il2CppGetMethodOffset(IMG, NSVM, "InventoryViewModel", "AddSlot", 2);
    void* rem  = Il2CppGetMethodOffset(IMG, NSVM, "InventoryViewModel", "RemoveSlot", 1);
    void* clr  = Il2CppGetMethodOffset(IMG, NSVM, "InventoryViewModel", "ClearSlots", 0);
    void* disp = Il2CppGetMethodOffset(IMG, NSCC, "InventoryCellController", "Dispose", 0);
    if (!add || !rem || !clr) {
        LOGW("Backpack: InventoryViewModel hooks unresolved; retry later");
        return;
    }
    g_bpHooksOk = true;
    if (add)  DobbyHook(add,  (void*)hk_AddSlot,     (void**)&o_AddSlot);
    if (rem)  DobbyHook(rem,  (void*)hk_RemoveSlot,  (void**)&o_RemoveSlot);
    if (clr)  DobbyHook(clr,  (void*)hk_ClearSlots,  (void**)&o_ClearSlots);
    if (disp) DobbyHook(disp, (void*)hk_cellDispose, (void**)&o_cellDispose);
}

// References singleton (pour creer des stacks). On lit d'abord le champ
// statique _referenceInstance (acces canonique au singleton) ; fallback
// heap-walk si besoin.
static void BpEnsureRefs() {
    if (g_bpRefs) return;
    void* ref = nullptr;
    Il2CppGetStaticFieldValue("Client.dll", "Client.Models.References", "References", "_referenceInstance", &ref);
    if (ref && (uintptr_t)ref > 0x10000) { g_bpRefs = ref; return; }
    std::vector<void*> r = Il2CppFindObjects("Client.dll", "Client.Models.References", "References");
    if (!r.empty()) g_bpRefs = r[0];
}

// ─────────────────────────────────────────────────────────────────────
//  Snapshot (game-thread) : lit toutes les cases capturees via methodes.
// ─────────────────────────────────────────────────────────────────────
static void BpBuildSnapshot() {
    std::vector<BpRow>      rows;
    std::vector<BpInvEntry> invs;

    for (auto& e : g_cap) {
        if (!e.cell || !e.ctrl) continue;
        void* inv      = m_get_inv   ? m_get_inv(e.ctrl, mi_get_inv)   : nullptr;
        int   invIndex = m_get_ii    ? m_get_ii(e.ctrl, mi_get_ii)     : -1;
        int   cellIndex= m_get_ic    ? m_get_ic(e.ctrl, mi_get_ic)     : -1;
        // Stack via methode officielle, repli sur offset seulement si valide.
        void* stack = BpReadCellStack(e.cell);
        std::string part = BpPartName(inv, invIndex);

        // Entree inventaire distincte.
        BpInvEntry* ie = nullptr;
        for (auto& x : invs) if (x.inv == inv && x.inventoryIndex == invIndex) { ie = &x; break; }
        if (!ie) { invs.push_back({ inv, part, invIndex, 0, 0 }); ie = &invs.back(); }
        ie->total++;
        bool nameIsPlaceholder = ie->name.empty() || ie->name.rfind("inv#", 0) == 0;
        bool partIsReal        = !part.empty() && part.rfind("inv#", 0) != 0;
        if (nameIsPlaceholder && partIsReal) ie->name = part;

        if (!stack) continue;          // case vide : comptee mais pas listee
        ie->cells++;
        BpRow r;
        r.cell = e.cell; r.inv = inv; r.part = part; r.inventoryIndex = invIndex; r.cellIndex = cellIndex;
        r.itemId = BpStackId(stack); r.amount = BpStackAmount(stack);
        rows.push_back(r);
    }

    std::lock_guard<std::mutex> lk(g_bpMtx);
    g_bpRowsBack.swap(rows);
    g_bpInvsBack.swap(invs);
    g_bpSnapReady = true;
}

// ── Operations (game-thread) ─────────────────────────────────────────
// Multi-ajout : chaque item dans une case VIDE DISTINCTE. On memorise les
// cases deja consommees dans le lot, sinon tout s'ecraserait dans la meme.
// Placement progressif : un objet par tick, avec verification d'occupation.
// La capacite est celle des cases capturees par l'UI du jeu. Si l'inventaire
// est plein ou ferme, on renvoie un avertissement et non un faux succes.
static void BpFinishAddMulti() {
    const int total = (int)g_bpMultiJob.size();
    const int placed = g_bpMultiPlaced;
    const int skipped = total - placed;
    if (placed > 0) {
        snprintf(g_bpMultiResult, sizeof(g_bpMultiResult), "%s %d/%d", TR(bp_st_added), placed, total);
        BP_STATUS(g_bpMultiResult, skipped == 0);
    } else if (g_bpMultiRejected > 0) {
        BP_STATUS(TR(bp_st_invalid_id), false);
    } else {
        BP_STATUS(TR(bp_st_full), false);
    }
    g_bpMultiJob.clear();
    g_bpMultiUsedCells.clear();
    g_bpMultiJobNext = 0;
    g_bpMultiPlaced = 0;
    g_bpMultiRejected = 0;
}

static void BpDoAddMulti() {
    BpEnsureRefs();
    if (!g_bpOpInv || !g_bpRefs || !m_getstack_fac || !m_cell_add || !m_get_inv ||
        (!m_get_stack && (bp_off_cellStack < 0x10 || bp_off_cellStack > 0x400))) {
        g_bpMultiJob.clear(); g_bpMultiUsedCells.clear(); g_bpMultiJobNext = 0;
        BP_STATUS(TR(bp_st_open_first), false); return;
    }
    if (g_bpMultiJob.empty()) { BP_STATUS(TR(bp_st_choose_item), false); return; }
    if (g_bpMultiJobNext >= g_bpMultiJob.size()) { BpFinishAddMulti(); return; }

    // Garder les cellules deja consommees dans ce lot : les hooks peuvent
    // ne mettre a jour la vue qu'au frame suivant.
    void* target = nullptr;
    for (const BpCap& e : g_cap) {
        if (!e.cell || !e.ctrl || g_bpMultiUsedCells.count(e.cell)) continue;
        if (m_get_inv(e.ctrl, mi_get_inv) != g_bpOpInv || (m_get_ii && m_get_ii(e.ctrl, mi_get_ii) != g_bpOpInvIndex)) continue;
        if (BpReadCellStack(e.cell)) continue;
        target = e.cell;
        break;
    }
    if (!target) { BpFinishAddMulti(); return; } // plus de cases libres

    const BpAddReq& req = g_bpMultiJob[g_bpMultiJobNext++];
    if (!req.id.empty()) {
        void* id = (void*)Il2CppString::Create(req.id.c_str());
        if (id) {
            const int qty = BpClampAtoi(req.qty, 1, 999999);
            void* stack = m_getstack_fac(g_bpRefs, id, qty, mi_getstack_fac);
            if (stack) {
                m_cell_add(target, stack, mi_cell_add);
                if (BpReadCellStack(target)) {
                    g_bpMultiUsedCells.insert(target);
                    ++g_bpMultiPlaced;
                    if (m_inv_changed) m_inv_changed(g_bpOpInv, mi_inv_changed);
                } else ++g_bpMultiRejected;
            } else ++g_bpMultiRejected;
        } else ++g_bpMultiRejected;
    } else ++g_bpMultiRejected;

    if (g_bpMultiJobNext < g_bpMultiJob.size()) {
        g_bpOp = BP_ADD_MULTI;  // continue au prochain tick du jeu
        return;
    }
    BpFinishAddMulti();
}

static void BpDoAdd() {
    BpEnsureRefs();
    if (!g_bpOpInv || !g_bpRefs || !m_getstack_fac || !m_cell_add) { BP_STATUS(TR(bp_st_open_first), false); return; }
    if (!g_bpOpId[0]) { BP_STATUS(TR(bp_st_choose_item), false); return; }

    // On evite Inventories.Add (type concret incertain -> crash). A la place,
    // on cherche une case VIDE de l'inventaire cible et on utilise cell.Add
    // (exactement le mecanisme fiable de "Remplacer").
    void* target = nullptr;
    for (auto& e : g_cap) {
        if (!e.cell || !e.ctrl) continue;
        void* inv = m_get_inv ? m_get_inv(e.ctrl, mi_get_inv) : nullptr;
        if (inv != g_bpOpInv || (m_get_ii && m_get_ii(e.ctrl, mi_get_ii) != g_bpOpInvIndex)) continue;
        if (!BpReadCellStack(e.cell)) { target = e.cell; break; }
    }
    if (!target) { BP_STATUS(TR(bp_st_full), false); return; }

    void* s = (void*)Il2CppString::Create(g_bpOpId);
    if (!s) { BP_STATUS(TR(bp_st_alloc_fail), false); return; }
    void* stack = m_getstack_fac(g_bpRefs, s, g_bpOpAmount, mi_getstack_fac);
    if (!stack) { BP_STATUS(TR(bp_st_invalid_id), false); return; }
    m_cell_add(target, stack, mi_cell_add);
    if (m_inv_changed) m_inv_changed(g_bpOpInv, mi_inv_changed);
    BP_STATUS(TR(bp_st_added), true);
}
static void BpDoSetQty() {
    if (!g_bpOpCell) { BP_STATUS(TR(bp_st_no_slot), false); return; }
    void* stack = m_get_stack ? m_get_stack(g_bpOpCell, mi_get_stack) : nullptr;
    if (!stack) { BP_STATUS(TR(bp_st_empty_slot), false); return; }
    if (g_bpOpAmount <= 0) { if (m_cell_clear) m_cell_clear(g_bpOpCell, mi_cell_clear); }
    else                   BpStackSetAmount(stack, g_bpOpAmount);
    if (m_inv_changed && g_bpOpInv) m_inv_changed(g_bpOpInv, mi_inv_changed);
    BP_STATUS(TR(bp_st_qty_changed), true);
}
static void BpDoRemove() {
    if (!g_bpOpCell || !m_cell_clear) { BP_STATUS(TR(bp_st_no_slot), false); return; }
    m_cell_clear(g_bpOpCell, mi_cell_clear);
    if (m_inv_changed && g_bpOpInv) m_inv_changed(g_bpOpInv, mi_inv_changed);
    BP_STATUS(TR(bp_st_removed), true);
}
static void BpDoReplace() {
    BpEnsureRefs();
    if (!g_bpOpCell || !g_bpRefs || !m_getstack_fac || !m_cell_clear || !m_cell_add) { BP_STATUS(TR(bp_st_replace_na), false); return; }
    if (!g_bpOpId[0]) { BP_STATUS(TR(bp_st_choose_replace), false); return; }
    void* s = (void*)Il2CppString::Create(g_bpOpId);
    if (!s) { BP_STATUS(TR(bp_st_alloc_fail), false); return; }
    void* stack = m_getstack_fac(g_bpRefs, s, g_bpOpAmount, mi_getstack_fac);
    if (!stack) { BP_STATUS(TR(bp_st_invalid_id), false); return; }
    m_cell_clear(g_bpOpCell, mi_cell_clear);
    m_cell_add(g_bpOpCell, stack, mi_cell_add);
    if (m_inv_changed && g_bpOpInv) m_inv_changed(g_bpOpInv, mi_inv_changed);
    BP_STATUS(TR(bp_st_replaced), true);
}

// ── BATCH (multi-selection) : applique sur toutes les cases cochees ──
// Une case n'est touchee que si elle est ENCORE enregistree par les hooks
// d'UI (inventaire toujours ouvert) : jamais de pointeur de case perime.
static bool BpCellLive(void* cell) {
    if (!cell) return false;
    for (const BpCap& e : g_cap) if (e.cell == cell) return true;
    return false;
}
static void BpDoBatchRemove() {
    if (g_bpBatch.empty() || !m_cell_clear) { g_bpBatch.clear(); BP_STATUS(TR(bp_st_no_slot), false); return; }
    for (const BpBatchItem& b : g_bpBatch) {
        if (!BpCellLive(b.cell)) continue;
        m_cell_clear(b.cell, mi_cell_clear);
        if (m_inv_changed && b.inv) m_inv_changed(b.inv, mi_inv_changed);
    }
    g_bpBatch.clear();
    BP_STATUS(TR(bp_st_removed), true);
}
static void BpDoBatchSetQty() {
    if (g_bpBatch.empty()) { BP_STATUS(TR(bp_st_no_slot), false); return; }
    for (const BpBatchItem& b : g_bpBatch) {
        if (!BpCellLive(b.cell)) continue;
        void* stack = m_get_stack ? m_get_stack(b.cell, mi_get_stack) : nullptr;
        if (!stack) continue;
        if (g_bpOpAmount <= 0) { if (m_cell_clear) m_cell_clear(b.cell, mi_cell_clear); }
        else                   BpStackSetAmount(stack, g_bpOpAmount);
        if (m_inv_changed && b.inv) m_inv_changed(b.inv, mi_inv_changed);
    }
    g_bpBatch.clear();
    BP_STATUS(TR(bp_st_qty_changed), true);
}
// Remplace le contenu de chaque case du lot par g_bpOpId. Le nouveau stack est
// cree AVANT de vider la case : id invalide -> la case reste intacte.
static void BpDoBatchReplace() {
    BpEnsureRefs();
    if (g_bpBatch.empty() || !g_bpRefs || !m_getstack_fac || !m_cell_clear || !m_cell_add) {
        g_bpBatch.clear(); BP_STATUS(TR(bp_st_replace_na), false); return;
    }
    if (!g_bpOpId[0]) { g_bpBatch.clear(); BP_STATUS(TR(bp_st_choose_replace), false); return; }
    void* s = (void*)Il2CppString::Create(g_bpOpId);
    if (!s) { g_bpBatch.clear(); BP_STATUS(TR(bp_st_alloc_fail), false); return; }
    int done = 0;
    for (const BpBatchItem& b : g_bpBatch) {
        if (!BpCellLive(b.cell)) continue;
        void* old = m_get_stack ? m_get_stack(b.cell, mi_get_stack) : nullptr;
        if (!old) continue;                                  // case videe entre-temps
        int amt = g_bpOpKeep ? BpStackAmount(old) : g_bpOpAmount;
        if (amt < 1) amt = 1;
        void* stack = m_getstack_fac(g_bpRefs, s, amt, mi_getstack_fac);
        if (!stack) continue;
        m_cell_clear(b.cell, mi_cell_clear);
        m_cell_add(b.cell, stack, mi_cell_add);
        if (m_inv_changed && b.inv) m_inv_changed(b.inv, mi_inv_changed);
        done++;
    }
    g_bpBatch.clear();
    if (done == 0) BP_STATUS(TR(bp_st_invalid_id), false);
    else           BP_STATUS(TR(bp_st_replaced), true);
}

// ── TICK game-thread ─────────────────────────────────────────────────
static void BackpackTick() {
    // Retenter la resolution si Client.dll n'etait pas pret au demarrage.
    if (!g_bpHooksOk && (++g_bpFrame % 120 == 0)) BackpackInstallHooks();
    if (!g_ibIdsBuilt) InboxBuildIds();             // liste d'ids partagee avec l'Inbox

    int op = g_bpOp;
    if (op != BP_NONE) {
        g_bpWorking = true;                         // AVANT de liberer la file : le rendu reste "occupe"
        g_bpOp = BP_NONE;
        switch (op) {
            case BP_ADD:           BpDoAdd();          break;
            case BP_ADD_MULTI:     BpDoAddMulti();     break;
            case BP_SETQTY:        BpDoSetQty();       break;
            case BP_REMOVE:        BpDoRemove();       break;
            case BP_REPLACE:       BpDoReplace();      break;
            case BP_BATCH_SETQTY:  BpDoBatchSetQty();  break;
            case BP_BATCH_REMOVE:  BpDoBatchRemove();  break;
            case BP_BATCH_REPLACE: BpDoBatchReplace(); break;
            default: break;
        }
        g_capDirty = true;                          // force un refresh apres l'op
    }

    // Rebuild snapshot : sur changement (hooks) ou ~4x/seconde pour les quantites.
    if (g_capDirty || (++g_bpFrame % 15 == 0)) { g_capDirty = false; BpBuildSnapshot(); }
    g_bpWorking = false;                            // snapshot a jour publie
}

// Wrapper externe (Hooks.h::new_camera). No-op tant que l'onglet pas ouvert.
void BackpackGameTick() {
    if (!g_bpInit) return;
    BackpackTick();
}

// ─────────────────────────────────────────────────────────────────────
//  Picker d'items (reutilise g_ibItemIds)
// ─────────────────────────────────────────────────────────────────────
static void BpFilterIds() {
    g_bpFiltered.clear();
    g_bpFiltered.reserve(g_ibItemIds.size());
    for (int i = 0; i < (int)g_ibItemIds.size(); i++) {
        // ID *ou* nom traduit (cf. Inbox) : NamePeek ne cree pas d'entree.
        if (IBContainsCI(g_ibItemIds[i], g_bpSearch) ||
            IBContainsCI(IcnItemNamePeek(g_ibItemIds[i]), g_bpSearch))
            g_bpFiltered.push_back(i);
    }
}
static void BpDrawPicker(const char* tag, char* outId, size_t outSz, float height, bool multi = false) {
    ImGui::PushID(tag);
    ZukeBR::Search("###search", g_bpSearch, sizeof(g_bpSearch), -1.0f);
    {
        // Re-filtre aussi quand de nouveaux noms sont resolus (asynchrone).
        static int s_bpNameVer = -1;
        if (strcmp(g_bpSearch, g_bpSearchPrev) != 0 || s_bpNameVer != IcnNameVersion()) {
            snprintf(g_bpSearchPrev, sizeof(g_bpSearchPrev), "%s", g_bpSearch);
            s_bpNameVer = IcnNameVersion();
            BpFilterIds();
        }
    }
    // Cocher d'un coup TOUT le resultat de la recherche courante.
    if (multi) {
        const int nFound = (int)g_bpFiltered.size();
        char cb[64]; snprintf(cb, sizeof(cb), ICON_FA_SQUARE_CHECK "  %s (%d)###bpckfound", TR(bp_check_found), nFound);
        if (ZukeBR::Btn(cb, ImVec2(0, 0), ZukeBR::BTN_SECONDARY, nFound > 0))
            for (int idx : g_bpFiltered) bpMultiToggle(g_ibItemIds[idx], true);
        ImGui::SameLine();
        if (ZukeBR::Btn(TR(bp_uncheck_all), ImVec2(0, 0), ZukeBR::BTN_SECONDARY, !g_bpMultiSel.empty())) bpMultiClear();
    }
    ZukeBR::BeginList("##list", ImVec2(0, height));
    {
        const float ih = 34.0f * g_MenuScale;
        ImGuiListClipper clip; clip.Begin((int)g_bpFiltered.size());
        while (clip.Step())
            for (int row = clip.DisplayStart; row < clip.DisplayEnd; row++) {
                const std::string& id = g_ibItemIds[g_bpFiltered[row]];
                ImGui::PushID(id.c_str());          // ID stable (liste filtrable)
                if (multi) {
                    bool sel = bpMultiHas(id);
                    if (ImGui::Checkbox("##m", &sel)) bpMultiToggle(id, sel);
                    ImGui::SameLine();
                }
                const bool picked = multi ? bpMultiHas(id) : (strcmp(id.c_str(), outId) == 0);
                if (IBItemRow(id, picked, ih, false)) {
                    snprintf(outId, outSz, "%s", id.c_str());
                    // L'utilisateur peut cocher une ligne ENTIERE et pas
                    // uniquement la petite case, comme dans l'Inbox.
                    if (multi) bpMultiToggle(id, !picked);
                }
                ImGui::PopID();
            }
    }
    ZukeBR::EndList();
    ImGui::PopID();
}

// ─────────────────────────────────────────────────────────────────────
//  UI (Game Manager -> "Mochila") — deux panneaux ZUKE BR (Brand/ZukeBRItems.h)
//    gauche : contenu des inventaires ouverts (recherche, filtre par
//             inventaire, tri, cases a cocher, Remplacer / Supprimer)
//    droite : fiche + actions, panneau Remplacer ou panneau Ajouter.
// ─────────────────────────────────────────────────────────────────────
static ZukeBR::ItemsPage  g_bpPage;
static int                g_bpRowsVer = 0;
static std::vector<void*> g_bpDelTargets;      // cases visees par le popup de suppression
static bool               g_bpWantConfirm = false;

// Une operation est en file OU en cours sur le thread du jeu.
static bool BpBusy() { return g_bpOp != BP_NONE || g_bpWorking.load(); }

// Snapshot -> lignes generiques. Groupe du filtre = index de l'inventaire ouvert.
static void BpBuildRows(std::vector<ZukeBR::ItemRow>& out) {
    out.clear();
    out.reserve(g_bpRows.size());
    for (const BpRow& r : g_bpRows) {
        ZukeBR::ItemRow v;
        v.key = r.cell; v.id = r.itemId; v.qty = r.amount;
        int g = 0;
        for (int i = 0; i < (int)g_bpInvs.size(); i++) if (g_bpInvs[i].inv == r.inv && g_bpInvs[i].inventoryIndex == r.inventoryIndex) { g = i; break; }
        v.group = g;
        char b[96]; snprintf(b, sizeof(b), "%s #%d", r.part.c_str(), r.cellIndex);
        v.sub = b;
        v.subCol = ZukeBR::ColMuted();
        v.sortKey = g * 100000.0 + r.cellIndex;
        out.push_back(v);
    }
}

// Cases visees -> lot (case + inventaire parent) pour le thread du jeu.
static void BpFillBatch(const std::vector<void*>& keys) {
    g_bpBatch.clear();
    for (void* k : keys)
        for (const BpRow& r : g_bpRows)
            if (r.cell == k) { g_bpBatch.push_back({ r.cell, r.inv }); break; }
}

// Panneau droit "Ajouter" : inventaire cible + picker (multi) + quantites.
static void BpDrawAddPanel(ZukeBR::ItemsPage& p, bool busy) {
    using namespace ZukeBR;
    const float s = S();
    if (IconBtn(ICON_FA_ARROW_LEFT "###bpaddback")) { p.panel = IP_PANEL_DETAIL; return; }
    ImGui::SameLine();
    PaneTitle(ICON_FA_PLUS, TR(bp_add_item), -1, 1.18f);

    if (g_bpAddInvSel < 0 || g_bpAddInvSel >= (int)g_bpInvs.size()) g_bpAddInvSel = 0;
    const bool hasInv = !g_bpInvs.empty();
    int freeSlots = 0, totSlots = 0;
    if (hasInv) {
        totSlots  = g_bpInvs[g_bpAddInvSel].total;
        freeSlots = ImMax(0, totSlots - g_bpInvs[g_bpAddInvSel].cells);
    }
    const int nSelAtStart = (int)g_bpMultiSel.size();

    // Contenu defilant ; le bouton d'ajout reste visible en bas.
    const float footH = ImGui::GetFrameHeight() + 6.0f * s + ImGui::GetStyle().ItemSpacing.y + 2.0f;
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::BeginChild("##bpaddscroll", ImVec2(0.0f, ImMax(ImGui::GetContentRegionAvail().y - footH, 120.0f * s)), false);
    ImGui::PopStyleColor();

    // Inventaire cible + cases libres.
    if (!hasInv) {
        Note(TR(bp_none_open));
    } else {
        char fs[32]; snprintf(fs, sizeof(fs), "%d / %d", freeSlots, totSlots);
        const float bw = ImGui::CalcTextSize(fs).x + 16.0f * s + ImGui::GetStyle().ItemSpacing.x;
        Label(TR(bp_to)); ImGui::SameLine();
        ImGui::SetNextItemWidth(ImMax(120.0f * s, ImGui::GetContentRegionAvail().x - bw));
        if (ImGui::BeginCombo("##bpaddinv", g_bpInvs[g_bpAddInvSel].name.c_str())) {
            for (int i = 0; i < (int)g_bpInvs.size(); i++) {
                const bool sel = (i == g_bpAddInvSel);
                char lbl[128]; snprintf(lbl, sizeof(lbl), "%s (%d/%d)##inv%d", g_bpInvs[i].name.c_str(), g_bpInvs[i].cells, g_bpInvs[i].total, i);
                if (ImGui::Selectable(lbl, sel)) g_bpAddInvSel = i;
                if (sel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        Badge(fs, freeSlots > 0);
    }
    BpDrawPicker("addpick", g_bpAddId, sizeof(g_bpAddId), 190.0f * s, true);
    ImGui::Spacing();
    if (nSelAtStart > 0 || !g_bpMultiSel.empty()) {
        SelectedQtyList("bpmulti", g_bpMultiSel, g_bpMultiSet, g_bpMultiQtyAll, sizeof(g_bpMultiQtyAll), 150.0f * s);
        if ((int)g_bpMultiSel.size() > freeSlots) {
            // Les cases disponibles seront remplies; les autres items
            // seront explicitement signales comme non ajoutes.
            ImGui::TextColored(ColWarn(), "%s (%d/%d)", TR(bp_no_slots), freeSlots, (int)g_bpMultiSel.size());
        }
    } else {
        Note(TR(bp_st_choose_item));
    }
    ImGui::Spacing();
    Note(TR(bp_disclaimer));
    ImGui::EndChild();

    // Actualise APRES SelectedQtyList : le bouton ne doit pas envoyer une
    // selection deja effacee au meme frame.
    const int nSel = (int)g_bpMultiSel.size();
    char ok[96];
    if (nSel > 0) snprintf(ok, sizeof(ok), ICON_FA_PLUS "  %s (%d)###bpaddok", TR(bp_add), nSel);
    else          snprintf(ok, sizeof(ok), ICON_FA_PLUS "  %s###bpaddok", TR(bp_add));
    // Une selection plus grande que la capacite ne bloque plus tout :
    // les cases libres sont remplies progressivement.
    const bool can = !busy && hasInv && freeSlots > 0 && nSel > 0;
    if (Btn(ok, ImVec2(-1.0f, 0.0f), BTN_PRIMARY, can)) {
        g_bpOpInv = g_bpInvs[g_bpAddInvSel].inv;
        g_bpOpInvIndex = g_bpInvs[g_bpAddInvSel].inventoryIndex;
        g_bpMultiJob.clear();
        g_bpMultiJob.swap(g_bpMultiSel);  // pas de copie de milliers d'IDs
        g_bpMultiSet.clear();
        g_bpMultiUsedCells.clear();
        g_bpMultiJobNext = 0;
        g_bpMultiPlaced = 0;
        g_bpMultiRejected = 0;
        g_bpOp = BP_ADD_MULTI;
        // Retour a la liste du sac ; le traitement continue dans le tick jeu.
        p.panel = IP_PANEL_DETAIL;
    }
}

// ---- Popup de confirmation delete (timer securite 5 s) ----
static void BpDrawConfirmPopup() {
    using namespace ZukeBR;
    const float sc = g_MenuScale;
    ImGui::SetNextWindowSize(ImVec2(430 * sc, 0), ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 16.0f * sc);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18 * sc, 16 * sc));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.06f, 0.022f, 0.035f, 0.99f));
    ImGui::PushStyleColor(ImGuiCol_Border,  ImVec4(0.95f, 0.25f, 0.28f, 0.80f));
    if (ImGui::BeginPopupModal("##bpDelConfirm", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize)) {
        const double remain = 5.0 - (ImGui::GetTime() - g_bpDelOpen);
        ImGui::TextColored(ColBad(), ICON_FA_TRIANGLE_EXCLAMATION "  %s", TR(bp_del_title));
        ImGui::Spacing();
        char dmsg[160]; snprintf(dmsg, sizeof(dmsg), TR(bp_del_msg), (int)g_bpDelTargets.size());
        ImGui::PushStyleColor(ImGuiCol_Text, ColText());
        ImGui::TextWrapped("%s", dmsg);
        ImGui::PopStyleColor();
        ImGui::Spacing();
        if (remain > 0.0) {
            char b[64]; snprintf(b, sizeof(b), TR(bp_del_wait), (int)remain + 1);
            char bid[80]; snprintf(bid, sizeof(bid), "%s###bpdelwait", b);
            Btn(bid, ImVec2(-1.0f, 44 * sc), BTN_DANGER, false);
        } else {
            char cl[96]; snprintf(cl, sizeof(cl), ICON_FA_TRASH_CAN "  %s###bpdelok", TR(bp_del_confirm));
            if (Btn(cl, ImVec2(-1.0f, 44 * sc), BTN_DANGER, !BpBusy() && !g_bpDelTargets.empty())) {
                BpFillBatch(g_bpDelTargets);
                for (void* k : g_bpDelTargets) IpSetChecked(g_bpPage, k, false);
                g_bpOp = BP_BATCH_REMOVE;
                g_bpDelTargets.clear();
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::Spacing();
        if (Btn(TR(bp_del_cancel), ImVec2(-1.0f, 38 * sc))) { g_bpDelTargets.clear(); ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);
}

void DrawBackpackManager() {
    using namespace ZukeBR;
    ImGui::PushID("ldoe_backpack");
    if (!g_bpInit) g_bpInit = true;                 // active le tick

    if (g_bpSnapReady) {
        std::lock_guard<std::mutex> lk(g_bpMtx);
        g_bpRows = g_bpRowsBack;
        g_bpInvs = g_bpInvsBack;
        g_bpSnapReady = false;
        g_bpRowsVer++;
    }
    if (g_ibIdsReady) { g_ibItemIds = std::move(g_ibItemIdsBack); g_ibIdsReady = false; BpFilterIds(); }
    if (g_bpFiltered.empty() && !g_ibItemIds.empty()) BpFilterIds();

    // A chaque nouveau resultat d'operation : toast ZUKE BR.
    static int s_bpStatusSeen = 0;
    if (g_bpStatusSeq != s_bpStatusSeen) {
        s_bpStatusSeen = g_bpStatusSeq;
        if (g_bpStatusId != nullptr) ShowToast(g_bpStatusId, g_bpStatusOk);
    }

    static std::vector<ItemRow> rows;
    BpBuildRows(rows);
    ItemsPage& p = g_bpPage;
    IpPurge(p, rows);
    const bool busy = BpBusy();

    // Filtre = un groupe par inventaire ouvert ("sac 12/20", "coffre 3/30"...).
    std::vector<std::string> fltS;
    std::vector<const char*> flt;
    fltS.reserve(g_bpInvs.size());
    for (const BpInvEntry& e : g_bpInvs) {
        char b[128]; snprintf(b, sizeof(b), "%s  %d/%d", e.name.c_str(), e.cells, e.total);
        fltS.push_back(b);
    }
    for (const std::string& f : fltS) flt.push_back(f.c_str());
    if (p.filter >= (int)flt.size()) p.filter = -1;

    const Split sp = SplitPanes();
    ListSpec ls;
    ls.icon = ICON_FA_SUITCASE;
    ls.title = TR(it_inv_items);
    ls.canRemoveAll = false;
    ls.filterNames = flt.empty() ? nullptr : flt.data();
    ls.filterCount = (int)flt.size();
    ls.pageSortName = TR(it_sort_slot);
    ls.emptyNote = g_bpInvs.empty() ? TR(bp_none_open) : TR(bp_empty);
    const ListActions la = DrawItemList(p, rows, g_bpRowsVer, ls, sp.leftW, sp.leftH, busy);
    if (sp.wide) ImGui::SameLine();

    BeginCard("##bp_right", ImVec2(sp.rightW, sp.rightH));
    if (p.panel == IP_PANEL_ADD) {
        BpDrawAddPanel(p, busy);
    } else if (p.panel == IP_PANEL_REPLACE) {
        const ReplaceActions ra = DrawReplacePanel(p, rows, BpDrawPicker, busy);
        if (ra.cancel) p.panel = IP_PANEL_DETAIL;
        if (ra.confirm) {
            BpFillBatch(IpTargets(p));
            snprintf(g_bpOpId, sizeof(g_bpOpId), "%s", p.repId);
            g_bpOpAmount = BpClampAtoi(p.repQty, 1, ITEM_QTY_MAX);
            g_bpOpKeep   = p.repKeep;
            g_bpOp       = BP_BATCH_REPLACE;
            IpClearChecked(p);
            p.panel = IP_PANEL_DETAIL;
        }
    } else {
        const DetailActions da = DrawItemDetail(p, rows, ICON_FA_SUITCASE, 1, busy, TR(bp_disclaimer));
        if (da.add) p.panel = IP_PANEL_ADD;
        if (da.setQty) {
            BpFillBatch(IpTargets(p));
            g_bpOpAmount = BpClampAtoi(p.qty, 1, ITEM_QTY_MAX);
            g_bpOp = BP_BATCH_SETQTY;
        }
        if (da.del) { g_bpDelTargets = IpTargets(p); g_bpWantConfirm = true; }
    }
    EndCard();

    if (la.refresh) g_capDirty = true;
    if (la.add) p.panel = IP_PANEL_ADD;
    if (la.replace) { p.panel = IP_PANEL_REPLACE; p.repPick = (p.repId[0] == '\0'); }
    if (la.del) { g_bpDelTargets = IpTargets(p); g_bpWantConfirm = true; }
    // Popup ouvert ICI (meme pile d'ID que BeginPopupModal), pas dans un panneau.
    if (g_bpWantConfirm) { g_bpWantConfirm = false; g_bpDelOpen = ImGui::GetTime(); ImGui::OpenPopup("##bpDelConfirm"); }
    BpDrawConfirmPopup();
    ImGui::PopID();
}
