CC ?= gcc
BUILD_DIR ?= build/native

CPPFLAGS += -Iinclude -D_POSIX_C_SOURCE=200809L
CFLAGS ?= -O2 -g
CFLAGS += -std=c11 -Wall -Wextra -Wpedantic
LDLIBS += -lm

TARGET = $(BUILD_DIR)/pb2-motion

SOURCES = src/main.c \
          src/accel.c \
          src/motion.c \
          src/led.c \
          src/monitor_state.c \
          src/sensor_worker.c

HEADERS = $(wildcard include/*.h)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -pthread $(LDFLAGS) -o $@ $(SOURCES) $(LDLIBS)

clean:
	rm -f $(TARGET) $(TEST_TARGET)

TEST_TARGET = $(BUILD_DIR)/pb2-unit-tests

TEST_SOURCES = tests/unit_tests.c \
               src/accel.c \
               src/motion.c \
               src/led.c \
               src/monitor_state.c

.PHONY: test

test: $(TEST_TARGET) $(TARGET)
	$(TEST_TARGET)
	python3 tests/test_lifecycle.py "$(TARGET)"

$(TEST_TARGET): $(TEST_SOURCES) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -pthread $(LDFLAGS) -o $@ $(TEST_SOURCES) $(LDLIBS)
