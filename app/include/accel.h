#ifndef ACCEL_H
#define ACCEL_H

#include <limits.h>

struct accel_device {
    char path[PATH_MAX];
    double scale;
};

struct accel_sample {
    int raw_x;
    int raw_y;
    int raw_z;
    double x;
    double y;
    double z;
};

int accel_init(struct accel_device *device, const char *iio_root);
int accel_read(const struct accel_device *device,
               struct accel_sample *sample);
int accel_convert_raw(int raw, double scale, double *value);

#endif
