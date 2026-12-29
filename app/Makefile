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
          src/sensor_worker.c \
          src/protocol.c \
          src/tcp_server.c

HEADERS = $(wildcard include/*.h)

TEST_TARGET = $(BUILD_DIR)/pb2-unit-tests

TEST_SOURCES = tests/unit_tests.c \
               src/accel.c \
               src/motion.c \
               src/led.c \
               src/monitor_state.c \
               src/protocol.c

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -pthread $(LDFLAGS) -o $@ $(SOURCES) $(LDLIBS)

test: $(TEST_TARGET) $(TARGET)
	$(TEST_TARGET)
	python3 tests/test_lifecycle.py "$(TARGET)"
	python3 tests/test_tcp.py "$(TARGET)"

$(TEST_TARGET): $(TEST_SOURCES) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -pthread $(LDFLAGS) -o $@ $(TEST_SOURCES) $(LDLIBS)

clean:
	rm -f $(TARGET) $(TEST_TARGET)
