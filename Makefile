# Doll runtime. Binds Doll Script to the engine. No Qt.
#   make test

CC      ?= gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -Wno-unused-parameter -O2 -D_POSIX_C_SOURCE=200809L
ENGINE  := ../doll-engine
SCRIPT  := ../doll-script
CPPFLAGS += -Iinclude -I$(ENGINE)/include -I$(SCRIPT)/include
LDFLAGS += -pthread -lm

SRC := src/bind.c src/runtime.c src/page.c
OBJ := $(patsubst src/%.c,build/%.o,$(SRC))

.PHONY: all test clean

all: build/libdoll_runtime.a

$(ENGINE)/build/libdoll_engine.a:
	$(MAKE) -C $(ENGINE)

$(SCRIPT)/build/libdoll_script.a:
	$(MAKE) -C $(SCRIPT)

build/libdoll_runtime.a: $(OBJ)
	ar rcs $@ $(OBJ)

build/%.o: src/%.c include/doll_runtime.h include/doll_script.h $(ENGINE)/include/doll_engine.h
	@mkdir -p build
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

build/test_%: tests/test_%.c build/libdoll_runtime.a $(ENGINE)/build/libdoll_engine.a $(SCRIPT)/build/libdoll_script.a
	$(CC) $(CFLAGS) $(CPPFLAGS) $< -o $@ build/libdoll_runtime.a $(ENGINE)/build/libdoll_engine.a $(SCRIPT)/build/libdoll_script.a $(LDFLAGS)

test: $(ENGINE)/build/libdoll_engine.a $(SCRIPT)/build/libdoll_script.a build/test_script_doll build/test_sound build/test_page build/test_show
	./build/test_script_doll
	./build/test_sound
	./build/test_page
	./build/test_show

clean:
	rm -rf build
