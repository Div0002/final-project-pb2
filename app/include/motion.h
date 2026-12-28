#ifndef MOTION_H
#define MOTION_H

#include "accel.h"
#include <stdbool.h>
#include <stdint.h>

#define MOTION_DEFAULT_THRESHOLD 1.0
#define MOTION_HOLD_MS 1000U

struct motion_detector {
    double threshold;
    struct accel_sample previous;
    bool has_previous;
    bool has_motion;
    uint64_t last_motion_ms;
};

struct motion_result {
    double delta;
    bool active;
};

int motion_init(struct motion_detector *detector, double threshold);

int motion_update(struct motion_detector *detector,
                  const struct accel_sample *sample,
                  uint64_t now_ms,
                  struct motion_result *result);

#endif
