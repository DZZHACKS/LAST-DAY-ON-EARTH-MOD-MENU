# Une SEULE ABI : ton APK LDOE est 64-bit ("64B") -> arm64-v8a suffit. Compiler les 2
# ABI en parallele lancait 2 clang sur main.cpp en meme temps -> OOM ("Killed"). Avec une
# seule ABI la RAM de pic est divisee par 2. (Re-ajouter "armeabi-v7a" seulement si tu
# vises un LDOE 32-bit ET que le build ne OOM pas.)
APP_ABI := arm64-v8a
APP_PLATFORM := android-21
APP_STL := c++_static
APP_OPTIM := release
APP_THIN_ARCHIVE := true
APP_PIE         := true

