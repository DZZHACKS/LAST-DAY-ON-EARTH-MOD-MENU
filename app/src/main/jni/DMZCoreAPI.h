#pragma once
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
// Stable native interface (version 1). Returned data is owned by DMZCore.
unsigned int dmz_core_api_version(void);
const unsigned char* dmz_core_logo_png(size_t* byte_count);
const char* dmz_core_social_url(unsigned int index); // 0 YouTube, 1 Telegram, 2 Discord
const char* dmz_core_creator_title(void);
#ifdef __cplusplus
}
#endif
