#include <android/log.h>

#if defined(INVIDOPRJ)
#define  LOG_TAG    "InvidoIta"
#elif defined(TRESSETTEPRJ)
#define  LOG_TAG    "TressetteIta"
#else
#define  LOG_TAG    "SoltarioIta"
#endif

void TraceInServiceINFO(char* myBuff) {
    __android_log_print(ANDROID_LOG_INFO, LOG_TAG, "%s", myBuff);
}

void TraceInServiceDEBUG(char* myBuff) {
    __android_log_print(ANDROID_LOG_DEBUG, LOG_TAG, "%s", myBuff);
}
