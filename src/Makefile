# Compiler and flags
ifeq ($(DEBUG),1)
CC         = gcc -DDEBUG
SRC_HELP   := $(wildcard ./src/helepers/*.c)
else
CC         = gcc
SRC_HELP   := ./src/helepers/s21_decimal_long.c \
              ./src/helepers/s21_decimal_support.c \
              ./src/helepers/s21_decimal_comparison_helpers.c
endif

CFLAGS     = -Wall -Wextra -Werror
GCOV_FLAGS = -fprofile-arcs -ftest-coverage

# Sources and objects
SRC_CORE   := $(wildcard ./src/core_files/*.c)
SRC        := $(SRC_CORE) $(SRC_HELP)

OBJ        := $(patsubst ./src/%.c, build/obj/%.o, $(SRC))
OBJ_GCOV   := $(patsubst ./src/%.c, build/gcov/%.o, $(SRC))

# Progress counters
TOTAL      := $(words $(OBJ))
DONE       := 0

TOTAL_GCOV := $(words $(OBJ_GCOV))
DONE_GCOV  := 0

# Main targets
TARGET     = s21_decimal.a
TEST_SRC   = $(wildcard ./src/test/*.c)
OS         := $(shell uname -s)

# ---------------------------------------------------------------------------
# Dynamic bar width (80% of terminal width minus padding)
TERM_WIDTH := $(shell stty size 2>/dev/null | awk '{print $$2}')
TERM_WIDTH := $(if $(TERM_WIDTH),$(TERM_WIDTH),80)
BAR_WIDTH  := $(shell expr $(TERM_WIDTH) \* 80 / 100 - 20)

# Function to print progress bar
define print_bar
FILLED=$$(( ($1 * $(BAR_WIDTH)) / $2 )); \
UNFILLED=$$(( $(BAR_WIDTH) - FILLED )); \
BAR=$$(printf "%0.s▓" $$(seq 1 $$FILLED)); \
SP=""; \
if [ $$UNFILLED -gt 0 ]; then \
  SP=$$(printf "%0.s░" $$(seq 1 $$UNFILLED)); \
fi; \
PCT=$$(( 100 * $1 / $2 )); \
printf "\r$3 [$$BAR$$SP] %3d%%" $$PCT; \
if [ $1 -eq $2 ]; then printf "\n"; fi
endef

# ---------------------------------------------------------------------------
all: $(TARGET) test example gcov_report valgrind_test create_documentation

# ---------------------------------------------------------------------------
example: mkbuild $(TARGET)
	@$(call print_bar,1,2,example compilation:)
	@$(CC) $(CFLAGS) -g -o build/example ./example/main.c -L. -l:$(TARGET) -lm
	@$(call print_bar,1,1,example compilation:)

# ---------------------------------------------------------------------------
# Library without coverage
build/obj/%.o: ./src/%.c
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) -c $< -o $@
	$(eval DONE := $(shell expr $(DONE) + 1))
	@$(call print_bar,$(DONE),$(TOTAL),target compilation: )

$(TARGET): mkbuild $(OBJ)
	@$(call print_bar,1,2,target archive:     )
	@ar rcs $(TARGET) $(OBJ)
	@$(call print_bar,1,1,target archive:     )

# ---------------------------------------------------------------------------
# Library with gcov
build/gcov/%.o: ./src/%.c
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) $(GCOV_FLAGS) -c $< -o $@
	$(eval DONE_GCOV := $(shell expr $(DONE_GCOV) + 1))
	@$(call print_bar,$(DONE_GCOV),$(TOTAL_GCOV),test compilation:   )

lib_gcov: mkbuild $(OBJ_GCOV)
	@$(call print_bar,1,2,gcov archive:       )
	@ar rcs ./build/gcov/lib_gcov.a $(OBJ_GCOV)
	@$(call print_bar,1,1,gcov archive:       )

# ---------------------------------------------------------------------------
test: mkbuild lib_gcov $(OBJ_GCOV)
	@$(call print_bar,1,2,test build:         )
	@$(CC) -o build/gcov/test $(TEST_SRC) $(CFLAGS) $(GCOV_FLAGS) \
		-L./build/gcov -l:lib_gcov.a -lcheck -lm
	@$(call print_bar,1,1,test build:         )

run_test: test
	@echo
	@echo "Run tests..."
	@./build/gcov/test > /tmp/s21_decimal_test.log 2>&1 || true
	@if grep -q "Failures: 0, Errors: 0" /tmp/s21_decimal_test.log; then \
		echo "SUCCESFUL! ✅"; \
	else \
		echo "FAIL! 💥"; \
		cat /tmp/s21_decimal_test.log; \
	fi
	@rm -f /tmp/s21_decimal_test.log
	@echo

# ---------------------------------------------------------------------------
mkbuild:
	@mkdir -p ./build/coverage_html ./build/obj ./build/gcov

gcov_report: run_test
	@echo "Generating coverage report..."
	@lcov --capture --directory ./build/gcov/ --output-file ./build/coverage_html/base.info > /dev/null 2>&1
	@genhtml ./build/coverage_html/base.info --output-directory ./build/coverage_html > /dev/null 2>&1
	@echo "Coverage report: build/coverage_html/index.html ✅"
	@echo

valgrind_test: test
	@if [ "$(OS)" = "Linux" ]; then \
		echo "Run tests via valgrind..."; \
		CK_FORK=no valgrind --error-exitcode=1 --tool=memcheck --leak-check=yes ./build/gcov/test > /tmp/valgrind.log 2>&1 || true; \
	else \
		echo "Run tests via leaks..."; \
		leaks -atExit -- ./build/test > /tmp/valgrind.log 2>&1 || true; \
	fi
	@if grep -q "ERROR SUMMARY: 0 errors" /tmp/valgrind.log; then \
		echo "SUCCESFUL! ✅"; \
	else \
		echo "FAIL! 💥"; \
		cat /tmp/valgrind.log; \
	fi
	@rm -f /tmp/valgrind.log
	@echo

create_documentation:
	@doxygen > /dev/null 2>&1 || true

clean:
	@rm -rf ./build ./$(TARGET)

rebuild: clean all

.PHONY: all example $(TARGET) test run_test mkbuild gcov_report \
        valgrind_test create_documentation clean rebuild
