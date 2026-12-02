#pragma once

#include "../Module/Delegate/Delegate.h"
#include "../Module/Module.h"
#include "../Preprocessor/Operations.h"
#include "../Types/Traits.h"
#include "Exception.h"

#include <stdbool.h>
#include <stddef.h>

/* ========================================================================== */
/* 1. Defer Configuration & Entry Kind Tables                                 */
/* ========================================================================== */

#define CONDITION_DEFER_CONFIG_COL_NAME(NAME, VALUE) NAME
#define CONDITION_DEFER_CONFIG_COL_VALUE(NAME, VALUE) VALUE
#define CONDITION_DEFER_CONFIG_GET(FIELD, ROW)                                 \
  PP_OP_CAT2(CONDITION_DEFER_CONFIG_COL_, FIELD) ROW

#define CONDITION_DEFER_CONFIG_TABLE(X)                                        \
  X((MAX_ENTRIES, 16U))                                                        \
  X((INVALID_TOKEN, 16U))

#define CONDITION_DEFER_ENTRY_KIND_COL_NAME(NAME) NAME
#define CONDITION_DEFER_ENTRY_KIND_GET(FIELD, ROW)                             \
  PP_OP_CAT2(CONDITION_DEFER_ENTRY_KIND_COL_, FIELD) ROW

#define CONDITION_DEFER_ENTRY_KIND_TABLE(X)                                    \
  X((NONE))                                                                    \
  X((ACTION))                                                                  \
  X((TRAITS))

/* ========================================================================== */
/* 2. Declarative Module: Condition (Defer, Defer_Action, Defer_Body, Package)*/
/* ========================================================================== */

#if defined(CONDITION_DISABLE_FUNCTION_TABLE) &&                               \
    !defined(COSMERON_DISABLE_FT_Condition)
#define COSMERON_DISABLE_FT_Condition 1
#endif
#if defined(CONDITION_DEFER_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Condition_Defer)
#define COSMERON_DISABLE_FT_Condition_Defer 1
#endif

