LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE            := libdobby
LOCAL_SRC_FILES         := dobby/libraries/$(TARGET_ARCH_ABI)/libdobby.a
LOCAL_EXPORT_C_INCLUDES := $(LOCAL_PATH)/dobby/
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := DMZCore
LOCAL_SRC_FILES := DMZCore.cpp DMZCoreAssets.S
LOCAL_C_INCLUDES := $(LOCAL_PATH)
LOCAL_CPPFLAGS := -std=c++17 -O0 -g0 -fvisibility=hidden
LOCAL_CFLAGS := -fvisibility=hidden -DDMZ_LOGO_PNG_PATH=\"$(LOCAL_PATH)/Brand/dmz_core_logo.png\"
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)

# Nom de la lib = la marque : ndk-build produit libZukeBr.so (charge par
# System.loadLibrary("ZukeBr") dans MainActivity.java).
LOCAL_MODULE    := ZukeBr

LOCAL_CFLAGS := -w -s -Wno-error=format-security -fvisibility=hidden -fpermissive -fexceptions
# BUILD LENT (AIDE) : chaque oxorany("...") (~600 dans main.cpp) collait sur place
# une enorme fonction de dechiffrement pleine de faux branchements (~150 blocs,
# ~500 instanciations de templates) -> 600 copies a optimiser = la majeure partie
# du temps de compilation. Ce flag garde le CHIFFREMENT des chaines (rien en clair
# dans le .so, cle differente par appel) et ne retire que ce labyrinthe anti-
# decompilation autour de la boucle de dechiffrement.
LOCAL_CFLAGS += -DOXORANY_DISABLE_OBFUSCATION
# Generateur de cle d'oxorany : 8 tours au lieu de 128 (jusqu'a ~150 000
# instanciations de templates en moins ; cles toujours differentes par appel).
LOCAL_CFLAGS += -DOXORANY_ROUNDS=8
# Skin ZUKE BR : logo + fond embarques dans le .so via .incbin (Brand/ZukeBRAssets.S).
# Pas de tableau d'octets C++ (7 Mo de texte dans main.cpp = OOM du build sur AIDE).
LOCAL_CFLAGS += -DZUKE_LOGO_PNG_PATH=\"$(LOCAL_PATH)/Brand/zuke_br_logo.png\"
LOCAL_CFLAGS += -DZUKE_BG_PNG_PATH=\"$(LOCAL_PATH)/Brand/zuke_br_menu_bg.png\"
LOCAL_CPPFLAGS := -w -s -Wno-error=format-security -fvisibility=hidden -Werror -std=c++17
LOCAL_CPPFLAGS += -Wno-error=c++11-narrowing -fpermissive -Wall -fexceptions
# OOM au build (clang "Killed") : main.cpp = 1 seul enorme TU. On baisse l'optim a -O1
# (bien moins gourmand en RAM que le -O2 de APP_OPTIM:=release) + pas d'infos debug.
# Place en DERNIER -> ecrase le -O2 herite. Si ca OOM encore, passer a -O0/-Os.
LOCAL_CFLAGS   += -O1 -g0
LOCAL_CPPFLAGS += -O1 -g0
LOCAL_LDFLAGS += -Wl,--gc-sections,--strip-all,-llog
LOCAL_LDLIBS := -llog -landroid -lEGL -lGLESv2
LOCAL_ARM_MODE := arm

LOCAL_STATIC_LIBRARIES := libdobby
LOCAL_SHARED_LIBRARIES := DMZCore

LOCAL_C_INCLUDES += $(LOCAL_PATH)
LOCAL_C_INCLUDES += $(LOCAL_PATH)/ImGui
LOCAL_C_INCLUDES += $(LOCAL_PATH)/ImGui/backends

LOCAL_C_INCLUDES += $(LOCAL_PATH)

# EmbeddedData.cpp : polices + icones pets (~1,7 Mo de tableaux) compiles A PART.
# main.cpp ne les re-analyse plus a chaque build -> build AIDE plus rapide.
LOCAL_SRC_FILES := main.cpp \
    EmbeddedData.cpp \
    Brand/ZukeBRAssets.S \
    oxorany/Oxorany.cpp \
	Substrate/hde64.c \
	Substrate/SubstrateDebug.cpp \
	Substrate/SubstrateHook.cpp \
	Substrate/SubstratePosixMemory.cpp \
	Substrate/SymbolFinder.cpp \
    KittyMemory/KittyMemory.cpp \
	KittyMemory/MemoryPatch.cpp \
    KittyMemory/MemoryBackup.cpp \
    KittyMemory/KittyUtils.cpp \
    And64InlineHook/And64InlineHook.cpp \
    Includes/MonoString.cpp \
    AutoUpdate/Il2Cpp.cpp \
    AutoUpdate/Il2CppLiveness.cpp \
    AutoUpdate/Tools.cpp \
    Includes/stb_image.cpp \
    xdl/xdl.c \
    xdl/xdl_iterate.c \
    xdl/xdl_linker.c \
    xdl/xdl_lzma.c \
    xdl/xdl_util.c \
    ImGui/imgui.cpp \
    ImGui/imgui_draw.cpp \
    ImGui/imgui_widgets.cpp \
    ImGui/imgui_tables.cpp \
    ImGui/backends/imgui_impl_opengl3.cpp \
    ImGui/backends/imgui_impl_android.cpp

include $(BUILD_SHARED_LIBRARY)
