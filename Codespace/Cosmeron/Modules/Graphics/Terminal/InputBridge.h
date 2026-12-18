#pragma once

#include "Terminal.h"
#include "../../Input/Event/Event.h"

/* ========================================================================== */
/* Opt-In Bridge: Graphics_Terminal -> Input_EventQueue                       */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Graphics,
    PACKAGE(TerminalInputBridge,
        FUNCTION(MODULE_ENUM(Input, Key), MapKey, (uint32_t terminalKey)),
        FUNCTION(uint32_t, MapModifiers, (uint8_t terminalModifiers)),
        OPERATION(ForwardEvent,
                  (const MODULE_TYPE(Graphics, TerminalEvent) *termEvent,
                   MODULE_TYPE(Input, EventQueue) *outQueue)),
        OPERATION(DrainToQueue,
                  (MODULE_TYPE(Graphics, Terminal) *terminal,
                   MODULE_TYPE(Input, EventQueue) *outQueue,
                   size_t *outForwarded))
    )
));

#include "Impl/InputBridge.impl"

/* EOF */
