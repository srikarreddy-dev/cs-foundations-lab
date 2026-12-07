CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -O2
CPPFLAGS ?= -Iinclude
BUILD := build
CORE := src/vector.c src/search.c src/sort.c

.PHONY: all test shell clean
all: test shell

$(BUILD):
	mkdir -p $(BUILD)

test: | $(BUILD)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(CORE) tests/test_core.c -o $(BUILD)/test_core
	$(BUILD)/test_core

shell: | $(BUILD)
	$(CC) $(CFLAGS) src/minishell.c -o $(BUILD)/cshell

clean:
	rm -rf $(BUILD)
