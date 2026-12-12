CC = gcc
CFLAGS = -std=c17 -Wall -Wextra -Wpedantic -O2

ifeq ($(OS),Windows_NT)
    EXE = .exe
endif

TARGET = truth_table$(EXE)

$(TARGET): src/main.c src/truth_table.c src/truth_table.h
	$(CC) $(CFLAGS) src/main.c src/truth_table.c -o $@

.PHONY: clean
clean:
	$(RM) $(TARGET)
