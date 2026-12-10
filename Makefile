CC := gcc
CFLAGS := -std=gnu11 -Wall -Wextra -Wpedantic -O2 -g
CPPFLAGS := -Isrc/common

BUILD_DIR := build
PROGRAMS := manager controller plane

COMMON_SRC := $(wildcard src/common/*.c)
MANAGER_SRC := $(wildcard src/manager/*.c) $(COMMON_SRC)
CONTROLLER_SRC := $(wildcard src/controller/*.c) $(COMMON_SRC)
PLANE_SRC := $(wildcard src/plane/*.c) $(COMMON_SRC)

to_objects = $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(1))

all: $(PROGRAMS)

manager: $(call to_objects,$(MANAGER_SRC))
	$(CC) $(CFLAGS) -o $@ $^

controller: $(call to_objects,$(CONTROLLER_SRC))
	$(CC) $(CFLAGS) -o $@ $^

plane: $(call to_objects,$(PLANE_SRC))
	$(CC) $(CFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(shell find $(BUILD_DIR) -name '*.d' 2>/dev/null)

clean:
	rm -rf $(BUILD_DIR) $(PROGRAMS) lotnisko.log

.PHONY: all clean
