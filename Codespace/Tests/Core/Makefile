CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -D_POSIX_C_SOURCE=200809L -I../..
BUILD ?= .build

TESTS := Namespace ProtectedDSL ModuleRegression Cast Bit Primitive Preprocessor Detect Outcome Condition Defer Diagnostic DiagnosticNoFunctionTable Error Memory MemoryOperations MemoryUtilities Stream Algorithm Callable Delegate ComparisonEx Event Object ObjectEx ObjectNoFunctionTable Package PackageNoFunctionTable Pool PoolNoFunctionTable Heap Collector Calculator CalculatorNoFunctionTable ModuleEngine IncludeAll SmartPointer SmartPointerNoFunctionTable

all: run

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%: %.c | $(BUILD)
	$(CC) $(CFLAGS) $< -o $@

build: $(TESTS:%=$(BUILD)/%)

run: build
	@for test in $(TESTS:%=$(BUILD)/%); do echo "$$test"; "$$test"; done

clean:
	rm -rf $(BUILD)

.PHONY: all build run clean
