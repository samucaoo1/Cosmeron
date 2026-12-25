#pragma once

#include "../Mount/Mount.h"
#include "../../File/File.h"

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), VFS,
    OBJECT(DiskMount,
        FIELDS(
            char root[MODULE_CONST(VFS, Internal, MAX_PATH_BYTES)];
            bool valid;
        ),
        OPERATION(Create, (const char *rootPath)),
        PROCEDURE(Destroy, ()),
        FUNCTION(MODULE_TYPE(VFS, MountBackend), Backend, ())
    )
));

#include "Impl/Disk.impl"

/* EOF */
