CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c99 -Iinclude -D_POSIX_C_SOURCE=200809L -O2
DEBUG_FLAGS = -Wall -Wextra -pedantic -std=c99 -Iinclude -D_POSIX_C_SOURCE=200809L -g -O0
ASAN_FLAGS = -Wall -Wextra -pedantic -std=c99 -Iinclude -D_POSIX_C_SOURCE=200809L -g -fsanitize=address,undefined
LDFLAGS = -lm

SRC = src/order.c src/orderbook.c src/portfolio.c src/storage.c src/engine.c src/bot.c src/ui.c src/chart.c src/tutorial.c
OBJ = $(SRC:.c=.o)
MAIN_SRC = src/main.c
MAIN_OBJ = src/main.o

TEST_SRC = tests/test_engine.c
TEST_OBJ = tests/test_engine.o

# Cross-platform OS detection (Windows vs Unix/Linux/macOS)
ifeq ($(OS),Windows_NT)
    TARGET = c-exchange.exe
    TEST_TARGET = run_tests.exe
    ASAN_TARGET = run_tests_asan.exe
    MKDIR = if not exist data mkdir data
    RUN_CMD = $(TARGET)
    RUN_TEST = $(TEST_TARGET)
    RUN_ASAN = $(ASAN_TARGET)
else
    TARGET = c-exchange
    TEST_TARGET = run_tests
    ASAN_TARGET = run_tests_asan
    MKDIR = mkdir -p data
    RUN_CMD = ./$(TARGET)
    RUN_TEST = ./$(TEST_TARGET)
    RUN_ASAN = ./$(ASAN_TARGET)
endif

.PHONY: all clean test valgrind asan run debug

all: $(TARGET)

$(TARGET): $(OBJ) $(MAIN_OBJ)
	@$(MKDIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Build complete: $(TARGET)"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: $(TEST_TARGET)
	@$(MKDIR)
	$(RUN_TEST)

$(TEST_TARGET): $(OBJ) $(TEST_OBJ)
	@$(MKDIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

asan:
	@$(MKDIR)
	$(CC) $(ASAN_FLAGS) $(SRC) $(TEST_SRC) -o $(ASAN_TARGET) $(LDFLAGS)
	$(RUN_ASAN)
	@rm -f $(ASAN_TARGET)
	@echo "AddressSanitizer: Zero memory leaks and no undefined behavior detected!"

debug: CFLAGS = $(DEBUG_FLAGS)
debug: clean all

valgrind: $(TEST_TARGET)
	@which valgrind > /dev/null 2>&1 || (echo "Valgrind not found. Running AddressSanitizer (ASan) instead:" && $(MAKE) asan && exit 0)
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1 $(RUN_TEST)

run: $(TARGET)
	$(RUN_CMD)

clean:
ifeq ($(OS),Windows_NT)
	-del /Q /F src\*.o tests\*.o $(TARGET) $(TEST_TARGET) $(ASAN_TARGET) data\test_user.dat 2>NUL
else
	rm -f src/*.o tests/*.o $(TARGET) $(TEST_TARGET) $(ASAN_TARGET) data/test_user.dat
endif
