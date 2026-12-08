#include "../../Cosmeron/Modules/CLI/CLI.h"

#include <stdio.h>
#include <string.h>

int main(void) {
  static const MODULE_TYPE(CLI, Option) options[] = {
      {.shortName = 'h',
       .longName = "help",
       .kind = MODULE_CONST(CLI, OptionKind, FLAG),
       .help = "Show help"},
      {.shortName = 'j',
       .longName = "jobs",
       .kind = MODULE_CONST(CLI, OptionKind, VALUE),
       .valueName = "count",
       .help = "Worker count"},
  };
  static const MODULE_TYPE(CLI, Command) command = {
      .name = "options",
      .description = "CLI example",
      .options = options,
      .optionCount = sizeof(options) / sizeof(options[0]),
  };
  char *sampleArgv[] = {"options", "--help", "--jobs=4"};
  int sampleArgc = (int)(sizeof(sampleArgv) / sizeof(sampleArgv[0]));
  MODULE_TYPE(CLI, Match) matches[4];
  MODULE_TYPE(CLI, Diagnostic) diagnostic = {0};
  size_t count = 0U;
  size_t index;
  OPSTATUS status = MODULE_CALL(CLI, Command, Parse,
                                (&command, sampleArgc, sampleArgv, matches, 4U,
                                 &count, &diagnostic));
  if (status != STATUS_CONST(SUCCESS)) {
    fprintf(stderr, "Invalid argument (%s) at index %zu\n",
            MODULE_CALL(CLI, Diagnostic, CodeName, (diagnostic.code)),
            diagnostic.argumentIndex);
    return 1;
  }
  for (index = 0U; index < count; ++index) {
    if (matches[index].option == &options[0]) {
      char help[1024];
      size_t size = 0U;
      status = MODULE_CALL(CLI, Help, Write,
                           (&command, help, sizeof(help), &size));
      if (status != STATUS_CONST(SUCCESS)) {
        return 1;
      }
      fwrite(help, 1U, size, stdout);
    } else if (matches[index].option == &options[1]) {
      uint64_t jobs = 0U;
      status = MODULE_CALL(
          Parsing, Slice, U64,
          (MODULE_CALL(Parsing, Slice, Create,
                       (matches[index].value, strlen(matches[index].value))),
           &jobs));
      if (status != STATUS_CONST(SUCCESS)) {
        return 1;
      }
      printf("Jobs: %llu\n", (unsigned long long)jobs);
    }
  }
  return 0;
}
