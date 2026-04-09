CC = gcc
SRC = src/main.c src/server.c src/http.c src/router.c src/config.c
OUT = build/app
COMMON_FLAGS = -std=c11 -Wall -Wextra -Werror -pedantic -Iinclude
DEBUG_FLAGS = -O0 -g
RELEASE_FLAGS = -O2

.PHONY: all debug release run clean

all: debug

debug:
	mkdir -p build
	$(CC) $(COMMON_FLAGS) $(DEBUG_FLAGS) $(SRC) -o $(OUT)

release:
	mkdir -p build
	$(CC) $(COMMON_FLAGS) $(RELEASE_FLAGS) $(SRC) -o $(OUT)

run: debug
	./$(OUT)

clean:
	rm -rf build