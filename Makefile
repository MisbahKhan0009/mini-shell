CC = gcc
CFLAGS = -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -g -Iinclude -Isrc -MMD -MP
LDFLAGS =

SRC = $(wildcard src/*.c)
OBJ = $(patsubst src/%.c,obj/%.o,$(SRC))
DEP = $(OBJ:.o=.d)
TARGET = bin/myshell

.PHONY: all clean run test

all: $(TARGET)

$(TARGET): $(OBJ)
	@mkdir -p bin
	$(CC) $(LDFLAGS) $(OBJ) -o $@

obj/%.o: src/%.c
	@mkdir -p obj
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	./$(TARGET)

test: all
	bash tests/test_commands.sh ./$(TARGET)

clean:
	rm -rf obj bin

-include $(DEP)
