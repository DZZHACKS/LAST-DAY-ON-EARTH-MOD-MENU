#include <vector>
#include <algorithm>
#include <mutex>

// ============ DEFINIÇÕES E GLOBAIS ============

void* questParaCompletar = nullptr;
std::vector<void*> questPool;
static bool onlyShowActive = true;

int (*old_QuestModel_get_State)(void* instance);
void (*QuestModel_ForceComplete)(void* instance);
void* (*QuestModel_get_Description)(void* instance);
bool (*QuestModel_get_IsCompleted)(void* instance);
Il2CppString* (*QuestDescription_get_QuestId)(void* instance);
Il2CppString* (*QuestDescription_get_QuestName)(void* instance);





std::string GetQuestName(void* questInstance) {
    if (!questInstance) return "N/A";

    if (QuestModel_get_Description && QuestDescription_get_QuestName) {
        void* desc = QuestModel_get_Description(questInstance);
        if (desc) {
            Il2CppString* nameStr = QuestDescription_get_QuestName(desc);
            if (nameStr) return nameStr->CString();
        }
    }

    // Se falhar em pegar o nome, tenta pegar o ID técnico (Offset 0x10)
    Il2CppString* qId = *(Il2CppString**)((uintptr_t)questInstance + 0x10);
    if (qId) return qId->CString();

    return "Unknown Quest";
}


// ============ HOOKS DE CAPTURA E EXECUÇÃO ============

int hook_QuestModel_get_State(void* instance) {
    if (instance != nullptr) {
        if (poolMtx.try_lock()) {
            if (std::find(questPool.begin(), questPool.end(), instance) == questPool.end()) {
                if (questPool.size() < 200) questPool.push_back(instance);
            }
            poolMtx.unlock();
        }
    }
    return old_QuestModel_get_State(instance);
}










// ============ AUTO UPDATE (HACK THREAD) ============

void InitQuestModelAutoUpdate() {
    // DLL do Jogo
    const char* logDll = oxorany("Client.dll");

    // Hook no State para capturar instâncias
    void* stateAddr = Il2CppGetMethodOffset(logDll, "Assets.Core.Models.QuestsNew", "QuestModel", "get_State", 0);
    if (stateAddr) DobbyHook(stateAddr, (void*)hook_QuestModel_get_State, (void**)&old_QuestModel_get_State);

    // Mapeamento de Métodos
    QuestModel_ForceComplete = (void (*)(void*))Il2CppGetMethodOffset(logDll, "Assets.Core.Models.QuestsNew", "QuestModel", "ForceComplete", 0);
    QuestModel_get_Description = (void* (*)(void*))Il2CppGetMethodOffset(logDll, "Assets.Core.Models.QuestsNew", "QuestModel", "get_Description", 0);
    QuestModel_get_IsCompleted = (bool (*)(void*))Il2CppGetMethodOffset(logDll, "Assets.Core.Models.QuestsNew", "QuestModel", "get_IsCompleted", 0);

    QuestDescription_get_QuestId = (Il2CppString* (*)(void*))Il2CppGetMethodOffset(logDll, "Assets.Core.Models.QuestsNew", "QuestDescription", "get_QuestId", 0);
    QuestDescription_get_QuestName = (Il2CppString* (*)(void*))Il2CppGetMethodOffset(logDll, "Assets.Core.Models.QuestsNew", "QuestDescription", "get_QuestName", 0);
}



// ==================== UI IMGUI ========================
