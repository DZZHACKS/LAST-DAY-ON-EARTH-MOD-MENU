


// ===============================================
// 🔹 Abrir URL no navegador usando Unity Application.OpenURL()
// ===============================================

typedef void (*tApplicationOpenURL)(Il2CppString*);
tApplicationOpenURL ApplicationOpenURL = nullptr;

void OpenURL(const char* url) {
    if (!ApplicationOpenURL) {
        ApplicationOpenURL = (tApplicationOpenURL)
            Il2CppGetMethodOffset("UnityEngine.CoreModule.dll", "UnityEngine", "Application", "OpenURL", 1);
        if (!ApplicationOpenURL) return;
    }

    Il2CppString* str = Il2CppString::Create(url);
    if (!str) return;

    ApplicationOpenURL(str);
}

