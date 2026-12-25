#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* Pure POD Struct & Package Declaration: System_TSystemInfo & System_Info    */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), System,
    STRUCT(SystemInfo,
        FIELDS(
            uint32_t cpuCount;
            size_t pageSize;
            uint64_t totalMemoryBytes;
            uint64_t availableMemoryBytes;
            uint64_t processId;
            uint64_t parentProcessId;
        )
    ),

    PACKAGE(Info,
        FUNCTION(uint32_t, CpuCount, (void)),
        FUNCTION(size_t, PageSize, (void)),
        OPERATION(PhysicalMemory,
                  (uint64_t *outTotalBytes, uint64_t *outAvailableBytes)),
        OPERATION(Hostname,
                  (char *output, size_t capacity, size_t *outRequired)),
        OPERATION(UserName,
                  (char *output, size_t capacity, size_t *outRequired)),
        FUNCTION(uint64_t, ProcessId, (void)),
        FUNCTION(uint64_t, ParentProcessId, (void)),
        FUNCTION(const char *, OsName, (void)),
        FUNCTION(const char *, ArchName, (void)),
        OPERATION(Snapshot, (MODULE_TYPE(System, SystemInfo) *outInfo))
    )
));

#include "Impl/Info.impl"

/* EOF */
