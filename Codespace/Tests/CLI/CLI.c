#include "../../Cosmeron/Modules/CLI/CLI.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void TestArguments(void) {
  char *argv[] = {"app", "-v", "--port=8080", "-n42", "--ratio", "1.5",
                  "-t",  "a",  "-t",          "b",    "--",      "--ignored"};
  int argc = (int)(sizeof(argv) / sizeof(argv[0]));
  MODULE_TYPE(CLI, Arguments) args =
      MODULE_CALL(CLI, Arguments, Create, (argc, argv));
  const char *str = NULL;
  MODULE_TYPE(Text, View8) view = {0};
  int64_t i64 = 0;
  uint64_t u64 = 0U;
  double f64 = 0.0;

  assert(MODULE_CALL(CLI, Arguments, Has, (&args, "-v")));
  assert(MODULE_CALL(CLI, Arguments, Count, (&args, "-t")) == 2U);
  assert(!MODULE_CALL(CLI, Arguments, Has, (&args, "--ignored")));

  assert(MODULE_CALL(CLI, Arguments, U64, (&args, "--port", &u64)) ==
         STATUS_CONST(SUCCESS));
  assert(u64 == 8080U);

  assert(MODULE_CALL(CLI, Arguments, I64, (&args, "-n", &i64)) ==
         STATUS_CONST(SUCCESS));
  assert(i64 == 42);

  assert(MODULE_CALL(CLI, Arguments, F64, (&args, "--ratio", &f64)) ==
         STATUS_CONST(SUCCESS));
  assert((f64 - 1.5) > -1e-9 && (f64 - 1.5) < 1e-9);

  assert(MODULE_CALL(CLI, Arguments, StringAt, (&args, "-t", 1U, &str)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(str, "b") == 0);

  assert(MODULE_CALL(CLI, Arguments, View, (&args, "-t", &view)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Text, View8, EqualCStr, (view, "a")));
}

