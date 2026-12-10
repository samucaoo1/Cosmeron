#pragma once

#include "../Connection/Connection.h"
#include "../Datagram/Datagram.h"
#include "../Listener/Listener.h"
#include "../../Container/Iterator/Stream.def"
#include "../../Container/Iterator/Contiguous.def"
#include "../../Container/Array/Vector.def"
#include "../../Chrono/Math/Math.h"
#include "../../../Core/Memory/Alloc.h"

/* ========================================================================== */
/* Poll X-Macro Tables (Row-Tuple Pattern)                                    */
/* ========================================================================== */

#define NETWORK_POLL_EVENT_FLAG_COL_NAME(NAME, VALUE) NAME
#define NETWORK_POLL_EVENT_FLAG_COL_VALUE(NAME, VALUE) VALUE
#define NETWORK_POLL_EVENT_FLAG_GET(FIELD, ROW)                                \
  PP_OP_CAT2(NETWORK_POLL_EVENT_FLAG_COL_, FIELD) ROW

#define NETWORK_POLL_EVENT_FLAG_TABLE(X)                                       \
  X((NONE, 0U))                                                                \
  X((READ, 1U << 0))                                                           \
  X((WRITE, 1U << 1))                                                          \
  X((ACCEPT, 1U << 2))                                                         \
  X((CLOSE, 1U << 3))                                                          \
  X((ERROR, 1U << 4))

#define NETWORK_POLL_SOURCE_TYPE_COL_NAME(NAME, VALUE) NAME
#define NETWORK_POLL_SOURCE_TYPE_COL_VALUE(NAME, VALUE) VALUE
#define NETWORK_POLL_SOURCE_TYPE_GET(FIELD, ROW)                               \
  PP_OP_CAT2(NETWORK_POLL_SOURCE_TYPE_COL_, FIELD) ROW

#define NETWORK_POLL_SOURCE_TYPE_TABLE(X)                                      \
  X((CONNECTION, 0))                                                           \
  X((LISTENER, 1))                                                             \
  X((DATAGRAM, 2))

/* ========================================================================== */
/* Poll Enums & POD Structs                                                   */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Network,
    ENUM_EX(PollEventFlag, NETWORK_POLL_EVENT_FLAG_TABLE, QUALIFIED),
    ENUM_EX(PollSourceType, NETWORK_POLL_SOURCE_TYPE_TABLE, QUALIFIED),

    STRUCT(PollRegistration,
        FIELDS(
            uint64_t handle;
            MODULE_ENUM(Network, PollSourceType) sourceType;
            uint32_t interests;
            void *object;
            void *userdata;
            MODULE_ITYPE(Network, SocketHandle) nativePrimary;
            MODULE_ITYPE(Network, SocketHandle) nativeSecondary;
            uint32_t registeredInterests;
        )
    ),

    STRUCT(PollEvent,
        FIELDS(
            uint64_t handle;
            MODULE_ENUM(Network, PollSourceType) sourceType;
            uint32_t flags;
            void *object;
            void *userdata;
        )
    )
));

/* ========================================================================== */
/* Vector Instantiations for PollRegistration & PollEvent                     */
/* ========================================================================== */

TEMPLATE_INSTANTIATE(Iterator, Stream, NetworkPollRegistration,
                     MODULE_TYPE(Network, PollRegistration));
TEMPLATE_INSTANTIATE(Iterator, Contiguous, NetworkPollRegistration,
                     MODULE_TYPE(Network, PollRegistration));
TEMPLATE_INSTANTIATE(Array, Vector, NetworkPollRegistration,
                     MODULE_TYPE(Network, PollRegistration));

TEMPLATE_INSTANTIATE(Iterator, Stream, NetworkPollEvent,
                     MODULE_TYPE(Network, PollEvent));
TEMPLATE_INSTANTIATE(Iterator, Contiguous, NetworkPollEvent,
                     MODULE_TYPE(Network, PollEvent));
TEMPLATE_INSTANTIATE(Array, Vector, NetworkPollEvent,
                     MODULE_TYPE(Network, PollEvent));

