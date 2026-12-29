#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "monitor_state.h"

#include <stddef.h>

#define PROTOCOL_REQUEST_MAX 64
#define PROTOCOL_RESPONSE_MAX 128

int protocol_reply(const char *request,
                   size_t request_length,
                   const struct monitor_snapshot *snapshot,
                   char *response,
                   size_t response_size);

#endif
