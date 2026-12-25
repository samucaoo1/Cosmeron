#pragma once

#include "../Loop/Loop.h"
#include "../../File/Watch/Watch.h"
#include "../../Network/Connection/Connection.h"
#include "../../Network/Datagram/Datagram.h"
#include "../../Network/Listener/Listener.h"
#include "../../System/Signal/Signal.h"

/* ========================================================================== */
/* Integration Delegates                                                      */
/* ========================================================================== */

COSMERON_PROTECTED(DELEGATE_PROCEDURE(
    ReactorFileWatchFn, (const MODULE_TYPE(File, WatchEvent) *event)));

COSMERON_PROTECTED(DELEGATE_PROCEDURE(
    ReactorSignalFn, (MODULE_ENUM(System, SignalKind) signal)));

/* ========================================================================== */
/* Binding Structs & Integration Package                                      */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Reactor,
    STRUCT(FileWatchBinding,
        FIELDS(
            uint64_t token;
            MODULE_TYPE(File, Watcher) *watcher;
            TDELEGATE(ReactorFileWatchFn) callback;
            bool attached;
        )
    ),

    STRUCT(SignalBinding,
        FIELDS(
            uint64_t token;
            TDELEGATE(ReactorSignalFn) callback;
            bool attached;
        )
    ),

    PACKAGE(Integration,
        OPERATION(AddConnection,
                  (MODULE_TYPE(Reactor, Loop) *loop,
                   MODULE_TYPE(Network, Connection) *connection,
                   uint32_t interests, TDELEGATE(ReactorIOFn) callback,
                   uint64_t *outToken)),
        OPERATION(AddListener,
                  (MODULE_TYPE(Reactor, Loop) *loop,
                   MODULE_TYPE(Network, Listener) *listener,
                   TDELEGATE(ReactorIOFn) callback, uint64_t *outToken)),
        OPERATION(AddDatagram,
                  (MODULE_TYPE(Reactor, Loop) *loop,
                   MODULE_TYPE(Network, Datagram) *datagram,
                   uint32_t interests, TDELEGATE(ReactorIOFn) callback,
                   uint64_t *outToken)),
        OPERATION(AttachFileWatcher,
                  (MODULE_TYPE(Reactor, Loop) *loop,
                   MODULE_TYPE(File, Watcher) *watcher,
                   TDELEGATE(ReactorFileWatchFn) callback,
                   MODULE_TYPE(Reactor, FileWatchBinding) *outBinding)),
        OPERATION(DetachFileWatcher,
                  (MODULE_TYPE(Reactor, Loop) *loop,
                   MODULE_TYPE(Reactor, FileWatchBinding) *binding)),
        OPERATION(AttachSignals,
                  (MODULE_TYPE(Reactor, Loop) *loop,
                   TDELEGATE(ReactorSignalFn) callback,
                   MODULE_TYPE(Reactor, SignalBinding) *outBinding)),
        OPERATION(DetachSignals,
                  (MODULE_TYPE(Reactor, Loop) *loop,
                   MODULE_TYPE(Reactor, SignalBinding) *binding))
    )
));

#include "Impl/Integration.impl"

/* EOF */
