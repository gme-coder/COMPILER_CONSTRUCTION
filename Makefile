
CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2
LDLIBS = -lm

SRC_DIR = src
BUILD_DIR = build

COMPILER_SOURCES = \
	$(SRC_DIR)/main.c \
	$(SRC_DIR)/lexer.c \
	$(SRC_DIR)/parser.c \
	$(SRC_DIR)/ast.c \
	$(SRC_DIR)/semantic.c \
	$(SRC_DIR)/ir.c \
	$(SRC_DIR)/optimizer.c \
	$(SRC_DIR)/codegen.c

COMPILER = minilang

.PHONY: all clean test parser-test semantic-test

all: $(COMPILER)

$(COMPILER): $(COMPILER_SOURCES)
	$(CC) $(CFLAGS) $(COMPILER_SOURCES) -o $(COMPILER) $(LDLIBS)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

parser-test: | $(BUILD_DIR)
	$(CC) $(CFLAGS) \
		$(SRC_DIR)/parser_test.c \
		$(SRC_DIR)/parser.c \
		$(SRC_DIR)/lexer.c \
		$(SRC_DIR)/ast.c \
		$(SRC_DIR)/semantic.c \
		$(SRC_DIR)/ir.c \
		$(SRC_DIR)/optimizer.c \
		$(SRC_DIR)/codegen.c \
		-o $(BUILD_DIR)/parser_test $(LDLIBS)

semantic-test: | $(BUILD_DIR)
	$(CC) $(CFLAGS) \
		$(SRC_DIR)/semantic_test.c \
		$(SRC_DIR)/semantic.c \
		$(SRC_DIR)/ast.c \
		$(SRC_DIR)/lexer.c \
		-o $(BUILD_DIR)/semantic_test $(LDLIBS)

test: $(COMPILER)
	bash tests/run_tests.sh

clean:
	rm -rf $(BUILD_DIR)
	rm -f $(COMPILER) parser_test semantic_test
	rm -f output/program output/program.o output/program.asm
