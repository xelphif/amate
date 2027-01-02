# make        build bin/amate
# make debug  build bin/amate-san, under ASan and UBSan
# make test   build and run every specification
# make san    the same, under ASan and UBSan
# make clean  remove bin/ and protocol/
#
# Pass arguments to the specifications with ARGS:
#   make san ARGS='pageat_finds_every_unit -t 10000'
#
# amate loads its own Scheme from SCHEME_DIR, which is fixed when it is built:
#   make SCHEME_DIR=/usr/share/amate

CC     ?= cc
CSTD   ?= -std=gnu23
CFLAGS ?= -O2 -g -Wall -Wextra
SAN    := -O0 -fsanitize=address,undefined -fno-sanitize-recover=all \
          -fno-omit-frame-pointer

SCHEME_DIR ?= $(CURDIR)/scheme

# These run only when a recipe uses them, so that the specifications build
# without any of the libraries
PKGS     := wayland-client wld xkbcommon guile-3.0
PKG_FLAGS = $(shell pkg-config --cflags $(PKGS))
PKG_LIBS  = $(shell pkg-config --libs $(PKGS)) -lmupdf
PROTO_DIR = $(shell pkg-config --variable=pkgdatadir wayland-protocols)

INC  := -Iinclude -Isrc
CORE := src/vec.c src/util.c $(wildcard src/core/*.c)
HDR  := $(wildcard include/*.h src/*.h src/core/*.h test/*.h)

PROTO := protocol/xdg-shell.c protocol/xdg-decoration-unstable-v1.c
SRC   := $(wildcard src/*.c src/core/*.c)

# Every test/<name>_spec.c becomes bin/<name>
SPECS := $(patsubst test/%_spec.c,%,$(wildcard test/*_spec.c))

# Compile every .c file that a target depends on. Anything ending in -san gets
# the sanitizers, which come after CFLAGS so that their -O0 wins.
COMPILE = $(CC) $(CSTD) $(CFLAGS) $(SANITIZE) $(INC) $(filter %.c,$^)

bin/%-san: SANITIZE = $(SAN)

amate: bin/amate
debug: bin/amate-san

bin/amate bin/amate-san: $(SRC) $(PROTO) $(PROTO:.c=.h) $(HDR) Makefile | bin
	$(COMPILE) -Iprotocol '-DSCHEME_DIR="$(SCHEME_DIR)"' \
		$(PKG_FLAGS) $(PKG_LIBS) -o $@

# Where each protocol lives within wayland-protocols
protocol/xdg-shell.%: XML = stable/xdg-shell/xdg-shell.xml

protocol/%.h: | protocol
	wayland-scanner client-header $(PROTO_DIR)/$(XML) $@

protocol/%.c: | protocol
	wayland-scanner private-code $(PROTO_DIR)/$(XML) $@

protocol/xdg-decoration-unstable-v1.%: XML = unstable/xdg-decoration/xdg-decoration-unstable-v1.xml

test: $(SPECS:%=run-%)
san:  $(SPECS:%=run-%-san)

run-%: bin/%
	./$< $(ARGS)

bin/%-san: test/%_spec.c test/invar.c $(CORE) $(HDR) Makefile | bin
	$(COMPILE) -Itest -o $@

bin/%: test/%_spec.c test/invar.c $(CORE) $(HDR) Makefile | bin
	$(COMPILE) -Itest -o $@

bin protocol:
	@mkdir -p $@

clean:
	rm -rf bin protocol

# Keep the binaries, so that a failure can be rerun by hand
.SECONDARY:

.PHONY: amate debug test san clean
