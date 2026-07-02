CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Werror -pedantic -Iinclude -O2
DBGFLAGS := -std=c11 -Wall -Wextra -Werror -pedantic -Iinclude -O0 -g
BUILD_DIR := build
SRC_DIR := src
TEST_DIR := tests

CORE_SRCS := \
	$(SRC_DIR)/controller.c \
	$(SRC_DIR)/event_log.c \
	$(SRC_DIR)/filter.c \
	$(SRC_DIR)/hal.c \
	$(SRC_DIR)/sim.c

DEMO_SRCS := $(CORE_SRCS) $(SRC_DIR)/main.c
TEST_SRCS := $(CORE_SRCS) $(TEST_DIR)/test_controller.c

DEMO_BIN := $(BUILD_DIR)/tank_demo
TEST_BIN := $(BUILD_DIR)/tank_tests

.PHONY: all demo test run clean

all: demo test

demo: $(DEMO_BIN)

test: $(TEST_BIN)
	$(TEST_BIN)

run: $(DEMO_BIN)
	$(DEMO_BIN)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(DEMO_BIN): $(DEMO_SRCS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(DEMO_SRCS) -o $@

$(TEST_BIN): $(TEST_SRCS) | $(BUILD_DIR)
	$(CC) $(DBGFLAGS) $(TEST_SRCS) -o $@

clean:
	rm -rf $(BUILD_DIR)
