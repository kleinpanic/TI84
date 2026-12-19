# Compiler
CC = gcc

# Directories
SRC_DIR = src
OBJ_DIR = obj
INCLUDE_DIR = include
TEST_DIR = tests

# Flags (set WERROR=1 to turn warnings into errors, as CI does)
CFLAGS ?= -O2
CFLAGS += -Wall -Wextra
ifeq ($(WERROR),1)
CFLAGS += -Werror
endif
CPPFLAGS += -I$(INCLUDE_DIR)
LDLIBS = -lSDL2 -lSDL2_ttf -lm

# Source files
SRC_FILES = $(wildcard $(SRC_DIR)/*.c)

# Object files
OBJ_FILES = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC_FILES))

# Target executable
TARGET = TI84

# Headless test of the expression evaluator (no SDL needed)
TEST_BIN = $(TEST_DIR)/test_math_engine
TEST_SANITIZE ?= -fsanitize=address,undefined -fno-omit-frame-pointer

.PHONY: all clean test

# Rule to build the target
all: $(TARGET)

# Rule to link the final executable
$(TARGET): $(OBJ_FILES)
	$(CC) $(CFLAGS) $(OBJ_FILES) -o $(TARGET) $(LDFLAGS) $(LDLIBS)

# Rule to compile source files into object files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Rule to ensure the obj directory exists
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

# Build and run the evaluator test (stdout carries the engine's trace log)
test: $(TEST_BIN)
	./$(TEST_BIN) > /dev/null

$(TEST_BIN): $(TEST_DIR)/test_math_engine.c $(SRC_DIR)/math_engine.c $(INCLUDE_DIR)/math_engine.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(TEST_SANITIZE) $(TEST_DIR)/test_math_engine.c $(SRC_DIR)/math_engine.c -o $@ -lm

# Clean rule to remove object files and the target executable
clean:
	rm -rf $(OBJ_DIR) $(TARGET) $(TEST_BIN)
