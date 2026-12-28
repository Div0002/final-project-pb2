#include "led.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int attribute_path(char *buffer, size_t size,
                          const char *path, const char *name)
{
    int n = snprintf(buffer, size, "%s/%s", path, name);

    if (n < 0 || (size_t)n >= size) {
        errno = ENAMETOOLONG;
        return -1;
    }

    return 0;
}

static int read_attribute(const char *path, const char *name,
                          char *buffer, size_t size)
{
    char filename[PATH_MAX];

    if (attribute_path(filename, sizeof(filename), path, name))
        return -1;

    FILE *file = fopen(filename, "r");

    if (!file)
        return -1;

    if (!fgets(buffer, size, file)) {
        int saved = ferror(file) ? EIO : EINVAL;
        fclose(file);
        errno = saved;
        return -1;
    }

    if (!strchr(buffer, '\n') && !feof(file)) {
        fclose(file);
        errno = EOVERFLOW;
        return -1;
    }

    return fclose(file);
}

static int write_attribute(const char *path, const char *name,
                           const char *value)
{
    char filename[PATH_MAX];

    if (attribute_path(filename, sizeof(filename), path, name))
        return -1;

    FILE *file = fopen(filename, "w");

    if (!file)
        return -1;

    if (fputs(value, file) == EOF) {
        int saved = errno;
        fclose(file);
        errno = saved;
        return -1;
    }

    return fclose(file);
}

int led_init(struct led_device *device, const char *path)
{
    char buffer[1024];
    char colors[3][16];
    char extra;
    char *end;
    long maximum;

    if (!device || !path || !*path) {
        errno = EINVAL;
        return -1;
    }

    if (strlen(path) >= sizeof(device->path)) {
        errno = ENAMETOOLONG;
        return -1;
    }

    memset(device, 0, sizeof(*device));
    strcpy(device->path, path);

    device->channel_blue = -1;
    device->channel_green = -1;
    device->channel_red = -1;
    device->current_state = LED_UNKNOWN;

    if (read_attribute(path, "multi_index",
                       buffer, sizeof(buffer)))
        return -1;

    if (sscanf(buffer, "%15s %15s %15s %c",
               colors[0], colors[1], colors[2], &extra) != 3) {
        errno = EINVAL;
        return -1;
    }

    for (int i = 0; i < 3; i++) {
        if (!strcmp(colors[i], "blue"))
            device->channel_blue = i;
        else if (!strcmp(colors[i], "green"))
            device->channel_green = i;
        else if (!strcmp(colors[i], "red"))
            device->channel_red = i;
    }

    if (device->channel_blue < 0 ||
        device->channel_green < 0 ||
        device->channel_red < 0) {
        errno = EINVAL;
        return -1;
    }

    if (read_attribute(path, "max_brightness",
                       buffer, sizeof(buffer)))
        return -1;

    errno = 0;
    maximum = strtol(buffer, &end, 10);

    if (errno || end == buffer ||
        maximum <= 0 || maximum > INT_MAX) {
        errno = EINVAL;
        return -1;
    }

    while (isspace((unsigned char)*end))
        end++;

    if (*end) {
        errno = EINVAL;
        return -1;
    }

    device->max_brightness = (int)maximum;

    if (read_attribute(path, "trigger",
                       buffer, sizeof(buffer)))
        return -1;

    if (!strstr(buffer, "[none]")) {
        errno = EBUSY;
        return -1;
    }

    return led_set_state(device, LED_OFF);
}

int led_set_state(struct led_device *device,
                  enum led_state state)
{
    int channels[3] = {0, 0, 0};
    char buffer[128];

    if (!device || state < LED_OFF || state > LED_ERROR ||
        device->max_brightness <= 0 ||
        device->channel_blue < 0 || device->channel_blue > 2 ||
        device->channel_green < 0 || device->channel_green > 2 ||
        device->channel_red < 0 || device->channel_red > 2) {
        errno = EINVAL;
        return -1;
    }

    if (device->current_state == state)
        return 0;

    device->current_state = LED_UNKNOWN;

    if (state == LED_OFF) {
        if (write_attribute(device->path, "brightness", "0\n"))
            return -1;
    } else {
        switch (state) {
        case LED_STATIONARY:
            channels[device->channel_green] = device->max_brightness;
            break;

        case LED_MOTION:
            channels[device->channel_blue] = device->max_brightness;
            break;

        case LED_ERROR:
            channels[device->channel_red] = device->max_brightness;
            break;

        default:
            errno = EINVAL;
            return -1;
        }

        snprintf(buffer, sizeof(buffer), "%d %d %d\n",
                 channels[0], channels[1], channels[2]);

        if (write_attribute(device->path, "multi_intensity", buffer))
            return -1;

        snprintf(buffer, sizeof(buffer), "%d\n",
                 device->max_brightness / 2 +
                 device->max_brightness % 2);

        if (write_attribute(device->path, "brightness", buffer))
            return -1;
    }

    device->current_state = state;
    return 0;
}