COSMERON_PROTECTED(MODULE(
    DOMAIN(Core), Condition,
    ENUM_EX(DeferConfig, CONDITION_DEFER_CONFIG_TABLE, QUALIFIED),
    ENUM_EX(DeferEntryKind, CONDITION_DEFER_ENTRY_KIND_TABLE, QUALIFIED_NAME),

    DELEGATE(PROCEDURE(Defer_Action, ())),

    ISTRUCT(DeferEntry,
            FIELDS(MODULE_ENUM(Condition, DeferEntryKind) kind;
                   union {
                     MODULE_DELEGATE(Condition, Defer_Action) action;
                     struct {
                       const MODULE_TYPE(Type, Traits) *traits;
                       void *instance;
                     } traitsEntry;
                   } payload;
                   bool active;)),

    STRUCT(Defer,
           FIELDS(MODULE_ITYPE(Condition, DeferEntry)
                      entries[CNS(Condition, DeferConfig, MAX_ENTRIES)];
                  size_t count;
                  struct MODULE_TYPE(Condition, Defer) *previous;
                  bool linked;)),

    DELEGATE(OPERATION(Defer_Body, (MODULE_TYPE(Condition, Defer) *defer))),

    INTERNAL_EX(
        Defer,
        PROCEDURE_INLINE(
            ExecuteEntry, (MODULE_ITYPE(Condition, DeferEntry) *entry), {
              if (entry == NULL || !entry->active) {
                return;
              }
              entry->active = false;
              if (entry->kind == CNS(Condition, DeferEntryKind, ACTION)) {
                if (DELEGATE_IS_VALID(entry->payload.action)) {
                  DELEGATE_CALL(entry->payload.action);
                }
              } else if (entry->kind == CNS(Condition, DeferEntryKind, TRAITS)) {
                if (entry->payload.traitsEntry.traits != NULL &&
                    entry->payload.traitsEntry.instance != NULL) {
                  MODULE_FUNC(Type, Traits, Dispose)(
                      entry->payload.traitsEntry.traits,
                      entry->payload.traitsEntry.instance);
                }
              }
            }),

        PROCEDURE_INLINE(
            Unlink, (MODULE_TYPE(Condition, Defer) *defer), {
              if (defer == NULL) {
                return;
              }
              MODULE_TYPE(Condition, Defer) *prev = NULL;
              MODULE_TYPE(Condition, Defer) *curr =
                  (MODULE_TYPE(Condition, Defer) *)MODULE_IFUNC(
                      Condition, Exception_DeferWatermark);
              while (curr != NULL) {
                if (curr == defer) {
                  if (prev == NULL) {
                    MODULE_IFUNC(Condition, Exception_DeferWatermark) =
                        curr->previous;
                  } else {
                    prev->previous = curr->previous;
                  }
                  curr->previous = NULL;
                  curr->linked = false;
                  return;
                }
                prev = curr;
                curr = curr->previous;
              }
            }),

        PROCEDURE_INLINE(
            UnwindTo, (void *watermark), {
              MODULE_TYPE(Condition, Defer) *target =
                  (MODULE_TYPE(Condition, Defer) *)watermark;
              while (MODULE_IFUNC(Condition, Exception_DeferWatermark) != NULL &&
                     MODULE_IFUNC(Condition, Exception_DeferWatermark) != target) {
                MODULE_TYPE(Condition, Defer) *current =
                    (MODULE_TYPE(Condition, Defer) *)MODULE_IFUNC(
                        Condition, Exception_DeferWatermark);
                MODULE_IFUNC(Condition, Exception_DeferWatermark) =
                    current->previous;
                current->linked = false;
                while (current->count > 0U) {
                  current->count--;
                  MODULE_IFUNC(Condition, Defer, ExecuteEntry)(
                      &current->entries[current->count]);
                }
              }
            })),

    PACKAGE(
        Defer,
        PROCEDURE_INLINE(
            Begin, (MODULE_TYPE(Condition, Defer) *defer), {
              if (defer == NULL) {
                return;
              }
              MODULE_IFUNC(Condition, Defer, Unlink)(defer);
              defer->count = 0U;
              defer->previous = (MODULE_TYPE(Condition, Defer) *)MODULE_IFUNC(
                  Condition, Exception_DeferWatermark);
              defer->linked = true;
              MODULE_IFUNC(Condition, Exception_DeferWatermark) = defer;
              MODULE_IFUNC(Condition, Exception_DeferUnwind) =
                  MODULE_IFUNC(Condition, Defer, UnwindTo);
            }),

        FUNCTION_INLINE(
            size_t, Push,
            (MODULE_TYPE(Condition, Defer) *defer,
             MODULE_DELEGATE(Condition, Defer_Action) action), {
              if (defer == NULL || !DELEGATE_IS_VALID(action) ||
                  defer->count >= CNS(Condition, DeferConfig, MAX_ENTRIES)) {
                return CNS(Condition, DeferConfig, INVALID_TOKEN);
              }
              size_t token = defer->count;
              MODULE_ITYPE(Condition, DeferEntry) *entry =
                  &defer->entries[token];
              entry->kind = CNS(Condition, DeferEntryKind, ACTION);
              entry->payload.action = action;
              entry->active = true;
              defer->count++;
              return token;
            }),

        FUNCTION_INLINE(
            size_t, PushTraits,
            (MODULE_TYPE(Condition, Defer) *defer,
             const MODULE_TYPE(Type, Traits) *traits, void *instance), {
              if (defer == NULL || traits == NULL || instance == NULL ||
                  defer->count >= CNS(Condition, DeferConfig, MAX_ENTRIES)) {
                return CNS(Condition, DeferConfig, INVALID_TOKEN);
              }
              size_t token = defer->count;
              MODULE_ITYPE(Condition, DeferEntry) *entry =
                  &defer->entries[token];
              entry->kind = CNS(Condition, DeferEntryKind, TRAITS);
              entry->payload.traitsEntry.traits = traits;
              entry->payload.traitsEntry.instance = instance;
              entry->active = true;
              defer->count++;
              return token;
            }),

        PROCEDURE_INLINE(
            Cancel, (MODULE_TYPE(Condition, Defer) *defer, size_t token), {
              if (defer != NULL && token < defer->count) {
                defer->entries[token].active = false;
              }
            }),

        PROCEDURE_INLINE(
            CancelAll, (MODULE_TYPE(Condition, Defer) *defer), {
              if (defer == NULL) {
                return;
              }
              for (size_t i = 0U; i < defer->count; ++i) {
                defer->entries[i].active = false;
              }
            }),

        PREDICATE_INLINE(
            IsActive, (const MODULE_TYPE(Condition, Defer) *defer, size_t token), {
              return defer != NULL && token < defer->count &&
                     defer->entries[token].active;
            }),

        FUNCTION_INLINE(
            size_t, Count, (const MODULE_TYPE(Condition, Defer) *defer), {
              return defer ? defer->count : 0U;
            }),

        PROCEDURE_INLINE(
            End, (MODULE_TYPE(Condition, Defer) *defer), {
              if (defer == NULL) {
                return;
              }
              if (defer->linked) {
                MODULE_IFUNC(Condition, Defer, Unlink)(defer);
              }
              while (defer->count > 0U) {
                defer->count--;
                MODULE_IFUNC(Condition, Defer, ExecuteEntry)(
                    &defer->entries[defer->count]);
              }
            }),

        OPERATION_INLINE(
            Scope, (MODULE_DELEGATE(Condition, Defer_Body) body), {
              if (!DELEGATE_IS_VALID(body)) {
                return STATUS_CONST(INVALID_ARGUMENT);
              }
              MODULE_TYPE(Condition, Defer) defer = {0};
              MODULE_FUNC(Condition, Defer, Begin)(&defer);
              OPSTATUS status = DELEGATE_CALL(body, &defer);
              MODULE_FUNC(Condition, Defer, End)(&defer);
              return status;
            }))));

/* EOF */
