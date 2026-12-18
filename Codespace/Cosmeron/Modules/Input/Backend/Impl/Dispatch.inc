#pragma once

/* ========================================================================== */
/* Backend Platform Dispatch (Zero SDL, Pure Detect.h)                        */
/* ========================================================================== */

#if defined(INPUT_NO_NATIVE)
#include "Experimental/Stub.inc"
#elif OS_EMSCRIPTEN
#include "Web/Emscripten.inc"
#elif OS_WASI
#include "Web/WASI.inc"
#elif OS_WINDOWS
#include "Windows/Win32.inc"
#elif OS_IOS
#include "Apple/IOS.inc"
#elif OS_MAC
#include "Apple/MacOS.inc"
#elif OS_ANDROID
#include "Mobile/Android.inc"
#elif OS_OHOS
#include "Mobile/OpenHarmony.inc"
#elif OS_LINUX || OS_FREEBSD
#include "Linux/Evdev.inc"
#elif OS_BSD
#include "BSD/UsbHid.inc"
#elif OS_REDOX
#include "Experimental/Redox.inc"
#else
#include "Experimental/Stub.inc"
#endif

/* EOF */
