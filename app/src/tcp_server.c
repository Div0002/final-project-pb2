#include "tcp_server.h"
#include "protocol.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#define WAIT_STOP (-2)

static int set_nonblocking(int fd)
{
    int flags = fcntl(fd, F_GETFL);

    if (flags < 0)
        return -1;

    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

static int monotonic_ms(uint64_t *value)
{
    struct timespec now;

    if (clock_gettime(CLOCK_MONOTONIC, &now))
        return -1;

    *value = (uint64_t)now.tv_sec * 1000U +
             (uint64_t)now.tv_nsec / 1000000U;

    return 0;
}

/*
 * Wait for socket readiness while checking application shutdown.
 *
 * Return:
 *   positive: socket events
 *   0: timeout
 *   -1: error
 *   WAIT_STOP: application shutdown
 *
 * deadline == 0 means no overall timeout.
 */
static int wait_ready(struct monitor_state *state,
                      int fd, short events,
                      uint64_t deadline)
{
    struct monitor_snapshot snapshot;

    for (;;) {
        int timeout = TCP_POLL_MS;
        int rc = monitor_get(state, &snapshot);

        if (rc) {
            errno = rc;
            return -1;
        }

        if (snapshot.stop_requested)
            return WAIT_STOP;

        if (deadline != 0) {
            uint64_t now;

            if (monotonic_ms(&now))
                return -1;

            if (now >= deadline)
                return 0;

            uint64_t remaining = deadline - now;

            if (remaining < (uint64_t)timeout)
                timeout = (int)remaining;
        }

        struct pollfd pfd = {
            .fd = fd,
            .events = events
        };

        rc = poll(&pfd, 1, timeout);

        if (rc < 0) {
            if (errno == EINTR)
                continue;

            return -1;
        }

        if (rc == 0)
            continue;

        if (pfd.revents & POLLNVAL) {
            errno = EBADF;
            return -1;
        }

        return pfd.revents;
    }
}

int tcp_server_open(const char *address, uint16_t port)
{
    struct sockaddr_in local = {
        .sin_family = AF_INET,
        .sin_port = htons(port)
    };

    if (!address || port == 0 ||
        inet_pton(AF_INET, address, &local.sin_addr) != 1) {

        errno = EINVAL;
        return -1;
    }

    int fd = socket(AF_INET, SOCK_STREAM, 0);

    if (fd < 0)
        return -1;

    int reuse = 1;

    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR,
                   &reuse, sizeof(reuse)) < 0 ||
        set_nonblocking(fd) < 0 ||
        bind(fd, (struct sockaddr *)&local, sizeof(local)) < 0 ||
        listen(fd, 4) < 0) {

        int saved = errno;
        close(fd);
        errno = saved;
        return -1;
    }

    return fd;
}

static void send_response(struct monitor_state *state,
                          int fd, const char *response,
                          size_t length, uint64_t deadline)
{
    size_t sent = 0;

    while (sent < length) {
        if (wait_ready(state, fd, POLLOUT, deadline) <= 0)
            return;

        ssize_t n = send(fd, response + sent,
                         length - sent, MSG_NOSIGNAL);

        if (n < 0) {
            if (errno == EINTR || errno == EAGAIN ||
                errno == EWOULDBLOCK)
                continue;

            return;
        }

        if (n == 0)
            return;

        sent += (size_t)n;
    }
}

static void handle_client(struct monitor_state *state, int fd)
{
    char request[PROTOCOL_REQUEST_MAX];
    char response[PROTOCOL_RESPONSE_MAX];

    struct monitor_snapshot snapshot;

    size_t used = 0;
    uint64_t deadline;

    if (monotonic_ms(&deadline))
        return;

    deadline += TCP_TIMEOUT_MS;

    /* TCP is a byte stream: accumulate a complete request line. */
    while (used < sizeof(request)) {
        if (wait_ready(state, fd, POLLIN, deadline) <= 0)
            return;

        ssize_t n = recv(fd, request + used,
                         sizeof(request) - used, 0);

        if (n < 0) {
            if (errno == EINTR || errno == EAGAIN ||
                errno == EWOULDBLOCK)
                continue;

            return;
        }

        if (n == 0) {
            if (used == 0)
                return;

            break;
        }

        used += (size_t)n;

        char *newline = memchr(request, '\n', used);

        if (newline) {
            used = (size_t)(newline - request) + 1U;
            break;
        }
    }

    /*
     * Copy the shared snapshot before formatting or sending.
     * No network operation is performed under the mutex.
     */
    if (monitor_get(state, &snapshot) != 0)
        return;

    int length = protocol_reply(request, used,
                                &snapshot, response,
                                sizeof(response));

    if (length < 0) {
        const char fallback[] = "ERR,DEVICE\n";

        send_response(state, fd, fallback,
                      sizeof(fallback) - 1U, deadline);
        return;
    }

    send_response(state, fd, response,
                  (size_t)length, deadline);
}

void *tcp_server_worker(void *arg)
{
    struct tcp_server_args *args = arg;

    args->status = EXIT_SUCCESS;

    printf("TCP server worker started\n");

    for (;;) {
        int events = wait_ready(args->state,
                                args->listen_fd,
                                POLLIN, 0);

        if (events == WAIT_STOP)
            break;

        if (events < 0)
            goto server_error;

        if (events & (POLLERR | POLLHUP)) {
            errno = EIO;
            goto server_error;
        }

        if (!(events & POLLIN))
            continue;

        int client = accept(args->listen_fd, NULL, NULL);

        if (client < 0) {
            if (errno == EINTR || errno == EAGAIN ||
                errno == EWOULDBLOCK ||
                errno == ECONNABORTED)
                continue;

            goto server_error;
        }

        if (set_nonblocking(client) == 0)
            handle_client(args->state, client);

        close(client);
    }

    goto cleanup;

server_error:
    perror("TCP server");
    args->status = EXIT_FAILURE;

    int rc = monitor_request_stop(args->state);

    if (rc)
        fprintf(stderr, "TCP stop request: %s\n", strerror(rc));

cleanup:
    close(args->listen_fd);
    args->listen_fd = -1;

    printf("TCP server worker stopped\n");

    return NULL;
}
