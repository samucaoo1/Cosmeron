#pragma once

#include "../Address/Address.h"
#include "../Error/Error.h"
#include "../Impl/Runtime.inc"
#include "../../Container/Iterator/Stream.def"
#include "../../Container/Iterator/Contiguous.def"
#include "../../Container/Array/Vector.def"

#if OS_WINDOWS
#include <winsock2.h>
#include <ws2tcpip.h>
#elif OS_POSIX
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#endif

/* ========================================================================== */
/* Vector Instantiation for Network_TAddress                                  */
/* ========================================================================== */

TEMPLATE_INSTANTIATE(Iterator, Stream, NetworkAddress,
                     MODULE_TYPE(Network, Address));
TEMPLATE_INSTANTIATE(Iterator, Contiguous, NetworkAddress,
                     MODULE_TYPE(Network, Address));
TEMPLATE_INSTANTIATE(Array, Vector, NetworkAddress,
                     MODULE_TYPE(Network, Address));

/* ========================================================================== */
/* Package Declaration: Network_Resolve                                       */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Network,
    PACKAGE(Resolve,
        OPERATION(Address,
                  (MODULE_TYPED(Array, Vector, NetworkAddress) *outAddresses,
                   const char *host,
                   MODULE_ENUM(Network, Error) *outError))
    )
));

#include "Impl/Resolve.impl"

/* EOF */
