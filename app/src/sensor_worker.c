#include "sensor_worker.h"
#include "led.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void advance_deadline(struct timespec *deadline)
{
    deadline->tv_nsec += SENSOR_PERIOD_MS * 1000000L;

    if (deadline->tv_nsec >= 1000000000L) {
        deadline->tv_sec++;
        deadline->tv_nsec -= 1000000000L;
    }
}

static void report_error(const char *operation, int rc)
{
    fprintf(stderr, "%s: %s\n", operation, strerror(rc));
}

void *sensor_worker(void *arg)
{
    const struct sensor_worker_args *args = arg;

    struct accel_device sensor;
    struct accel_sample sample;
    struct motion_detector detector;
    struct motion_result motion;
    struct led_device led;
    struct monitor_snapshot snapshot;
    struct timespec deadline;
    struct timespec now;

    uint64_t count = 0;
    bool led_ready = false;
    bool previous_active = false;

    int status = EXIT_SUCCESS;
    int rc;

    if (motion_init(&detector, args->threshold)) {
        perror("Motion initialization");
        goto hardware_error;
    }

    if (led_init(&led, args->led_path)) {
        perror("LED initialization");
        goto hardware_error;
    }

    led_ready = true;

    if (accel_init(&sensor, args->iio_root)) {
        perror("Accelerometer initialization");
        goto hardware_error;
    }

    printf("Sensor: %s\n", sensor.path);
    printf("Scale: %.6f\n", sensor.scale);
    printf("Threshold: %.3f m/s^2\n", args->threshold);
    printf("Sampling period: %u ms\n", SENSOR_PERIOD_MS);
    printf("Sensor worker started\n");

    if (clock_gettime(CLOCK_MONOTONIC, &deadline)) {
        perror("Clock initialization");
        goto hardware_error;
    }

    while (args->sample_limit == 0 ||
           count < args->sample_limit) {

        rc = monitor_get(args->state, &snapshot);

        if (rc) {
            report_error("Shared state read", rc);
            goto hardware_error;
        }

        if (snapshot.stop_requested)
            break;

        if (accel_read(&sensor, &sample)) {
            perror("Accelerometer acquisition");
            goto hardware_error;
        }

        if (clock_gettime(CLOCK_MONOTONIC, &now)) {
            perror("Monotonic clock");
            goto hardware_error;
        }

        uint64_t now_ms =
            (uint64_t)now.tv_sec * 1000U +
            (uint64_t)now.tv_nsec / 1000000U;

        if (motion_update(&detector, &sample, now_ms, &motion)) {
            perror("Motion detection");
            goto hardware_error;
        }

        enum led_state state =
            motion.active ? LED_MOTION : LED_STATIONARY;

        if (led_set_state(&led, state)) {
            perror("RGB LED control");
            goto hardware_error;
        }

        rc = monitor_publish(args->state,
                             &sample, &motion, now_ms);

        if (rc) {
            report_error("Measurement publication", rc);
            goto hardware_error;
        }

        count++;

        if (args->sample_limit != 0 ||
            count == 1 ||
            motion.active != previous_active) {

            printf("%" PRIu64 ": X=%7.3f Y=%7.3f Z=%7.3f "
                   "delta=%6.3f motion=%d LED=%s\n",
                   count, sample.x, sample.y, sample.z,
                   motion.delta, motion.active ? 1 : 0,
                   motion.active ? "BLUE" : "GREEN");
        }

        previous_active = motion.active;

        if (args->sample_limit != 0 &&
            count >= args->sample_limit)
            break;

        advance_deadline(&deadline);

        if (clock_gettime(CLOCK_MONOTONIC, &now)) {
            perror("Monotonic clock");
            goto hardware_error;
        }

        /* Avoid bursts of samples after a scheduling overrun. */
        if (deadline.tv_sec < now.tv_sec ||
            (deadline.tv_sec == now.tv_sec &&
             deadline.tv_nsec <= now.tv_nsec)) {

            deadline = now;
            advance_deadline(&deadline);
        }

        do {
            rc = clock_nanosleep(CLOCK_MONOTONIC,
                                 TIMER_ABSTIME,
                                 &deadline, NULL);
        } while (rc == EINTR);

        if (rc) {
            report_error("Sampling timer", rc);
            goto hardware_error;
        }
    }

    goto cleanup;

hardware_error:
    status = EXIT_FAILURE;
    fprintf(stderr, "Hardware error detected\n");

    rc = monitor_mark_error(args->state);

    if (rc)
        report_error("Error publication", rc);

    if (led_ready && led_set_state(&led, LED_ERROR) == 0) {
        struct timespec delay = {2, 0};

        printf("LED=RED\n");
        nanosleep(&delay, NULL);
    }

cleanup:
    if (led_ready) {
        if (led_set_state(&led, LED_OFF)) {
            perror("LED shutdown");
            status = EXIT_FAILURE;

            rc = monitor_mark_error(args->state);

            if (rc)
                report_error("Error publication", rc);
        } else {
            printf("LED=OFF\n");
        }
    }

    printf("Sensor worker stopped: %" PRIu64 " samples\n", count);

    rc = monitor_finish(args->state, status);

    if (rc)
        report_error("Worker completion", rc);

    return NULL;
}
