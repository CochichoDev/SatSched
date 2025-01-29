CC=gcc

.PHONY: all

all: module

module: module.o
	$(CC) $^ -o $@

module.o: main.c
	$(CC) -c -Wall $< -o $@
