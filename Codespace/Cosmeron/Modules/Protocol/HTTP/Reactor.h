#pragma once

#include "Server.h"
#include "../../Reactor/Integration/Integration.h"

/* ========================================================================== */
/* Struct & Package Declaration: HttpReactorBinding & HttpReactor             */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Protocol,
    STRUCT(HttpReactorBinding,
        FIELDS(
            uint64_t token;
            MODULE_TYPE(Protocol, HttpServer) *server;
            TDELEGATE(ProtocolHttpHandlerFn) handler;
            bool attached;
        )
    ),

    PACKAGE(HttpReactor,
        OPERATION(AttachServer,
                  (MODULE_TYPE(Reactor, Loop) *loop,
                   MODULE_TYPE(Protocol, HttpServer) *server,
                   TDELEGATE(ProtocolHttpHandlerFn) handler,
                   MODULE_TYPE(Protocol, HttpReactorBinding) *outBinding)),
        OPERATION(DetachServer,
                  (MODULE_TYPE(Reactor, Loop) *loop,
                   MODULE_TYPE(Protocol, HttpReactorBinding) *binding))
    )
));

#include "Impl/Reactor.impl"

/* EOF */
