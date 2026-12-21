#include "Il2CppLiveness.h"
#include <android/log.h>
#include <dlfcn.h>

// ─────────────────────────────────────────────────────────────────────
//  ANTI-FUITE : journalisation neutralisee.
//  Ces logs dumpaient dans logcat CHAQUE namespace, classe, methode et
//  son ADRESSE resolue — lisible par toute app disposant de READ_LOGS
//  ou via adb, et suffisant pour reconstruire la carte du menu.
//  La macro ci-dessous n'evalue PAS ses arguments : les chaines de
//  format ne sont donc plus emises dans .rodata (verifie sur le .so).
//  (Aucun argument n'avait d'effet de bord : neutralisation sure.)
// ─────────────────────────────────────────────────────────────────────
#undef  __android_log_print
#define __android_log_print(...) ((void)0)

#define g_LogTagLv "AnekoCheat"

// ---------------------------------------------------------------------
// Ponteiros de função resolvidos via dlsym em libil2cpp.so. Mesma ideia
// do Il2CppAttach() do seu Il2Cpp.cpp, só que aqui não precisamos do
// xdl (dlopen com RTLD_NOLOAD já basta, pois o il2cpp.so já está
// carregado no processo nesse ponto do jogo).
// ---------------------------------------------------------------------
namespace {
    typedef void (*il2cpp_register_object_callback)(void **arr, int size, void *userdata);
    typedef void *(*il2cpp_liveness_reallocate_callback)(void *ptr, size_t size, void *userdata);

    void *(*_il2cpp_free)(void *) = nullptr;
    void *(*_il2cpp_alloc)(size_t) = nullptr;
    void *(*_il2cpp_stop_gc_world)() = nullptr;
    void *(*_il2cpp_unity_liveness_allocate_struct)(
        void *, int,
        il2cpp_register_object_callback,
        void *,
        il2cpp_liveness_reallocate_callback) = nullptr;
    void (*_il2cpp_unity_liveness_calculation_from_statics)(void *) = nullptr;
    void (*_il2cpp_unity_liveness_finalize)(void *) = nullptr;
    void (*_il2cpp_unity_liveness_free_struct)(void *) = nullptr;
    void (*_il2cpp_start_gc_world)() = nullptr;

    // Reaproveita o Il2CppGetMethodOffset(...) já existente no seu
    // Il2Cpp.cpp, mas precisamos do MethodInfo* (não do function pointer
    // cru). Por isso resolvemos a method list de novo aqui, igual ao seu
    // Il2CppGetMethodOffset faz internamente — só que sem desreferenciar
    // o ponteiro no final.
    void *(*il2cpp_class_get_method_from_name)(void *klass, const char *name, int argsCount) = nullptr;

    bool s_initialized = false;

    void EnsureInit() {
        if (s_initialized) {
            __android_log_print(ANDROID_LOG_DEBUG, g_LogTagLv, "[DIAG] EnsureInit: já inicializado, pulando");
            return;
        }
        __android_log_print(ANDROID_LOG_DEBUG, g_LogTagLv, "[DIAG] EnsureInit: inicializando pela primeira vez");
        void *h = dlopen("libil2cpp.so", RTLD_NOLOAD | RTLD_LAZY);
        if (!h) h = dlopen("libil2cpp.so", RTLD_LAZY);
        if (!h) {
            __android_log_print(ANDROID_LOG_ERROR, g_LogTagLv, "Il2CppLiveness: failed to open libil2cpp.so");
            return;
        }

        _il2cpp_free = (void *(*)(void *)) dlsym(h, "il2cpp_free");
        _il2cpp_alloc = (void *(*)(size_t)) dlsym(h, "il2cpp_alloc");
        _il2cpp_stop_gc_world = (void *(*)()) dlsym(h, "il2cpp_stop_gc_world");
        _il2cpp_unity_liveness_allocate_struct =
            (void *(*)(void *, int, il2cpp_register_object_callback, void *,
                       il2cpp_liveness_reallocate_callback))
                dlsym(h, "il2cpp_unity_liveness_allocate_struct");
        _il2cpp_unity_liveness_calculation_from_statics =
            (void (*)(void *)) dlsym(h, "il2cpp_unity_liveness_calculation_from_statics");
        _il2cpp_unity_liveness_finalize =
            (void (*)(void *)) dlsym(h, "il2cpp_unity_liveness_finalize");
        _il2cpp_unity_liveness_free_struct =
            (void (*)(void *)) dlsym(h, "il2cpp_unity_liveness_free_struct");
        _il2cpp_start_gc_world = (void (*)()) dlsym(h, "il2cpp_start_gc_world");
        il2cpp_class_get_method_from_name =
            (void *(*)(void *, const char *, int)) dlsym(h, "il2cpp_class_get_method_from_name");

        dlclose(h);

        if (!_il2cpp_stop_gc_world || !_il2cpp_unity_liveness_allocate_struct) {
            __android_log_print(ANDROID_LOG_ERROR, g_LogTagLv,
                                 "Il2CppLiveness: liveness symbols not found (versão do il2cpp pode não exportar isso)");
        }

        s_initialized = true;
    }
}

