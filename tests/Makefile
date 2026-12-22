# Host tests, no device required:
#   make -C tests test
CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Werror
SOLAROS_FIRMWARE_PROJECT_DIR ?= ../../solar_os
TESTS := plumb_test

.PHONY: all test clean

all: $(TESTS)

plumb_test: plumb_test.c ../adapter/plumb.h $(wildcard $(SOLAROS_FIRMWARE_PROJECT_DIR)/include/solar_os_*.h)
	$(CC) $(CPPFLAGS) $(CFLAGS) -idirafter "$(SOLAROS_FIRMWARE_PROJECT_DIR)/include" $< -o $@

test: all
	./plumb_test

clean:
	rm -f $(TESTS)
