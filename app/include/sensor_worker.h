#ifndef SENSOR_WORKER_H
#define SENSOR_WORKER_H

#include "monitor_state.h"

#define SENSOR_PERIOD_MS 100U

struct sensor_worker_args {
    struct monitor_state *state;
    const char *iio_root;
    const char *led_path;
    unsigned long sample_limit;
    double threshold;
};

void *sensor_worker(void *arg);

#endif
