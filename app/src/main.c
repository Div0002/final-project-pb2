#include "accel.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int main(int argc, char **argv)
{
    unsigned long count = 20;

    if (argc != 1) {
        if (argc != 3 || strcmp(argv[1], "--samples") != 0) {
            fprintf(stderr, "Usage: %s [--samples N]\n", argv[0]);
            return EXIT_FAILURE;
        }

        char *end;
        errno = 0;
        count = strtoul(argv[2], &end, 10);

        if (errno || end == argv[2] || *end != '\0' ||
            count == 0 || count > 10000) {
            fprintf(stderr, "Invalid sample count\n");
            return EXIT_FAILURE;
        }
    }

    const char *root = getenv("PB2_IIO_ROOT");
    if (!root)
        root = "/sys/bus/iio/devices";

    struct accel_device device;

    if (accel_init(&device, root) != 0) {
        perror("Accelerometer initialization");
        return EXIT_FAILURE;
    }

    printf("Sensor: %s\nScale: %.6f\n", device.path, device.scale);

    struct timespec deadline;

    if (clock_gettime(CLOCK_MONOTONIC, &deadline) != 0) {
        perror("Clock initialization");
        return EXIT_FAILURE;
    }

    for (unsigned long i = 0; i < count; ++i) {
        struct accel_sample sample;

        if (accel_read(&device, &sample) != 0) {
            perror("Accelerometer acquisition");
            return EXIT_FAILURE;
        }

        printf("%lu: raw=(%d, %d, %d) "
               "acceleration=(%.3f, %.3f, %.3f) m/s^2\n",
               i + 1, sample.raw_x, sample.raw_y, sample.raw_z,
               sample.x, sample.y, sample.z);
        fflush(stdout);

        if (i + 1 < count) {
            deadline.tv_nsec += 100000000L;

            if (deadline.tv_nsec >= 1000000000L) {
                ++deadline.tv_sec;
                deadline.tv_nsec -= 1000000000L;
            }

            int rc;
            do {
                rc = clock_nanosleep(CLOCK_MONOTONIC,
                                     TIMER_ABSTIME, &deadline, NULL);
            } while (rc == EINTR);

            if (rc != 0) {
                errno = rc;
                perror("Sampling timer");
                return EXIT_FAILURE;
            }
        }
    }

    return EXIT_SUCCESS;
}
