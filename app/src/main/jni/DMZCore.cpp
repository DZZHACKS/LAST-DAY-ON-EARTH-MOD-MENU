#include <cstddef>
#include <cstdint>
#include "DMZCoreAPI.h"

// Bytes live in DMZCoreAssets.S, in this shared library rather than ZukeBr.
extern "C" {
extern const unsigned char dmz_core_logo_start[];
extern const unsigned char dmz_core_logo_end[];

__attribute__((visibility("default"))) unsigned int dmz_core_api_version(void) {
    return 1u;
}

__attribute__((visibility("default"))) const unsigned char* dmz_core_logo_png(size_t* n) {
    const uintptr_t first = reinterpret_cast<uintptr_t>(dmz_core_logo_start);
    const uintptr_t last = reinterpret_cast<uintptr_t>(dmz_core_logo_end);
    if (n) *n = last > first ? static_cast<size_t>(last - first) : 0;
    return dmz_core_logo_start;
}

__attribute__((visibility("default"))) const char* dmz_core_social_url(unsigned int i) {
    // Keep the official links already configured in the ZUKE BR source.
    static const char* const links[] = {
        "https://www.youtube.com/@DZZHACKS",
        "https://t.me/+GwbK_XrDlxtkODE8",
        "https://discord.com/invite/Hz6CVwNRSe"
    };
    return i < 3 ? links[i] : "";
}

__attribute__((visibility("default"))) const char* dmz_core_creator_title(void) {
    return "DZ - CREATEUR OFFICIEL";
}
}