std::vector<void*> Il2CppFindObjects(const char *image, const char *namespaze, const char *clazz) {
    EnsureInit();

    std::vector<void*> objects;

    __android_log_print(ANDROID_LOG_DEBUG, g_LogTagLv, "[DIAG] Il2CppFindObjects START: %s | %s | %s", image, namespaze, clazz);

    void *klass = Il2CppGetClassType(image, namespaze, clazz);
    __android_log_print(ANDROID_LOG_DEBUG, g_LogTagLv, "[DIAG]   klass=%p stop_gc=%p alloc_struct=%p", klass, (void*)_il2cpp_stop_gc_world, (void*)_il2cpp_unity_liveness_allocate_struct);

    if (!klass || !_il2cpp_stop_gc_world || !_il2cpp_unity_liveness_allocate_struct) {
        __android_log_print(ANDROID_LOG_ERROR, g_LogTagLv, "[DIAG] Il2CppFindObjects ABORT (klass ou símbolos nulos) para %s::%s", namespaze, clazz);
        return objects;
    }

    auto callback = [](void **arr, int size, void *userdata) {
        auto *out = reinterpret_cast<std::vector<void*> *>(userdata);
        out->insert(out->end(), arr, arr + size);
    };

    auto realloc_cb = [](void *ptr, size_t size, void *) -> void * {
        if (ptr != nullptr && size == 0) {
            if (_il2cpp_free) _il2cpp_free(ptr);
            return nullptr;
        }
        return _il2cpp_alloc ? _il2cpp_alloc(size) : nullptr;
    };

    __android_log_print(ANDROID_LOG_DEBUG, g_LogTagLv, "[DIAG]   chamando il2cpp_stop_gc_world()...");
    _il2cpp_stop_gc_world();
    __android_log_print(ANDROID_LOG_DEBUG, g_LogTagLv, "[DIAG]   chamando il2cpp_unity_liveness_allocate_struct()...");
    void *state = _il2cpp_unity_liveness_allocate_struct(
        klass, 0, callback, &objects, realloc_cb);
    __android_log_print(ANDROID_LOG_DEBUG, g_LogTagLv, "[DIAG]   state=%p", state);
    if (state) {
        if (_il2cpp_unity_liveness_calculation_from_statics) {
            __android_log_print(ANDROID_LOG_DEBUG, g_LogTagLv, "[DIAG]   chamando calculation_from_statics()...");
            _il2cpp_unity_liveness_calculation_from_statics(state);
        }
        if (_il2cpp_unity_liveness_finalize) {
            __android_log_print(ANDROID_LOG_DEBUG, g_LogTagLv, "[DIAG]   chamando finalize()...");
            _il2cpp_unity_liveness_finalize(state);
        }
    }
    if (_il2cpp_start_gc_world) {
        __android_log_print(ANDROID_LOG_DEBUG, g_LogTagLv, "[DIAG]   chamando il2cpp_start_gc_world()...");
        _il2cpp_start_gc_world();
    }
    if (state && _il2cpp_unity_liveness_free_struct)
        _il2cpp_unity_liveness_free_struct(state);

    __android_log_print(ANDROID_LOG_DEBUG, g_LogTagLv, "[DIAG] Il2CppFindObjects END: %s::%s -> %d objetos", namespaze, clazz, (int)objects.size());

    return objects;
}

void *Il2CppGetMethod(const char *image, const char *namespaze, const char *clazz, const char *name, int argsCount) {
    EnsureInit();

    void *klass = Il2CppGetClassType(image, namespaze, clazz);
    if (!klass) {
        __android_log_print(ANDROID_LOG_ERROR, g_LogTagLv, "Il2CppGetMethod: classe %s::%s não encontrada!", namespaze, clazz);
        return nullptr;
    }
    if (!il2cpp_class_get_method_from_name) {
        __android_log_print(ANDROID_LOG_ERROR, g_LogTagLv, "Il2CppGetMethod: símbolo il2cpp_class_get_method_from_name não resolvido!");
        return nullptr;
    }

    // Aqui retornamos o MethodInfo* diretamente (sem desreferenciar),
    // diferente do Il2CppGetMethodOffset do seu Il2Cpp.cpp que dereferencia
    // pra pegar o function pointer cru.
    void *method = il2cpp_class_get_method_from_name(klass, name, argsCount);
    if (!method) {
        __android_log_print(ANDROID_LOG_ERROR, g_LogTagLv, "Il2CppGetMethod: método %s não encontrado em %s!", name, clazz);
        return nullptr;
    }
    return method;
}
