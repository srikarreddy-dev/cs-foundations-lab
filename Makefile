CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -O2
CPPFLAGS ?= -Iinclude
BUILD := build
CORE := src/vector.c src/search.c src/sort.c src/linear.c src/structures.c src/graph.c src/arena.c

.PHONY: all test shell shell-test clean sanitize bench
all: test shell-test

$(BUILD):
	mkdir -p $(BUILD)

test: | $(BUILD)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(CORE) tests/test_core.c -o $(BUILD)/test_core
	$(BUILD)/test_core
	$(CC) $(CFLAGS) $(CPPFLAGS) $(CORE) tests/test_lab.c -o $(BUILD)/test_lab
	$(BUILD)/test_lab
	$(CC) $(CFLAGS) $(CPPFLAGS) $(CORE) tests/test_seeded_sort.c -o $(BUILD)/test_seeded_sort
	$(BUILD)/test_seeded_sort
	$(BUILD)/test_seeded_sort 17 16
	! $(BUILD)/test_seeded_sort 17 0
	python3 tests/test_exercise_profile.py

shell: | $(BUILD)
	$(CC) $(CFLAGS) src/minishell.c -o $(BUILD)/cshell

shell-test: shell
	python3 tests/test_shell.py

sanitize:
	$(MAKE) clean
	$(MAKE) test CFLAGS="-std=c11 -Wall -Wextra -Wpedantic -Werror -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined"
	$(MAKE) shell-test CFLAGS="-std=c11 -Wall -Wextra -Wpedantic -Werror -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined"

clean:
	rm -rf $(BUILD)

bench: | $(BUILD)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(CORE) bench/benchmark.c -o $(BUILD)/benchmark
	$(BUILD)/benchmark
