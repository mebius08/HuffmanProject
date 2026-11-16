PREFIX ?= /usr/local

.PHONY: all test install uninstall clean
all: huffman

huffman: build/main.o build/archive.o build/huffman.o
	cc $^ -o $@

build/%.o: src/%.c
	mkdir -p build
	cc -std=c11 -Wall -Wextra -MMD -MP -Iinclude -c $< -o $@

-include $(wildcard build/*.d)

build/huffman_check: build/check_main.o build/check_archive.o build/check_huffman.o
	cc -fsanitize=address,undefined $^ -o $@

build/check_%.o: src/%.c
	mkdir -p build
	cc -std=c11 -g -fsanitize=address,undefined -MMD -MP -Iinclude -c $< -o $@

build/unit_test: build/test_huffman.o build/check_archive.o build/check_huffman.o
	cc -fsanitize=address,undefined $^ -o $@

build/test_huffman.o: tests/src/test_huffman.c
	mkdir -p build
	cc -std=c11 -g -fsanitize=address,undefined -MMD -MP -Iinclude -Itests/include -c $< -o $@

test: huffman build/huffman_check build/unit_test
	./build/unit_test
	python3 tests/test_cli.py ./build/huffman_check

install: huffman
	install -d "$(DESTDIR)$(PREFIX)/bin"
	install -m 755 huffman "$(DESTDIR)$(PREFIX)/bin/huffman"

uninstall:
	rm -f "$(DESTDIR)$(PREFIX)/bin/huffman"

clean:
	rm -rf build huffman
