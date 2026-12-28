CC ?= gcc
BUILD_DIR ?= build/native

CPPFLAGS += -Iinclude -D_POSIX_C_SOURCE=200809L
CFLAGS ?= -O2 -g
CFLAGS += -std=c11 -Wall -Wextra -Wpedantic
LDLIBS += -lm

TARGET = $(BUILD_DIR)/pb2-motion
SOURCES = src/main.c src/accel.c src/motion.c src/led.c

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCES) include/accel.h include/motion.h include/led.h
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(SOURCES) $(LDLIBS)

clean:
	rm -f $(TARGET)
