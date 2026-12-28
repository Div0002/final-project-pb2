#ifndef MONITOR_STATE_H
#define MONITOR_STATE_H

#include "accel.h"
#include "motion.h"

#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>

enum monitor_status {
    MONITOR_NO_DATA = 0,
    MONITOR_OK,
    MONITOR_DEVICE_ERROR
};

struct monitor_snapshot {
    enum monitor_status status;
    uint64_t sequence;
    uint64_t monotonic_ms;
    struct accel_sample sample;
    struct motion_result motion;

    bool stop_requested;
    bool worker_done;
    int worker_status;
};

struct monitor_state {
    pthread_mutex_t mutex;
    struct monitor_snapshot snapshot;
};

int monitor_init(struct monitor_state *state);

int monitor_destroy(struct monitor_state *state);

int monitor_publish(struct monitor_state *state,
                    const struct accel_sample *sample,
                    const struct motion_result *motion,
                    uint64_t monotonic_ms);

int monitor_get(struct monitor_state *state,
                struct monitor_snapshot *snapshot);

int monitor_mark_error(struct monitor_state *state);

int monitor_request_stop(struct monitor_state *state);

int monitor_finish(struct monitor_state *state, int status);

#endif
