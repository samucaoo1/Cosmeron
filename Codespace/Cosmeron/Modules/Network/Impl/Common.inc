#pragma once

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Detect/Detect.h"

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifndef COSMERON_NETWORK_HAS_NATIVE_SOCKETS
#define COSMERON_NETWORK_HAS_NATIVE_SOCKETS (OS_POSIX || OS_WINDOWS)
#endif

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(NETWORK_DISABLE_FUNCTION_TABLE) &&                                 \
    !defined(COSMERON_DISABLE_FT_Network)
#define COSMERON_DISABLE_FT_Network 1
#endif

#if defined(NETWORK_ADDRESS_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Network_Address)
#define COSMERON_DISABLE_FT_Network_Address 1
#endif
#if defined(NETWORK_RESOLVE_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Network_Resolve)
#define COSMERON_DISABLE_FT_Network_Resolve 1
#endif
#if defined(NETWORK_SOCKET_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_Network_Socket)
#define COSMERON_DISABLE_FT_Network_Socket 1
#endif
#if defined(NETWORK_CONNECTION_DISABLE_FUNCTION_TABLE) &&                      \
    !defined(COSMERON_DISABLE_FT_Network_Connection)
#define COSMERON_DISABLE_FT_Network_Connection 1
#endif
#if defined(NETWORK_LISTENER_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Network_Listener)
#define COSMERON_DISABLE_FT_Network_Listener 1
#endif
#if defined(NETWORK_DATAGRAM_DISABLE_FUNCTION_TABLE) &&                        \
    !defined(COSMERON_DISABLE_FT_Network_Datagram)
#define COSMERON_DISABLE_FT_Network_Datagram 1
#endif
#if defined(NETWORK_POLLER_DISABLE_FUNCTION_TABLE) &&                          \
    !defined(COSMERON_DISABLE_FT_Network_Poller)
#define COSMERON_DISABLE_FT_Network_Poller 1
#endif
#if defined(NETWORK_POLL_EVENT_DISABLE_FUNCTION_TABLE) &&                      \
    !defined(COSMERON_DISABLE_FT_Network_PollEvent)
#define COSMERON_DISABLE_FT_Network_PollEvent 1
#endif

/* EOF */
