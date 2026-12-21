


struct MapLocation {
    void* instance;
    std::string id;
};
std::vector<MapLocation> locationPool;
std::mutex locMtx;
float scanTimer = 0;
int scanCooldown = 0;

void* volatile pendingLocation = nullptr; // Ponteiro atômico (sem trava)
std::vector<void*> locationPoolRaw; // Lista de ponteiros brutos


void (*GlobalMapModel_ReloadLocation)(void* instance, void* player, Il2CppString* locationId, void* initNode, bool forceGenerate) = nullptr;

void (*GlobalMapModel_MarkChanged)(void* instance) = nullptr;

Il2CppString* idParaWipe = nullptr;

// Variável para disparar o reset
Il2CppString* idParaReload = nullptr;

// Gatilho para o Reset
Il2CppString* locIdParaResetar = nullptr;


// Ponteiro para o original
bool (*old_LocationModel_get_IsSerializable)(void* instance);
bool hook_LocationModel_get_IsSerializable(void* instance) {
    if (instance != nullptr) {
        if (locMtx.try_lock()) {
            // Se o ponteiro não estiver na lista, adiciona
            if (std::find(locationPoolRaw.begin(), locationPoolRaw.end(), instance) == locationPoolRaw.end()) {
                if (locationPoolRaw.size() < 100) {
                    locationPoolRaw.push_back(instance);
                }
            }
            locMtx.unlock();
        }
    }
    return old_LocationModel_get_IsSerializable(instance);
}

std::mutex poolMtx;

// Assinatura: public bool CheckTrigger(string trigger)
bool (*old_LocationModel_CheckTrigger)(void* instance, Il2CppString* trigger);

bool hook_LocationModel_CheckTrigger(void* instance, Il2CppString* trigger) {
    if (instance != nullptr) {
        // Apenas sinaliza que encontramos uma instância.
        // Não fazemos busca no vector aqui para não travar o jogo!
        pendingLocation = instance;
    }
    return old_LocationModel_CheckTrigger(instance, trigger);
}



void InitLocationAutoUpdate() {
    const char* logDll = "Client.dll";
    const char* logNamespace = "Assets.Core.Models.Users";
    const char* logClass = "LocationModel";

    // Hook no CheckTrigger (O que você viu no Trace)
    void* checkTriggerAddr = Il2CppGetMethodOffset(logDll, logNamespace, logClass, "CheckTrigger", 1);
    if (checkTriggerAddr) {
        DobbyHook(checkTriggerAddr, (void*)hook_LocationModel_CheckTrigger, (void**)&old_LocationModel_CheckTrigger);
    }


    // ReloadLocation(IEntity player, string id, IDictionary node, bool force)
    GlobalMapModel_ReloadLocation = (void (*)(void*, void*, Il2CppString*, void*, bool))
            Il2CppGetMethodOffset("Client.dll", "Assets.Core.Game.GlobalMap.Models", "GlobalMapModel", "ReloadLocation", 4);

// MarkChanged() - Sempre bom ter para destravar a UI
    GlobalMapModel_MarkChanged = (void (*)(void*))
            Il2CppGetMethodOffset("Client.dll", "Assets.Core.Game.GlobalMap.Models", "GlobalMapModel", "MarkChanged", 0);

}