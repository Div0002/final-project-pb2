#include "motion.h"

#include <errno.h>
#include <math.h>

int motion_init(struct motion_detector *detector, double threshold)
{
    if (!detector || !isfinite(threshold) || threshold <= 0.0) {
        errno = EINVAL;
        return -1;
    }

    *detector = (struct motion_detector){
        .threshold = threshold
    };

    return 0;
}

int motion_update(struct motion_detector *detector,
                  const struct accel_sample *sample,
                  uint64_t now_ms,
                  struct motion_result *result)
{
    if (!detector || !sample || !result ||
        !isfinite(detector->threshold) ||
        detector->threshold <= 0.0 ||
        !isfinite(sample->x) ||
        !isfinite(sample->y) ||
        !isfinite(sample->z)) {
        errno = EINVAL;
        return -1;
    }

    double delta = 0.0;

    if (detector->has_previous) {
        double dx = sample->x - detector->previous.x;
        double dy = sample->y - detector->previous.y;
        double dz = sample->z - detector->previous.z;

        delta = hypot(hypot(dx, dy), dz);

        if (!isfinite(delta)) {
            errno = ERANGE;
            return -1;
        }

        if (delta >= detector->threshold) {
            detector->last_motion_ms = now_ms;
            detector->has_motion = true;
        }
    }

    detector->previous = *sample;
    detector->has_previous = true;

    result->delta = delta;
    result->active = detector->has_motion &&
        now_ms >= detector->last_motion_ms &&
        now_ms - detector->last_motion_ms < MOTION_HOLD_MS;

    return 0;
}
