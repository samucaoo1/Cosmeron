#include "../../Cosmeron/Modules/Parsing/Parsing.h"

#include <stdio.h>
#include <string.h>

int main(void) {
  const char *source = "{\"service\":\"cosmeron\",\"width\":1280,\"tls\":true}";
  MODULE_TYPE(Parsing, JSONDocument) document = {0};
  MODULE_TYPE(Parsing, Diagnostic) diagnostic = {0};
  const MODULE_TYPE(Parsing, JSONValue) *value = NULL;
  uint64_t width = 0U;
  char output[256];
  size_t outputSize = 0U;
  OPSTATUS status;

  status = MODULE_CALL(Parsing, JSON, Parse,
                       (source, strlen(source), &document, &diagnostic));
  if (status != STATUS_CONST(SUCCESS)) {
    fprintf(stderr, "Invalid document (%s) at %zu:%zu\n",
            MODULE_CALL(Parsing, Diagnostic, CodeName, (diagnostic.code)),
            diagnostic.line, diagnostic.column);
    return 1;
  }

  status = MODULE_CALL(Parsing, JSON, Get, (document.root, "width", &value));
  if (status == STATUS_CONST(SUCCESS)) {
    status = MODULE_CALL(Parsing, JSON, U64, (value, &width));
    if (status == STATUS_CONST(SUCCESS)) {
      printf("Width: %llu\n", (unsigned long long)width);
    }
  }

  status = MODULE_CALL(Parsing, JSON, Set,
                       (document.root, "env", "\"prod\"", 6U, &diagnostic));
  if (status == STATUS_CONST(SUCCESS)) {
    status = MODULE_CALL(Parsing, JSON, Write,
                         (&document, output, sizeof(output), &outputSize));
    if (status == STATUS_CONST(SUCCESS)) {
      printf("Serialized (%zu bytes): %s\n", outputSize, output);
    }
  }

  MODULE_CALL(Parsing, JSON, Free, (&document));
  return status == STATUS_CONST(SUCCESS) ? 0 : 1;
}
