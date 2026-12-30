# make        build and run every specification
# make san    the same, under ASan and UBSan
# make clean  remove bin/
#
# Pass arguments to the specifications with ARGS:
#   make san ARGS='pageat_finds_every_unit -t 10000'

CC     ?= cc
CSTD   ?= -std=gnu23
CFLAGS ?= -O2 -g -Wall -Wextra
SAN    := -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
          -fno-omit-frame-pointer

INC  := -Iinclude -Isrc -Itest
CORE := src/vec.c $(wildcard src/core/*.c)
HDR  := $(wildcard include/*.h src/core/*.h test/*.h)

# Every test/<name>_spec.c becomes bin/<name>
SPECS := $(patsubst test/%_spec.c,%,$(wildcard test/*_spec.c))

test: $(SPECS:%=run-%)
san:  $(SPECS:%=run-%-san)

run-%: bin/%
	./$< $(ARGS)

bin/%-san: test/%_spec.c test/invar.c $(CORE) $(HDR) Makefile
	@mkdir -p bin
	$(CC) $(CSTD) $(CFLAGS) $(SAN) $(INC) $(filter %.c,$^) -o $@

bin/%: test/%_spec.c test/invar.c $(CORE) $(HDR) Makefile
	@mkdir -p bin
	$(CC) $(CSTD) $(CFLAGS) $(INC) $(filter %.c,$^) -o $@

clean:
	rm -rf bin

# Keep the binaries, so that a failure can be rerun by hand
.SECONDARY:

.PHONY: test san clean
