#include "accel.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_attribute(const char *directory,
                          const char *attribute,
                          char *buffer, size_t size)
{
    char path[PATH_MAX];
    int length = snprintf(path, sizeof(path), "%s/%s",
                          directory, attribute);

    if (length < 0 || (size_t)length >= sizeof(path)) {
        errno = ENAMETOOLONG;
        return -1;
    }

    FILE *file = fopen(path, "r");
    if (!file)
        return -1;

    if (!fgets(buffer, (int)size, file)) {
        int error = ferror(file) ? errno : EIO;
        fclose(file);
        errno = error;
        return -1;
    }

    if (!strchr(buffer, '\n') && !feof(file)) {
        fclose(file);
        errno = EOVERFLOW;
        return -1;
    }

    if (fclose(file) != 0)
        return -1;

    buffer[strcspn(buffer, "\r\n")] = '\0';
    return 0;
}

static int read_raw(const char *path, const char *attribute, int *value)
{
    char buffer[64];
    char *end;

    if (read_attribute(path, attribute, buffer, sizeof(buffer)) != 0)
        return -1;

    errno = 0;
    long result = strtol(buffer, &end, 10);

    if (errno || end == buffer || result < INT_MIN || result > INT_MAX) {
        errno = EINVAL;
        return -1;
    }

    while (isspace((unsigned char)*end))
        ++end;

    if (*end != '\0') {
        errno = EINVAL;
        return -1;
    }

    *value = (int)result;
    return 0;
}

int accel_convert_raw(int raw, double scale, double *value)
{
    if (!value || !isfinite(scale) || scale <= 0.0) {
        errno = EINVAL;
        return -1;
    }

    double result = raw * scale;

    if (!isfinite(result)) {
        errno = ERANGE;
        return -1;
    }

    *value = result;
    return 0;
}

int accel_init(struct accel_device *device, const char *iio_root)
{
    if (!device || !iio_root) {
        errno = EINVAL;
        return -1;
    }

    DIR *directory = opendir(iio_root);
    if (!directory)
        return -1;

    struct dirent *entry;

    while ((entry = readdir(directory)) != NULL) {
        if (strncmp(entry->d_name, "iio:device", 10) != 0)
            continue;

        char path[PATH_MAX];
        char buffer[64];

        int length = snprintf(path, sizeof(path), "%s/%s",
                              iio_root, entry->d_name);

        if (length < 0 || (size_t)length >= sizeof(path))
            continue;

        if (read_attribute(path, "name", buffer, sizeof(buffer)) != 0)
            continue;

        if (strcmp(buffer, "mma8453") != 0)
            continue;

        int result = read_attribute(path, "in_accel_scale",
                                    buffer, sizeof(buffer));
        int error = errno;

        closedir(directory);

        if (result != 0) {
            errno = error;
            return -1;
        }

        char *end;
        errno = 0;
        double scale = strtod(buffer, &end);

        if (errno || end == buffer || !isfinite(scale) || scale <= 0.0) {
            errno = EINVAL;
            return -1;
        }

        while (isspace((unsigned char)*end))
            ++end;

        if (*end != '\0') {
            errno = EINVAL;
            return -1;
        }

        memcpy(device->path, path, strlen(path) + 1);
        device->scale = scale;
        return 0;
    }

    closedir(directory);
    errno = ENODEV;
    return -1;
}

int accel_read(const struct accel_device *device,
               struct accel_sample *sample)
{
    if (!device || !sample) {
        errno = EINVAL;
        return -1;
    }

    struct accel_sample next;

    if (read_raw(device->path, "in_accel_x_raw", &next.raw_x) ||
        read_raw(device->path, "in_accel_y_raw", &next.raw_y) ||
        read_raw(device->path, "in_accel_z_raw", &next.raw_z))
        return -1;

    if (accel_convert_raw(next.raw_x, device->scale, &next.x) ||
        accel_convert_raw(next.raw_y, device->scale, &next.y) ||
        accel_convert_raw(next.raw_z, device->scale, &next.z))
        return -1;

    *sample = next;
    return 0;
}
