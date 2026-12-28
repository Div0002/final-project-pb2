#include "sensor_worker.h"

#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_SAMPLES 10000

static void usage(const char *program)
{
    printf("Usage: %s [--samples N] [--threshold VALUE]\n", program);
    printf("  --samples N         Finite test mode (1-10000)\n");
    printf("  --threshold VALUE   Motion threshold in m/s^2\n");
    printf("  Default: continuous monitoring\n");
    printf("  Stop with SIGINT or SIGTERM\n");
}

static void report_error(const char *operation, int rc)
{
    fprintf(stderr, "%s: %s\n", operation, strerror(rc));
}

int main(int argc, char **argv)
{
    struct monitor_state state;
    struct monitor_snapshot snapshot;
    pthread_t worker;
    sigset_t signals;

    unsigned long samples = 0;
    double threshold = MOTION_DEFAULT_THRESHOLD;
    int status = EXIT_SUCCESS;
    int rc;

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

    /*
     * Block termination signals before creating worker threads.
     * Workers inherit this signal mask.
     */
    if (sigemptyset(&signals) ||
        sigaddset(&signals, SIGINT) ||
        sigaddset(&signals, SIGTERM)) {

        perror("Signal set initialization");
        return EXIT_FAILURE;
    }

    rc = pthread_sigmask(SIG_BLOCK, &signals, NULL);

    if (rc) {
        report_error("Signal mask configuration", rc);
        return EXIT_FAILURE;
    }

    rc = monitor_init(&state);

    if (rc) {
        report_error("Shared state initialization", rc);
        return EXIT_FAILURE;
    }

    struct sensor_worker_args args = {
        .state = &state,
        .iio_root = iio_root,
        .led_path = led_path,
        .sample_limit = samples,
        .threshold = threshold
    };

    printf("PB2 Motion Monitoring\n");
    printf("Mode: %s\n", samples ? "FINITE" : "CONTINUOUS");

    rc = pthread_create(&worker, NULL, sensor_worker, &args);

    if (rc) {
        report_error("Sensor thread creation", rc);
        monitor_destroy(&state);
        return EXIT_FAILURE;
    }

    printf("Main: sensor thread created\n");

    for (;;) {
        struct timespec timeout = {0, 100000000L};

        rc = monitor_get(&state, &snapshot);

        if (rc) {
            report_error("Shared state read", rc);
            status = EXIT_FAILURE;
            break;
        }

        if (snapshot.worker_done)
            break;

        int sig = sigtimedwait(&signals, NULL, &timeout);

        if (sig == SIGINT || sig == SIGTERM) {
            printf("Main: shutdown requested (%s)\n",
                   sig == SIGINT ? "SIGINT" : "SIGTERM");
            break;
        }

        if (sig == -1 && errno != EAGAIN && errno != EINTR) {
            perror("Signal wait");
            status = EXIT_FAILURE;
            break;
        }
    }

    rc = monitor_request_stop(&state);

    if (rc) {
        report_error("Worker stop request", rc);
        status = EXIT_FAILURE;
    }

    rc = pthread_join(worker, NULL);

    if (rc) {
        report_error("Sensor thread join", rc);
        return EXIT_FAILURE;
    }

    printf("Main: sensor thread joined\n");

    rc = monitor_get(&state, &snapshot);

    if (rc) {
        report_error("Final shared state read", rc);
        status = EXIT_FAILURE;
    } else {
        printf("Published measurements: %" PRIu64 "\n",
               snapshot.sequence);

        if (!snapshot.worker_done ||
            snapshot.worker_status != EXIT_SUCCESS)
            status = EXIT_FAILURE;
    }

    rc = monitor_destroy(&state);

    if (rc) {
        report_error("Shared state destruction", rc);
        status = EXIT_FAILURE;
    }

    printf("Application exit status: %d\n", status);

    return status;

invalid_argument:
    fprintf(stderr, "Invalid command-line argument\n");
    usage(argv[0]);
    return EXIT_FAILURE;
}
