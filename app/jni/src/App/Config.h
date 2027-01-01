#ifndef CONFIG_H
#define CONFIG_H

#include <stdarg.h>

#include <cstdio>
#include <string>
#include <vector>

#define VERSION_SOLITAIRE "Ver 3.0.14 20261130-00"
#define VERSION_INVIDO "Ver 2.3.14 20261231-00"
#define VERSION_TRESSETTE "Ver 3.0.0 20270101-00"
#define VERSION_SOLITAIRE_HOME "030008"
#define VERSION_INVIDO_HOME "010011"
#define VERSION_TRESSETTE_HOME "030000"

#if defined(INVIDOPRJ)
#define VERSION VERSION_INVIDO
#define VERSION_HOME VERSION_INVIDO_HOME
#elif defined(TRESSETTEPRJ)
#define VERSION VERSION_TRESSETTE
#define VERSION_HOME VERSION_TRESSETTE_HOME
#else
#define VERSION VERSION_SOLITAIRE
#define VERSION_HOME VERSION_SOLITAIRE_HOME
#endif

#define PACKAGE_URL "https://invido.it"
#define AUTHOR "igorRun for Invido"

// Platform detection
#if defined(__ANDROID__) || defined(ANDROID)
#define PLATFORM_ANDROID 1
#elif defined(__EMSCRIPTEN__)
#define PLATFORM_EMS 1
#elif defined(_WIN32) || defined(_WIN64)
#define PLATFORM_WINDOWS 1
#elif defined(__linux__)
#define PLATFORM_LINUX 1
#elif defined(__APPLE__)
#define PLATFORM_APPLE 1
#endif

#if PLATFORM_EMS
#define HASWINICON 0
#define HASQUITMENU 0
#define HASHELPMENU 0
#define HASTOUCH \
    0  // Remember that Emscripten run also on android with touch screen, but
       // also mouse event are raised. Touch will be an event repetition.
#define HASGOTLINK 1
#endif

#ifndef HASWINICON
#ifdef PLATFORM_ANDROID
#define HASWINICON 0  // SDL_SetWindowIcon is not supported on Android
#else
#define HASWINICON 1
#endif
#endif

#ifndef HASQUITMENU
#ifdef PLATFORM_ANDROID
#define HASQUITMENU 0  // Android usually uses system back button
#else
#define HASQUITMENU 1  // Enable on other platforms
#endif
#endif

#ifndef HASFULLSCREEN
#ifdef PLATFORM_ANDROID
#define HASFULLSCREEN 1  // Android is usually fullscreen by default
#else
#define HASFULLSCREEN 0
#endif
#endif

#ifndef HASFULLSCREENBUTTON
#ifdef PLATFORM_ANDROID
#define HASFULLSCREENBUTTON 0  // Not needed: the app fills the screen
#else
#define HASFULLSCREENBUTTON 1
#endif
#endif

#ifndef HASTOUCH
#ifdef PLATFORM_ANDROID
#define HASTOUCH 1  // Android is touch
#else
#define HASTOUCH 0
#endif
#endif

#ifndef HASMOUSE
#ifdef PLATFORM_ANDROID
#define HASMOUSE 0  // Android no mouse support
#else
#define HASMOUSE 1
#endif
#endif

#ifndef HASGOTLINK
#ifdef PLATFORM_ANDROID
#define HASGOTLINK 0  // Opening the url is not supported on Android
#else
#define HASGOTLINK 1
#endif
#endif

#ifndef TRACE
#ifdef TRACEINDEBUGGER
inline void TRACE(const char* fmt, ...) {
    char myBuff[512];
    va_list args;
    va_start(args, fmt);
    int result = vsprintf(myBuff, fmt, args);
    ::OutputDebugString(myBuff);
}
inline void TRACE_DEBUG(const char* fmt, ...) {}
#else
#ifdef TRACEINSERVICE
extern void TraceInServiceINFO(char* myBuff);
extern void TraceInServiceDEBUG(char* myBuff);
inline void TRACE(const char* fmt, ...) {
    char myBuff[1024];
    va_list args;
    va_start(args, fmt);
    vsprintf(myBuff, fmt, args);
    TraceInServiceINFO(myBuff);
}
#ifdef _DEBUG
inline void TRACE_DEBUG(const char* fmt, ...) {
    char myBuff[1024];
    va_list args;
    va_start(args, fmt);
    vsprintf(myBuff, fmt, args);
    TraceInServiceDEBUG(myBuff);
}
#else
inline void TRACE_DEBUG(const char* fmt, ...) {}
#endif
#else
#ifdef TRACEINSTD
#include <stdio.h>
inline void TRACE(const char* fmt, ...) {
    char myBuff[1024];
    va_list args;
    va_start(args, fmt);
    vsprintf(myBuff, fmt, args);
    sprintf(stdout, myBuff);
}
#else
inline void TRACE(const char* fmt, ...) {}
#endif
inline void TRACE_DEBUG(const char* fmt, ...) {}
#endif
#endif
#endif

#ifndef BYTE
typedef unsigned char BYTE;
#endif

#ifndef STRING
typedef std::string STRING;
#endif

#ifndef LPCSTR
typedef const char *LPCSTR, *PCSTR;
#endif

#ifndef VCT_STRING
typedef std::vector<std::string> VCT_STRING;
#endif

#if USE_EMPTY_DATA_PREFIX
#define DATA_PREFIX
#endif

enum eSUIT { BASTONI = 0, COPPE = 1, DENARI = 2, SPADE = 3 };

#endif  // CONFIG_H