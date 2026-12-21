//
//  Logger.h
//
//  Created by MJ (Ruit) on 1/1/19.
//

#ifndef Logger_h
#define Logger_h

#include <jni.h>
#include <android/log.h>

enum LogType {
    oDEBUG = 3,
    oERROR = 6,
    oINFO  = 4,
    oWARN  = 5
};

#define TAG OBFUSCATE("Mod_Menu")

#define LOGD(...) ((void)0)   // ANTI-FUITE : journalisation desactivee
#define LOGE(...) ((void)0)   // ANTI-FUITE : journalisation desactivee
#define LOGI(...) ((void)0)   // ANTI-FUITE : journalisation desactivee
#define LOGW(...) ((void)0)   // ANTI-FUITE : journalisation desactivee

#endif /* Logger_h */
