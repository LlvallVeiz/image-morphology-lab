CC      ?= gcc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS += -Iinclude
LDLIBS  += -lm

LIB_SRC := src/image.c src/pgm_io.c src/struct_elem.c src/morph_ops.c \
           src/skeleton.c src/components.c src/otsu.c src/demo.c
LIB_OBJ := $(LIB_SRC:src/%.c=build/%.o)

.PHONY: all test demo preview clean

all: build/morph

build/morph: build/main.o $(LIB_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

build/test_morph: tests/test_morph.c $(LIB_OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) $^ -o $@ $(LDLIBS)

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

build:
	mkdir -p build

test: build/test_morph
	./build/test_morph

demo: build/morph
	mkdir -p build/demo_out
	./build/morph demo build/demo_out

preview: demo
	python3 tools/make_preview.py build/demo_out assets/preview.png

clean:
	rm -rf build