/* ========================================================================== */
/* PollEvent Package & Poller Object Declaration                              */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Network,
    PACKAGE(PollEvent,
        PREDICATE_INLINE(Has,
                         (const MODULE_TYPE(Network, PollEvent) *event,
                          uint32_t flags), {
          return event != NULL && (event->flags & flags) == flags;
        }),

        OPERATION_INLINE(UserData,
                         (const MODULE_TYPE(Network, PollEvent) *event,
                          void **outUserdata), {
          if (event == NULL || outUserdata == NULL) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          *outUserdata = event->userdata;
          return STATUS_CONST(SUCCESS);
        }),

        OPERATION_INLINE(Connection,
                         (const MODULE_TYPE(Network, PollEvent) *event,
                          MODULE_TYPE(Network, Connection) **outConnection), {
          if (event == NULL || outConnection == NULL) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          if (event->sourceType !=
              MODULE_CONST(Network, PollSourceType, CONNECTION)) {
            return STATUS_CONST(NOT_FOUND);
          }
          *outConnection = (MODULE_TYPE(Network, Connection) *)event->object;
          return STATUS_CONST(SUCCESS);
        }),

        OPERATION_INLINE(Listener,
                         (const MODULE_TYPE(Network, PollEvent) *event,
                          MODULE_TYPE(Network, Listener) **outListener), {
          if (event == NULL || outListener == NULL) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          if (event->sourceType !=
              MODULE_CONST(Network, PollSourceType, LISTENER)) {
            return STATUS_CONST(NOT_FOUND);
          }
          *outListener = (MODULE_TYPE(Network, Listener) *)event->object;
          return STATUS_CONST(SUCCESS);
        }),

        OPERATION_INLINE(Datagram,
                         (const MODULE_TYPE(Network, PollEvent) *event,
                          MODULE_TYPE(Network, Datagram) **outDatagram), {
          if (event == NULL || outDatagram == NULL) {
            return STATUS_CONST(INVALID_ARGUMENT);
          }
          if (event->sourceType !=
              MODULE_CONST(Network, PollSourceType, DATAGRAM)) {
            return STATUS_CONST(NOT_FOUND);
          }
          *outDatagram = (MODULE_TYPE(Network, Datagram) *)event->object;
          return STATUS_CONST(SUCCESS);
        })
    ),

    OBJECT(Poller,
        FIELDS(
            MODULE_TYPED(Array, Vector, NetworkPollRegistration) registrations;
            uint64_t nextHandle;
            int nativeHandle;
            void *scratchEntries;
            size_t *scratchRegIndices;
            bool *scratchDetectClose;
            uint32_t *scratchFlags;
            size_t scratchCapacity;
            size_t scratchFlagsCapacity;
        ),

        OPERATION(Create, ()),
        PROCEDURE(Destroy, ()),
        OPERATION(AddConnection,
                  (MODULE_TYPE(Network, Connection) *connection,
                   uint32_t interests, void *userdata, uint64_t *outHandle,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(AddListener,
                  (MODULE_TYPE(Network, Listener) *listener,
                   uint32_t interests, void *userdata, uint64_t *outHandle,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(AddDatagram,
                  (MODULE_TYPE(Network, Datagram) *datagram,
                   uint32_t interests, void *userdata, uint64_t *outHandle,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Remove,
                  (uint64_t handle, MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Watch,
                  (uint64_t handle, uint32_t interests,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(Wait,
                  (MODULE_TYPED(Array, Vector, NetworkPollEvent) *outEvents,
                   MODULE_ENUM(Network, Error) *outError)),
        OPERATION(WaitFor,
                  (MODULE_TYPED(Array, Vector, NetworkPollEvent) *outEvents,
                   MODULE_TYPE(Chrono, Span) timeout,
                   MODULE_ENUM(Network, Error) *outError))
    )
));

#include "Impl/Common.impl"

#if !COSMERON_NETWORK_HAS_NATIVE_SOCKETS
#include "Impl/Stub.impl"
#elif OS_WINDOWS
#include "Impl/Windows.impl"
#elif OS_LINUX && !defined(COSMERON_NETWORK_FORCE_POSIX_POLL)
#include "Impl/Epoll.impl"
#elif (OS_MAC || OS_BSD) && !defined(COSMERON_NETWORK_FORCE_POSIX_POLL)
#include "Impl/Kqueue.impl"
#else
#include "Impl/POSIX.impl"
#endif

/* EOF */
