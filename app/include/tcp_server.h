#ifndef TCP_SERVER_H
#define TCP_SERVER_H

#include "monitor_state.h"

#define TCP_DEFAULT_ADDRESS "192.168.7.2"
#define TCP_DEFAULT_PORT 9000
#define TCP_TIMEOUT_MS 2000U
#define TCP_POLL_MS 100

struct tcp_server_args {
    struct monitor_state *state;
    int listen_fd;
    int status;
};

int tcp_server_open(const char *address, uint16_t port);

void *tcp_server_worker(void *arg);

#endif
