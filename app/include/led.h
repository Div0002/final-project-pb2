#ifndef LED_H
#define LED_H

#include <limits.h>

enum led_state {
    LED_UNKNOWN = -1,
    LED_OFF = 0,
    LED_STATIONARY,
    LED_MOTION,
    LED_ERROR
};

struct led_device {
    char path[PATH_MAX];
    int max_brightness;
    int channel_blue;
    int channel_green;
    int channel_red;
    enum led_state current_state;
};

int led_init(struct led_device *device, const char *path);

int led_set_state(struct led_device *device,
                  enum led_state state);

#endif
