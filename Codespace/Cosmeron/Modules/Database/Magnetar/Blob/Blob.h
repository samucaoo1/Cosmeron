#pragma once

#include "../Pager/Pager.h"

/* ========================================================================== */
/* Package Declaration: Database_MagnetarBlob                                 */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Database,
    PACKAGE(MagnetarBlob,
        FUNCTION_INLINE(MODULE_TYPE(Database, MagnetarBlobRef), Empty, (void), {
          MODULE_TYPE(Database, MagnetarBlobRef) ref;
          ref.pageId = 0U;
          ref.length = 0U;
          ref.crc32c = 0U;
          return ref;
        }),

        FUNCTION_INLINE(MODULE_TYPE(Database, MagnetarTextRef), EmptyText,
                        (void), {
          MODULE_TYPE(Database, MagnetarTextRef) ref;
          ref.pageId = 0U;
          ref.length = 0U;
          ref.crc32c = 0U;
          return ref;
        }),

        PREDICATE_INLINE(IsEmpty,
                         (MODULE_TYPE(Database, MagnetarBlobRef) ref), {
          return ref.pageId == 0U && ref.length == 0U;
        }),

        PREDICATE_INLINE(IsEmptyText,
                         (MODULE_TYPE(Database, MagnetarTextRef) ref), {
          return ref.pageId == 0U && ref.length == 0U;
        }),

        OPERATION(Write,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   const void *data, size_t length,
                   MODULE_TYPE(Database, MagnetarBlobRef) *outRef)),
        OPERATION(Read,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   MODULE_TYPE(Database, MagnetarBlobRef) ref,
                   void *outBuffer, size_t capacity, size_t *outLength)),
        OPERATION(Free,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   MODULE_TYPE(Database, MagnetarBlobRef) ref)),
        OPERATION(WriteText,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   const char *utf8,
                   MODULE_TYPE(Database, MagnetarTextRef) *outRef)),
        OPERATION(ReadText,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   MODULE_TYPE(Database, MagnetarTextRef) ref,
                   char *outBuffer, size_t capacity, size_t *outLength)),
        OPERATION(FreeText,
                  (MODULE_TYPE(Database, MagnetarPager) *pager,
                   MODULE_TYPE(Database, MagnetarTextRef) ref))
    )
));

#include "Impl/Blob.impl"

/* EOF */