static void TestCommandAndHelp(void) {
  static const MODULE_TYPE(CLI, Option) runOptions[] = {
      {.shortName = 'v',
       .longName = "verbose",
       .kind = MODULE_CONST(CLI, OptionKind, FLAG),
       .help = "Verbose output"},
      {.shortName = 'j',
       .longName = "jobs",
       .kind = MODULE_CONST(CLI, OptionKind, VALUE),
       .valueName = "N",
       .help = "Job count",
       .required = true},
      {.shortName = 'q',
       .longName = "quiet",
       .kind = MODULE_CONST(CLI, OptionKind, FLAG),
       .exclusiveGroup = 1U},
      {.shortName = 'd',
       .longName = "debug",
       .kind = MODULE_CONST(CLI, OptionKind, FLAG),
       .exclusiveGroup = 1U},
  };
  static const MODULE_TYPE(CLI, Positional) runPositionals[] = {
      {.name = "target", .help = "Target file", .required = true},
      {.name = "extra", .help = "Extra args", .variadic = true},
  };
  static const MODULE_TYPE(CLI, Command) subcommands[] = {
      {.name = "run",
       .description = "Run a target",
       .options = runOptions,
       .optionCount = sizeof(runOptions) / sizeof(runOptions[0]),
       .positionals = runPositionals,
       .positionalCount = sizeof(runPositionals) / sizeof(runPositionals[0])},
  };
  static const MODULE_TYPE(CLI, Command) root = {
      .name = "tool",
      .description = "Cosmeron CLI tool",
      .commands = subcommands,
      .commandCount = sizeof(subcommands) / sizeof(subcommands[0]),
      .requireCommand = true,
  };

  /* Happy path */
  {
    char *argv[] = {"tool", "run", "-vq", "--jobs=4", "main.c", "--", "-extra"};
    int argc = (int)(sizeof(argv) / sizeof(argv[0]));
    MODULE_TYPE(CLI, Match) matches[8];
    size_t matchCount = 0U;
    MODULE_TYPE(CLI, Diagnostic) diag = {0};

    assert(MODULE_CALL(CLI, Command, Parse,
                       (&root, argc, argv, matches, 8U, &matchCount, &diag)) ==
           STATUS_CONST(SUCCESS));
    assert(matchCount == 6U);
    assert(strcmp(matches[0].value, "run") == 0);
    assert(matches[1].option == &runOptions[0]);
    assert(matches[2].option == &runOptions[2]);
    assert(matches[3].option == &runOptions[1] &&
           strcmp(matches[3].value, "4") == 0);
    assert(matches[4].positional == &runPositionals[0] &&
           strcmp(matches[4].value, "main.c") == 0);
    assert(matches[5].positional == &runPositionals[1] &&
           strcmp(matches[5].value, "-extra") == 0);
  }

  /* Exclusive group violation */
  {
    char *argv[] = {"tool", "run", "-qd", "-j", "2", "a.c"};
    int argc = (int)(sizeof(argv) / sizeof(argv[0]));
    MODULE_TYPE(CLI, Match) matches[8];
    size_t matchCount = 0U;
    MODULE_TYPE(CLI, Diagnostic) diag = {0};

    assert(MODULE_CALL(CLI, Command, Parse,
                       (&root, argc, argv, matches, 8U, &matchCount, &diag)) ==
           STATUS_CONST(INVALID_ARGUMENT));
    assert(diag.code == MODULE_CONST(CLI, DiagnosticCode, EXCLUSIVE));
  }

  /* Capacity probing */
  {
    char *argv[] = {"tool", "run", "-j", "1", "a.c"};
    int argc = (int)(sizeof(argv) / sizeof(argv[0]));
    size_t matchCount = 0U;
    MODULE_TYPE(CLI, Diagnostic) diag = {0};

    assert(MODULE_CALL(CLI, Command, Parse,
                       (&root, argc, argv, NULL, 0U, &matchCount, &diag)) ==
           STATUS_CONST(INSUFFICIENT_SPACE));
    assert(diag.code == MODULE_CONST(CLI, DiagnosticCode, CAPACITY));
    assert(matchCount == 3U);
  }

  /* Help rendering with aligned columns */
  {
    char helpBuf[512];
    size_t helpSize = 0U;
    assert(MODULE_CALL(CLI, Help, Write,
                       (&subcommands[0], helpBuf, sizeof(helpBuf),
                        &helpSize)) == STATUS_CONST(SUCCESS));
    assert(strstr(helpBuf, "run - Run a target") != NULL);
    assert(strstr(helpBuf, "-j, --jobs N") != NULL);
    assert(strstr(helpBuf, "<target>") != NULL);
    assert(strstr(helpBuf, "[extra...]") != NULL);
    assert(strchr(helpBuf, '\t') == NULL);
  }

  /* --flag=value -> UNEXPECTED_VALUE & Diagnostic_CodeName */
  {
    char *argv[] = {"tool", "run", "--verbose=1", "-j", "2", "a.c"};
    int argc = (int)(sizeof(argv) / sizeof(argv[0]));
    MODULE_TYPE(CLI, Match) matches[8];
    size_t matchCount = 0U;
    MODULE_TYPE(CLI, Diagnostic) diag = {0};

    assert(strcmp(MODULE_CALL(CLI, Diagnostic, CodeName,
                              (MODULE_CONST(CLI, DiagnosticCode,
                                            UNEXPECTED_VALUE))),
                  "UNEXPECTED_VALUE") == 0);

    assert(MODULE_CALL(CLI, Command, Parse,
                       (&root, argc, argv, matches, 8U, &matchCount, &diag)) ==
           STATUS_CONST(INVALID_ARGUMENT));
    assert(diag.code == MODULE_CONST(CLI, DiagnosticCode, UNEXPECTED_VALUE));
    assert(diag.shortName == 'v');
  }

  /* Missing required subcommand */
  {
    char *argv[] = {"tool"};
    int argc = 1;
    MODULE_TYPE(CLI, Match) matches[4];
    size_t matchCount = 0U;
    MODULE_TYPE(CLI, Diagnostic) diag = {0};

    assert(MODULE_CALL(CLI, Command, Parse,
                       (&root, argc, argv, matches, 4U, &matchCount, &diag)) ==
           STATUS_CONST(NOT_FOUND));
    assert(diag.code == MODULE_CONST(CLI, DiagnosticCode, REQUIRED));
  }

  /* Short-only option diagnostics */
  {
    static const MODULE_TYPE(CLI, Option) shortOnlyOpts[] = {
        {.shortName = 'x',
         .kind = MODULE_CONST(CLI, OptionKind, FLAG),
         .required = true,
         .exclusiveGroup = 2U},
        {.shortName = 'y',
         .kind = MODULE_CONST(CLI, OptionKind, FLAG),
         .exclusiveGroup = 2U},
    };
    static const MODULE_TYPE(CLI, Command) shortCmd = {
        .name = "short",
        .options = shortOnlyOpts,
        .optionCount = sizeof(shortOnlyOpts) / sizeof(shortOnlyOpts[0]),
    };
    MODULE_TYPE(CLI, Match) matches[4];
    size_t matchCount = 0U;
    MODULE_TYPE(CLI, Diagnostic) diag = {0};

    /* Missing required short-only option */
    {
      char *argv[] = {"short"};
      assert(MODULE_CALL(CLI, Command, Parse,
                         (&shortCmd, 1, argv, matches, 4U, &matchCount,
                          &diag)) == STATUS_CONST(NOT_FOUND));
      assert(diag.code == MODULE_CONST(CLI, DiagnosticCode, REQUIRED));
      assert(diag.shortName == 'x');
    }

    /* Repeated short-only option */
    {
      char *argv[] = {"short", "-xx"};
      assert(MODULE_CALL(CLI, Command, Parse,
                         (&shortCmd, 2, argv, matches, 4U, &matchCount,
                          &diag)) == STATUS_CONST(ALREADY_EXISTS));
      assert(diag.code == MODULE_CONST(CLI, DiagnosticCode, REPEATED));
      assert(diag.shortName == 'x');
    }

    /* Exclusive short-only option */
    {
      char *argv[] = {"short", "-xy"};
      assert(MODULE_CALL(CLI, Command, Parse,
                         (&shortCmd, 2, argv, matches, 4U, &matchCount,
                          &diag)) == STATUS_CONST(INVALID_ARGUMENT));
      assert(diag.code == MODULE_CONST(CLI, DiagnosticCode, EXCLUSIVE));
      assert(diag.shortName == 'y');
    }
  }
}

int main(void) {
  TestArguments();
  TestCommandAndHelp();
  printf("All CLI tests passed!\n");
  return 0;
}
