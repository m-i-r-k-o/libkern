CC = clang
CFLAGS = -std=c99 -Wall -Wextra -Werror -g -pedantic -Iinclude/ -Wno-empty-translation-unit

TARGET_H = /usr/local/include/kern
TARGET_L = /usr/local/lib

LIBNAME = libkern.dylib

INCLUDE = include/kern/*.h
CORE = $(wildcard core/*.c)
OBJS = $(patsubst core/%.c, object/%.o, $(CORE))

.PHONY: all install clean

all: $(LIBNAME)

object:
	mkdir -p object

object/%.o: core/%.c | object
	$(CC) $(CFLAGS) -c $< -o $@

$(LIBNAME): $(OBJS)
	$(CC) -dynamiclib $(OBJS) -o $(LIBNAME)

install: $(LIBNAME)
	sudo mkdir -p $(TARGET_H)
	sudo cp $(INCLUDE) $(TARGET_H)/
	sudo cp $(LIBNAME) $(TARGET_L)/$(LIBNAME)

clean:
	rm -rf object $(LIBNAME)
