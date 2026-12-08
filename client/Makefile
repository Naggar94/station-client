CC = gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic
CPPFLAGS ?=
LDFLAGS ?=
LDLIBS ?=

SRC_DIR := src
TEST_DIR := test
TARGET := build/src/nano-ground-client
TEST_TARGET := build/test/nano-ground-client
BUILD_ROOT := build
BUILD_DIR := build/src
TEST_BUILD_DIR := build/test
SOURCES := $(shell find $(SRC_DIR) -type f -name '*.c' -print)
TEST_LIB := $(filter-out $(SRC_DIR)/main.c, $(SOURCES))
TEST_SOURCES := $(shell find $(TEST_DIR) -type f -name '*.c' -print)
OBJECTS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SOURCES))
TEST_OBJECTS := $(patsubst $(SRC_DIR)/%.c,$(TEST_BUILD_DIR)/%.o,$(TEST_LIB)) \
$(patsubst $(TEST_DIR)/%.c,$(TEST_BUILD_DIR)/%.o,$(TEST_SOURCES))
DEPFILES := $(OBJECTS:.o=.d) $(TEST_OBJECTS:.o=.d)

CPPFLAGS += -Isrc/config \
            -Isrc/helpers \
            -Isrc/helpers/timestamp \
            -Isrc/servers/connect \
            -Isrc/servers/command_server \
            -Isrc/servers/ack_server \
            -Isrc/servers/response_server \
            -Isrc/command_builder \
            -Isrc/packet_builder \
            -Isrc/tcp_client \
            -Isrc/frame_composer

TESTCPPFLAGS := -DTESTING -Itest/config \
				-Itest/integration/mock \
				-Itest/helpers/test_timestamp \
				-Itest/helpers \
				-Itest/tcp_client \
				-Itest/test_utils \
				-Itest/command_builder \
				-Itest/packet_builder
TESTCPPFLAGS += $(CPPFLAGS)

.PHONY: all clean test

all: $(TARGET)

test: $(TEST_TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(TEST_TARGET): $(TEST_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(TEST_BUILD_DIR)/%.o: $(TEST_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(TESTCPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(TEST_BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(TESTCPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)
	rm -rf $(TEST_BUILD_DIR)
	rm -rf $(BUILD_ROOT)

-include $(DEPFILES)
