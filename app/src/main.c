#include "accel.h"
#include "motion.h"
#include "led.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SAMPLE_PERIOD_MS 100
#define DEFAULT_SAMPLES 20
#define MAX_SAMPLES 10000

static volatile sig_atomic_t stop_requested = 0;

static void handle_signal(int sig)
{
    (void)sig;
    stop_requested = 1;
}

static void usage(const char *program)
{
    printf("Usage: %s [--samples N] [--threshold VALUE]\n", program);
    printf("  --samples N         Number of samples (1-10000)\n");
    printf("  --threshold VALUE   Motion threshold in m/s^2\n");
}

int main(int argc, char **argv)
{
    struct accel_device sensor;
    struct accel_sample sample;
    struct motion_detector detector;
    struct motion_result motion;
    struct led_device led;
    struct timespec deadline;
    struct timespec now;
    struct sigaction action = {0};

    unsigned long samples = DEFAULT_SAMPLES;
    double threshold = MOTION_DEFAULT_THRESHOLD;
    int status = EXIT_SUCCESS;

    const char *iio_root = getenv("PB2_IIO_ROOT");
    const char *led_path = getenv("PB2_LED_PATH");

    if (!iio_root)
        iio_root = "/sys/bus/iio/devices";

    if (!led_path)
        led_path = "/sys/class/leds/rgb:";

    for (int i = 1; i < argc; i++) {
        char *end;

        if (!strcmp(argv[i], "--help")) {
            usage(argv[0]);
            return EXIT_SUCCESS;
        }

        if (!strcmp(argv[i], "--samples") && i + 1 < argc) {
            const char *value = argv[++i];

            if (!isdigit((unsigned char)value[0]))
                goto invalid_argument;

            errno = 0;
            samples = strtoul(value, &end, 10);

            if (errno || *end || samples == 0 ||
                samples > MAX_SAMPLES)
                goto invalid_argument;

        } else if (!strcmp(argv[i], "--threshold") &&
                   i + 1 < argc) {
            const char *value = argv[++i];

            errno = 0;
            threshold = strtod(value, &end);

            if (errno || end == value || *end ||
                !isfinite(threshold) || threshold <= 0.0)
                goto invalid_argument;

        } else {
            goto invalid_argument;
        }
    }

    setvbuf(stdout, NULL, _IOLBF, 0);

    action.sa_handler = handle_signal;
    sigemptyset(&action.sa_mask);

    if (sigaction(SIGINT, &action, NULL) ||
        sigaction(SIGTERM, &action, NULL)) {
        perror("Signal configuration");
        return EXIT_FAILURE;
    }

    if (motion_init(&detector, threshold)) {
        perror("Motion initialization");
        return EXIT_FAILURE;
    }

    if (led_init(&led, led_path)) {
        perror("LED initialization");
        return EXIT_FAILURE;
    }

    if (accel_init(&sensor, iio_root)) {
        perror("Accelerometer initialization");
        goto hardware_error;
    }

    printf("Sensor: %s\n", sensor.path);
    printf("Scale: %.6f\n", sensor.scale);
    printf("Threshold: %.3f m/s^2\n", threshold);
    printf("Sampling period: %d ms\n", SAMPLE_PERIOD_MS);

    if (clock_gettime(CLOCK_MONOTONIC, &deadline)) {
        perror("Clock initialization");
        goto hardware_error;
    }

    for (unsigned long i = 0;
         i < samples && !stop_requested; i++) {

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

        printf("%lu: X=%7.3f Y=%7.3f Z=%7.3f "
               "delta=%6.3f motion=%d LED=%s\n",
               i + 1, sample.x, sample.y, sample.z,
               motion.delta, motion.active ? 1 : 0,
               motion.active ? "BLUE" : "GREEN");

        if (i + 1 == samples || stop_requested)
            break;

        deadline.tv_nsec += SAMPLE_PERIOD_MS * 1000000L;

        if (deadline.tv_nsec >= 1000000000L) {
            deadline.tv_sec++;
            deadline.tv_nsec -= 1000000000L;
        }

        int rc;

        do {
            rc = clock_nanosleep(CLOCK_MONOTONIC,
                                 TIMER_ABSTIME,
                                 &deadline, NULL);
        } while (rc == EINTR && !stop_requested);

        if (rc && rc != EINTR) {
            errno = rc;
            perror("Sampling timer");
            goto hardware_error;
        }
    }

    goto cleanup;

hardware_error:
    status = EXIT_FAILURE;
    fprintf(stderr, "Hardware error detected\n");

    if (led_set_state(&led, LED_ERROR) == 0) {
        struct timespec delay = {2, 0};
        printf("LED=RED\n");
        nanosleep(&delay, NULL);
    } else {
        perror("Error indication");
    }

cleanup:
    if (led_set_state(&led, LED_OFF)) {
        perror("LED shutdown");
        status = EXIT_FAILURE;
    } else {
        printf("LED=OFF\n");
    }

    return status;

invalid_argument:
    fprintf(stderr, "Invalid command-line argument\n");
    usage(argv[0]);
    return EXIT_FAILURE;
}
