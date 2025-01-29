CC=gcc

.PHONY: all

all: libmodule.so

libmodule.so: module.o
	$(CC) $^ -shared -o $@

module.o: main.c
	$(CC) -fPIC -c -Wall $< -o $@
