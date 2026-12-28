#include "monitor_state.h"

#include <errno.h>

int monitor_init(struct monitor_state *state)
{
    if (!state)
        return EINVAL;

    *state = (struct monitor_state){0};

    return pthread_mutex_init(&state->mutex, NULL);
}

int monitor_destroy(struct monitor_state *state)
{
    if (!state)
        return EINVAL;

    return pthread_mutex_destroy(&state->mutex);
}

int monitor_publish(struct monitor_state *state,
                    const struct accel_sample *sample,
                    const struct motion_result *motion,
                    uint64_t monotonic_ms)
{
    if (!state || !sample || !motion)
        return EINVAL;

    int rc = pthread_mutex_lock(&state->mutex);

    if (rc)
        return rc;

    state->snapshot.sample = *sample;
    state->snapshot.motion = *motion;
    state->snapshot.monotonic_ms = monotonic_ms;
    state->snapshot.sequence++;
    state->snapshot.status = MONITOR_OK;

    return pthread_mutex_unlock(&state->mutex);
}

int monitor_get(struct monitor_state *state,
                struct monitor_snapshot *snapshot)
{
    if (!state || !snapshot)
        return EINVAL;

    int rc = pthread_mutex_lock(&state->mutex);

    if (rc)
        return rc;

    *snapshot = state->snapshot;

    return pthread_mutex_unlock(&state->mutex);
}

int monitor_mark_error(struct monitor_state *state)
{
    if (!state)
        return EINVAL;

    int rc = pthread_mutex_lock(&state->mutex);

    if (rc)
        return rc;

    state->snapshot.status = MONITOR_DEVICE_ERROR;

    return pthread_mutex_unlock(&state->mutex);
}

int monitor_request_stop(struct monitor_state *state)
{
    if (!state)
        return EINVAL;

    int rc = pthread_mutex_lock(&state->mutex);

    if (rc)
        return rc;

    state->snapshot.stop_requested = true;

    return pthread_mutex_unlock(&state->mutex);
}

int monitor_finish(struct monitor_state *state, int status)
{
    if (!state)
        return EINVAL;

    int rc = pthread_mutex_lock(&state->mutex);

    if (rc)
        return rc;

    state->snapshot.worker_status = status;
    state->snapshot.worker_done = true;

    return pthread_mutex_unlock(&state->mutex);
}
