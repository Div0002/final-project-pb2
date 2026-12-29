#include "protocol.h"

#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

int protocol_reply(const char *request,
                   size_t request_length,
                   const struct monitor_snapshot *snapshot,
                   char *response,
                   size_t response_size)
{
    int length;

    if (!request || !snapshot || !response || response_size == 0) {
        errno = EINVAL;
        return -1;
    }

    if (request_length != 4 ||
        memcmp(request, "GET\n", 4) != 0) {

        length = snprintf(response, response_size,
                          "ERR,BAD_REQUEST\n");

    } else {
        switch (snapshot->status) {
        case MONITOR_NO_DATA:
            length = snprintf(response, response_size,
                              "ERR,NO_DATA\n");
            break;

        case MONITOR_OK:
            if (!isfinite(snapshot->sample.x) ||
                !isfinite(snapshot->sample.y) ||
                !isfinite(snapshot->sample.z)) {

                length = snprintf(response, response_size,
                                  "ERR,DEVICE\n");
                break;
            }

            length = snprintf(
                response, response_size,
                "OK,%" PRIu64 ",%.3f,%.3f,%.3f,%d\n",
                snapshot->sequence,
                snapshot->sample.x,
                snapshot->sample.y,
                snapshot->sample.z,
                snapshot->motion.active ? 1 : 0);

            break;

        case MONITOR_DEVICE_ERROR:
        default:
            length = snprintf(response, response_size,
                              "ERR,DEVICE\n");
            break;
        }
    }

    if (length < 0 || (size_t)length >= response_size) {
        errno = EOVERFLOW;
        return -1;
    }

    return length;
}
