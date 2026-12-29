#include "accel.h"
#include "motion.h"
#include "led.h"
#include "monitor_state.h"
#include "protocol.h"

#include <errno.h>
#include <math.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define CHECK(condition)                                      \
    do {                                                      \
        if (!(condition)) {                                   \
            fprintf(stderr, "FAIL: %s:%d: %s\n",              \
                    __FILE__, __LINE__, #condition);           \
            exit(EXIT_FAILURE);                               \
        }                                                     \
    } while (0)

#define TEST_ITERATIONS 10000

static void join_path(char *path, size_t size,
                      const char *dir, const char *name)
{
    int n = snprintf(path, size, "%s/%s", dir, name);
    CHECK(n >= 0 && (size_t)n < size);
}

static void write_file(const char *dir, const char *name,
                       const char *value)
{
    char path[PATH_MAX];

    join_path(path, sizeof(path), dir, name);

    FILE *file = fopen(path, "w");

    CHECK(file != NULL);
    CHECK(fputs(value, file) != EOF);
    CHECK(fclose(file) == 0);
}

static void expect_file(const char *dir, const char *name,
                        const char *expected)
{
    char path[PATH_MAX];
    char buffer[256];

    join_path(path, sizeof(path), dir, name);

    FILE *file = fopen(path, "r");

    CHECK(file != NULL);
    CHECK(fgets(buffer, sizeof(buffer), file) != NULL);
    CHECK(fclose(file) == 0);
    CHECK(strcmp(buffer, expected) == 0);
}

static void remove_file(const char *dir, const char *name)
{
    char path[PATH_MAX];

    join_path(path, sizeof(path), dir, name);

    CHECK(unlink(path) == 0);
}

static void test_accelerometer(void)
{
    char temporary[] = "/tmp/pb2-accel-XXXXXX";
    char device_path[PATH_MAX];

    struct accel_device device;
    struct accel_sample sample;
    double converted;

    CHECK(accel_convert_raw(100, 0.038307, &converted) == 0);
    CHECK(fabs(converted - 3.8307) < 0.000001);

    CHECK(accel_convert_raw(-100, 0.038307, &converted) == 0);
    CHECK(fabs(converted + 3.8307) < 0.000001);

    CHECK(accel_convert_raw(1, NAN, &converted) != 0);

    CHECK(mkdtemp(temporary) != NULL);

    join_path(device_path, sizeof(device_path),
              temporary, "iio:device7");

    CHECK(mkdir(device_path, 0700) == 0);

    write_file(device_path, "name", "mma8453\n");
    write_file(device_path, "in_accel_scale", "0.038307\n");
    write_file(device_path, "in_accel_x_raw", "2\n");
    write_file(device_path, "in_accel_y_raw", "-5\n");
    write_file(device_path, "in_accel_z_raw", "262\n");

    CHECK(accel_init(&device, temporary) == 0);
    CHECK(accel_read(&device, &sample) == 0);

    CHECK(sample.raw_x == 2);
    CHECK(sample.raw_y == -5);
    CHECK(sample.raw_z == 262);

    CHECK(fabs(sample.x - 0.076614) < 0.000001);
    CHECK(fabs(sample.y + 0.191535) < 0.000001);
    CHECK(fabs(sample.z - 10.036434) < 0.000001);

    write_file(device_path, "in_accel_x_raw", "invalid\n");
    CHECK(accel_read(&device, &sample) != 0);

    write_file(device_path, "in_accel_scale", "nan\n");
    CHECK(accel_init(&device, temporary) != 0);

    remove_file(device_path, "name");
    remove_file(device_path, "in_accel_scale");
    remove_file(device_path, "in_accel_x_raw");
    remove_file(device_path, "in_accel_y_raw");
    remove_file(device_path, "in_accel_z_raw");

    CHECK(rmdir(device_path) == 0);
    CHECK(rmdir(temporary) == 0);

    puts("PASS: Accelerometer acquisition and conversion");
}

static void test_motion(void)
{
    struct motion_detector detector;
    struct motion_result result;
    struct accel_sample sample = {0};

    CHECK(motion_init(&detector, 0.0) != 0);
    CHECK(motion_init(&detector, NAN) != 0);
    CHECK(motion_init(&detector, 1.0) == 0);

    CHECK(motion_update(&detector, &sample, 0, &result) == 0);
    CHECK(!result.active);
    CHECK(result.delta == 0.0);

    sample.x = 0.5;

    CHECK(motion_update(&detector, &sample, 100, &result) == 0);
    CHECK(!result.active);

    sample.x = 1.5;

    CHECK(motion_update(&detector, &sample, 200, &result) == 0);
    CHECK(result.active);
    CHECK(result.delta == 1.0);

    CHECK(motion_update(&detector, &sample, 1199, &result) == 0);
    CHECK(result.active);

    CHECK(motion_update(&detector, &sample, 1200, &result) == 0);
    CHECK(!result.active);

    sample.x = 3.0;

    CHECK(motion_update(&detector, &sample, 1300, &result) == 0);
    CHECK(result.active);

    sample.x = 5.0;

    CHECK(motion_update(&detector, &sample, 1800, &result) == 0);
    CHECK(result.active);

    CHECK(motion_update(&detector, &sample, 2799, &result) == 0);
    CHECK(result.active);

    CHECK(motion_update(&detector, &sample, 2800, &result) == 0);
    CHECK(!result.active);

    sample.x = NAN;

    CHECK(motion_update(&detector, &sample, 2900, &result) != 0);

    puts("PASS: Motion threshold, hold time and retriggering");
}

static void test_led(void)
{
    char temporary[] = "/tmp/pb2-led-XXXXXX";
    struct led_device led;

    CHECK(mkdtemp(temporary) != NULL);

    /* Deliberately different order from the physical PB2. */
    write_file(temporary, "multi_index", "red blue green\n");
    write_file(temporary, "max_brightness", "255\n");
    write_file(temporary, "trigger", "[none] timer\n");
    write_file(temporary, "brightness", "255\n");
    write_file(temporary, "multi_intensity", "0 0 0\n");

    CHECK(led_init(&led, temporary) == 0);
    expect_file(temporary, "brightness", "0\n");

    CHECK(led_set_state(&led, LED_STATIONARY) == 0);
    expect_file(temporary, "multi_intensity", "0 0 255\n");
    expect_file(temporary, "brightness", "128\n");

    CHECK(led_set_state(&led, LED_MOTION) == 0);
    expect_file(temporary, "multi_intensity", "0 255 0\n");

    CHECK(led_set_state(&led, LED_ERROR) == 0);
    expect_file(temporary, "multi_intensity", "255 0 0\n");

    CHECK(led_set_state(&led, LED_OFF) == 0);
    expect_file(temporary, "brightness", "0\n");

    write_file(temporary, "trigger", "none [timer]\n");
    CHECK(led_init(&led, temporary) != 0);

    remove_file(temporary, "multi_index");
    remove_file(temporary, "max_brightness");
    remove_file(temporary, "trigger");
    remove_file(temporary, "brightness");
    remove_file(temporary, "multi_intensity");

    CHECK(rmdir(temporary) == 0);

    puts("PASS: RGB channel mapping and LED states");
}

static void *test_writer(void *argument)
{
    struct monitor_state *state = argument;

    for (int i = 1; i <= TEST_ITERATIONS; i++) {
        struct accel_sample sample = {
            .raw_x = i,
            .x = (double)i,
            .y = -(double)i,
            .z = 42.0
        };

        struct motion_result result = {
            .delta = (double)i,
            .active = (i % 2) != 0
        };

        CHECK(monitor_publish(state, &sample, &result,
                              (uint64_t)i * 100U) == 0);

        if (i % 100 == 0)
            sched_yield();
    }

    CHECK(monitor_finish(state, 0) == 0);

    return NULL;
}

static void test_shared_state(void)
{
    struct monitor_state state;
    struct monitor_snapshot snapshot;
    pthread_t writer;
    uint64_t previous_sequence = 0;

    CHECK(monitor_init(&state) == 0);
    CHECK(monitor_get(&state, &snapshot) == 0);
    CHECK(snapshot.status == MONITOR_NO_DATA);
    CHECK(snapshot.sequence == 0);

    CHECK(pthread_create(&writer, NULL, test_writer, &state) == 0);

    do {
        CHECK(monitor_get(&state, &snapshot) == 0);
        CHECK(snapshot.sequence >= previous_sequence);

        if (snapshot.sequence != 0) {
            uint64_t seq = snapshot.sequence;

            CHECK(snapshot.status == MONITOR_OK);
            CHECK(snapshot.sample.raw_x == (int)seq);
            CHECK(snapshot.sample.x == (double)seq);
            CHECK(snapshot.sample.y == -(double)seq);
            CHECK(snapshot.sample.z == 42.0);
            CHECK(snapshot.motion.delta == (double)seq);
            CHECK(snapshot.motion.active == ((seq % 2) != 0));
            CHECK(snapshot.monotonic_ms == seq * 100U);
        }

        previous_sequence = snapshot.sequence;

        sched_yield();

    } while (!snapshot.worker_done);

    CHECK(pthread_join(writer, NULL) == 0);
    CHECK(snapshot.sequence == TEST_ITERATIONS);
    CHECK(snapshot.worker_status == 0);

    CHECK(monitor_mark_error(&state) == 0);
    CHECK(monitor_request_stop(&state) == 0);

    CHECK(monitor_get(&state, &snapshot) == 0);
    CHECK(snapshot.status == MONITOR_DEVICE_ERROR);
    CHECK(snapshot.stop_requested);
    CHECK(monitor_destroy(&state) == 0);

    puts("PASS: Shared state and 10000 concurrent publications");
}


static void expect_reply(const char *request,
                         size_t request_length,
                         const struct monitor_snapshot *snapshot,
                         const char *expected)
{
    char response[PROTOCOL_RESPONSE_MAX];

    int length = protocol_reply(request, request_length,
                                snapshot, response,
                                sizeof(response));

    CHECK(length == (int)strlen(expected));
    CHECK(strcmp(response, expected) == 0);
}

static void test_protocol(void)
{
    struct monitor_snapshot snapshot = {0};

    expect_reply("GET\n", 4, &snapshot, "ERR,NO_DATA\n");

    snapshot.status = MONITOR_OK;
    snapshot.sequence = 42;
    snapshot.sample.x = 1.25;
    snapshot.sample.y = -2.5;
    snapshot.sample.z = 9.75;
    snapshot.motion.active = false;

    expect_reply("GET\n", 4, &snapshot,
                 "OK,42,1.250,-2.500,9.750,0\n");

    snapshot.motion.active = true;

    expect_reply("GET\n", 4, &snapshot,
                 "OK,42,1.250,-2.500,9.750,1\n");

    expect_reply("SET\n", 4, &snapshot, "ERR,BAD_REQUEST\n");
    expect_reply("GET", 3, &snapshot, "ERR,BAD_REQUEST\n");
    expect_reply("GET\r\n", 5, &snapshot, "ERR,BAD_REQUEST\n");
    expect_reply("", 0, &snapshot, "ERR,BAD_REQUEST\n");
    expect_reply("GE\0\n", 4, &snapshot, "ERR,BAD_REQUEST\n");

    snapshot.status = MONITOR_DEVICE_ERROR;

    expect_reply("GET\n", 4, &snapshot, "ERR,DEVICE\n");

    snapshot.status = MONITOR_OK;
    snapshot.sample.x = NAN;

    expect_reply("GET\n", 4, &snapshot, "ERR,DEVICE\n");

    char small_buffer[4];

    errno = 0;

    CHECK(protocol_reply("GET\n", 4, &snapshot,
                         small_buffer,
                         sizeof(small_buffer)) == -1);

    CHECK(errno == EOVERFLOW);

    errno = 0;

    CHECK(protocol_reply(NULL, 0, &snapshot,
                         small_buffer,
                         sizeof(small_buffer)) == -1);

    CHECK(errno == EINVAL);

    puts("PASS: TCP protocol responses and error handling");
}

int main(void)
{
    test_accelerometer();
    test_motion();
    test_led();
    test_shared_state();
    test_protocol();

    puts("PASS: All unit tests");

    return EXIT_SUCCESS;
}
