#include "sensor_worker.h"
#include "tcp_server.h"

#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define MAX_SAMPLES 10000

static void usage(const char *program)
{
    printf("Usage: %s [OPTIONS]\n", program);

    printf("  --samples N         Finite sensor-only test (1-10000)\n");
    printf("  --threshold VALUE   Motion threshold in m/s^2\n");
    printf("  --bind ADDRESS      TCP server IPv4 address\n");
    printf("  --port N            TCP server port (1-65535)\n");
    printf("  --no-server         Disable TCP server\n");
    printf("  Default: continuous monitoring with TCP server\n");
    printf("  Default TCP endpoint: %s:%d\n",
           TCP_DEFAULT_ADDRESS, TCP_DEFAULT_PORT);
    printf("  Stop with SIGINT or SIGTERM\n");
}

static void report_error(const char *operation, int rc)
{
    fprintf(stderr, "%s: %s\n", operation, strerror(rc));
}

static int parse_number(const char *value,
                        unsigned long maximum,
                        unsigned long *result)
{
    char *end;

    if (!isdigit((unsigned char)value[0]))
        return -1;

    errno = 0;

    unsigned long number = strtoul(value, &end, 10);

    if (errno || *end || number == 0 || number > maximum)
        return -1;

    *result = number;

    return 0;
}

int main(int argc, char **argv)
{
    struct monitor_state state;
    struct monitor_snapshot snapshot;

    pthread_t sensor_thread;
    pthread_t server_thread;
    sigset_t signals;

    unsigned long samples = 0;
    double threshold = MOTION_DEFAULT_THRESHOLD;

    const char *bind_address = TCP_DEFAULT_ADDRESS;
    uint16_t port = TCP_DEFAULT_PORT;

    bool no_server = false;
    bool server_started = false;
    bool join_failed = false;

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

            if (parse_number(argv[++i], MAX_SAMPLES, &samples))
                goto invalid_argument;

        } else if (!strcmp(argv[i], "--threshold") &&
                   i + 1 < argc) {

            const char *value = argv[++i];

            errno = 0;
            threshold = strtod(value, &end);

            if (errno || end == value || *end ||
                !isfinite(threshold) || threshold <= 0.0)
                goto invalid_argument;

        } else if (!strcmp(argv[i], "--bind") &&
                   i + 1 < argc) {

            bind_address = argv[++i];

        } else if (!strcmp(argv[i], "--port") &&
                   i + 1 < argc) {

            unsigned long number;

            if (parse_number(argv[++i], 65535, &number))
                goto invalid_argument;

            port = (uint16_t)number;

        } else if (!strcmp(argv[i], "--no-server")) {

            no_server = true;

        } else {
            goto invalid_argument;
        }
    }

    struct in_addr address;

    if (inet_pton(AF_INET, bind_address, &address) != 1 ||
        address.s_addr == htonl(INADDR_ANY))
        goto invalid_argument;

    bool enable_server = samples == 0 && !no_server;

    setvbuf(stdout, NULL, _IOLBF, 0);

    if (sigemptyset(&signals) ||
        sigaddset(&signals, SIGINT) ||
        sigaddset(&signals, SIGTERM)) {

        perror("Signal set initialization");
        return EXIT_FAILURE;
    }

    /* Both workers inherit the blocked termination signals. */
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

    struct sensor_worker_args sensor_args = {
        .state = &state,
        .iio_root = iio_root,
        .led_path = led_path,
        .sample_limit = samples,
        .threshold = threshold
    };

    struct tcp_server_args server_args = {
        .state = &state,
        .listen_fd = -1,
        .status = EXIT_SUCCESS
    };

    printf("PB2 Motion Monitoring\n");
    printf("Mode: %s\n", samples ? "FINITE" : "CONTINUOUS");

    if (enable_server) {
        server_args.listen_fd = tcp_server_open(bind_address, port);

        if (server_args.listen_fd < 0) {
            perror("TCP listener initialization");
            status = EXIT_FAILURE;
            goto cleanup;
        }

        printf("TCP listener: %s:%u\n",
               bind_address, (unsigned int)port);
    } else {
        printf("TCP server disabled\n");
    }

    rc = pthread_create(&sensor_thread, NULL,
                        sensor_worker, &sensor_args);

    if (rc) {
        report_error("Sensor thread creation", rc);

        if (server_args.listen_fd >= 0)
            close(server_args.listen_fd);

        status = EXIT_FAILURE;
        goto cleanup;
    }

    printf("Main: sensor thread created\n");

    if (enable_server) {
        rc = pthread_create(&server_thread, NULL,
                            tcp_server_worker, &server_args);

        if (rc) {
            report_error("TCP server thread creation", rc);
            close(server_args.listen_fd);
            status = EXIT_FAILURE;
            goto stop_workers;
        }

        server_started = true;
        printf("Main: TCP server thread created\n");
    }

    for (;;) {
        struct timespec timeout = {0, 100000000L};

        rc = monitor_get(&state, &snapshot);

        if (rc) {
            report_error("Shared state read", rc);
            status = EXIT_FAILURE;
            break;
        }

        if (snapshot.worker_done || snapshot.stop_requested)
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

stop_workers:
    rc = monitor_request_stop(&state);

    if (rc) {
        report_error("Worker stop request", rc);
        status = EXIT_FAILURE;
    }

    rc = pthread_join(sensor_thread, NULL);

    if (rc) {
        report_error("Sensor thread join", rc);
        join_failed = true;
    } else {
        printf("Main: sensor thread joined\n");
    }

    if (server_started) {
        rc = pthread_join(server_thread, NULL);

        if (rc) {
            report_error("TCP server thread join", rc);
            join_failed = true;
        } else {
            printf("Main: TCP server thread joined\n");

            if (server_args.status != EXIT_SUCCESS)
                status = EXIT_FAILURE;
        }
    }

    /* Never destroy shared state if a worker may still be running. */
    if (join_failed)
        return EXIT_FAILURE;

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

cleanup:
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
