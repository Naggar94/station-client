/* tcp_client.c */
#include "tcp_client.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdio.h>

/* ----------------------------- helpers ---------------------------------- */

static int set_nonblocking(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) return -1;
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) return -1;
    return 0;
}

/* ----------------------------- public API ------------------------------- */

int tcp_client_connect(
    tcp_client_t *cli, 
    const char *host, 
    int port, 
    int timeout_ms,
    bool read, 
    bool write
)
{
    if (!cli || !host || port <= 0 || port > 65535) {
        errno = EINVAL;
        return -1;
    }

    cli->fd       = -1;
    cli->epoll_fd = -1;

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port   = htons((uint16_t)port);

    if (inet_pton(AF_INET, host, &addr.sin_addr) != 1) {
        errno = EINVAL;
        return -1;
    }

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;

    if (set_nonblocking(fd) < 0) {
        int saved = errno;
        close(fd);
        errno = saved;
        return -1;
    }

    cli->fd = fd;
    if (tcp_client_epoll_init(cli, true, true) != 0) {
        fprintf(stderr, "Failed to initialize epoll for %s:%d: %s\n", host, port, strerror(errno));
        close(fd);
        return -1;
    }

    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        if (errno != EINPROGRESS) {
            int saved = errno;
            close(fd);
            errno = saved;
            return -1;
        } else {
            tcp_event_t ev[1] = {0};
            while (true) {
                tcp_client_wait(cli, timeout_ms, ev, 1);
                if (ev[0].error || !ev[0].writable) {
                    close(cli->epoll_fd);
                    close(fd);
                    fprintf(stderr, "Failed to connect to %s:%d: %s\n", host, port, strerror(errno));
                    errno = ETIMEDOUT;
                    return -1;
                } else if (!ev[0].error && ev[0].writable) {
                    break;
                }
            }
        }
    }

    struct epoll_event epoll_ev;
    memset(&epoll_ev, 0, sizeof(epoll_ev));
    epoll_ev.events = EPOLLET;
    if (read) {
        epoll_ev.events = epoll_ev.events | EPOLLIN;
    }

    if (write) {
        epoll_ev.events = epoll_ev.events | EPOLLOUT;
    }
    epoll_ev.data.fd = cli->fd;

    if (epoll_ctl(cli->epoll_fd, EPOLL_CTL_MOD, cli->fd, &epoll_ev) < 0) {
        int saved = errno;
        close(fd);
        close(cli->epoll_fd);
        errno = saved;
        return -1;
    }

    return 0;
}

int tcp_client_epoll_init(tcp_client_t *cli, bool read, bool write)
{
    if (!cli || cli->fd < 0) {
        errno = EINVAL;
        return -1;
    }

    int epfd = epoll_create1(EPOLL_CLOEXEC);
    if (epfd < 0) return -1;

    /* Edge-triggered: register both interest bits once; the kernel will
     * notify us only on transitions. Caller MUST drain read/write until
     * EAGAIN as documented in the header. */
    struct epoll_event ev;
    memset(&ev, 0, sizeof(ev));
    ev.events = EPOLLET;
    if (read) {
        ev.events = ev.events | EPOLLIN;
    }

    if (write) {
        ev.events = ev.events | EPOLLOUT;
    }
    ev.data.fd = cli->fd;

    if (epoll_ctl(epfd, EPOLL_CTL_ADD, cli->fd, &ev) < 0) {
        int saved = errno;
        close(epfd);
        errno = saved;
        return -1;
    }

    cli->epoll_fd = epfd;
    return 0;
}

int tcp_client_wait(tcp_client_t *cli, int timeout_ms,
                    tcp_event_t *out, int max_events)
{
    if (!cli || cli->epoll_fd < 0 || !out || max_events <= 0) {
        errno = EINVAL;
        return -1;
    }

    /* Guard against huge stack use; epoll_wait is fine with modest arrays. */
    struct epoll_event raw[64];
    int want = max_events < (int)(sizeof(raw) / sizeof(raw[0]))
                   ? max_events
                   : (int)(sizeof(raw) / sizeof(raw[0]));

    int rv;
    do {
        rv = epoll_wait(cli->epoll_fd, raw, want, timeout_ms);
    } while (rv < 0 && errno == EINTR);

    if (rv < 0) return -1;

    for (int i = 0; i < rv; i++) {
        out[i].fd       = raw[i].data.fd;
        out[i].readable = (raw[i].events & EPOLLIN)  ? 1 : 0;
        out[i].writable = (raw[i].events & EPOLLOUT) ? 1 : 0;
        out[i].error    = (raw[i].events & (EPOLLERR | EPOLLHUP)) ? 1 : 0;
    }
    return rv;
}

void tcp_client_destroy(tcp_client_t *cli)
{
    if (!cli) return;
    if (cli->epoll_fd >= 0) { close(cli->epoll_fd); cli->epoll_fd = -1; }
    if (cli->fd       >= 0) { close(cli->fd);       cli->fd       = -1; }
}

tcp_client_io_status_t tcp_client_read(tcp_client_t *cli, tcp_read_buffer_t *buffer)
{
    if (cli == NULL || cli->fd < 0 || buffer == NULL || buffer->length > buffer->capacity ||
        (buffer->capacity > 0U && buffer->data == NULL)) {
        errno = EINVAL;
        return TCP_CLIENT_IO_ERROR;
    }

    for (;;) {
        if (buffer->length == buffer->capacity) {
            size_t new_capacity = buffer->capacity == 0U ? 1024U : buffer->capacity;
            if (buffer->capacity > 0U) {
                //To prevent overflow when doubling the capacity, check if the current capacity is greater than SIZE_MAX / 2.
                if (buffer->capacity > SIZE_MAX / 2U) {
                    errno = EOVERFLOW;
                    return TCP_CLIENT_IO_ERROR;
                }
                new_capacity = buffer->capacity * 2U;
            }

            uint8_t *new_data = realloc(buffer->data, new_capacity);
            if (new_data == NULL) {
                return TCP_CLIENT_IO_ERROR;
            }
            buffer->data = new_data;
            buffer->capacity = new_capacity;
        }

        ssize_t bytes_read = recv(
            cli->fd,
            &buffer->data[buffer->length],
            buffer->capacity - buffer->length,
            0
        );
        if (bytes_read > 0) {
            buffer->length += (size_t)bytes_read;
            continue;
        }

        if (bytes_read == 0) {
            // The peer has closed the connection. no more data will be received. The caller should handle this case appropriately.
            return TCP_CLIENT_IO_EOF;
        }
        if (errno == EINTR) {
            continue;
        }
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            // In Non Blocking mode, EAGAIN or EWOULDBLOCK indicates that there is no more data to read at the moment.
            return TCP_CLIENT_IO_DRAINED;
        }
        return TCP_CLIENT_IO_ERROR;
    }
}

void tcp_read_buffer_destroy(tcp_read_buffer_t *buffer)
{
    if (buffer == NULL) {
        return;
    }

    free(buffer->data);
    buffer->data = NULL;
    buffer->length = 0U;
    buffer->capacity = 0U;
}

tcp_client_io_status_t tcp_client_write(tcp_client_t *cli, tcp_send_state_t *state)
{
    if (cli == NULL || cli->fd < 0 || state == NULL || state->out_sent > state->out_len ||
        (state->out_len > 0U && state->out_buf == NULL)) {
        errno = EINVAL;
        return TCP_CLIENT_IO_ERROR;
    }

    while (state->out_sent < state->out_len) {
        ssize_t bytes_sent = send(
            cli->fd,
            &state->out_buf[state->out_sent],
            state->out_len - state->out_sent,
            MSG_NOSIGNAL
        );
        if (bytes_sent > 0) {
            state->out_sent += (size_t)bytes_sent;
            continue;
        }
        if (bytes_sent == 0) {
            errno = EPIPE;
            return TCP_CLIENT_IO_ERROR;
        }
        if (errno == EINTR) {
            continue;
        }
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return TCP_CLIENT_IO_WRITE_BUFFER_FULL;
        }
        return TCP_CLIENT_IO_ERROR;
    }

    state->out_buf = NULL;
    state->out_len = 0U;
    state->out_sent = 0U;
    return TCP_CLIENT_IO_COMPLETE;
}

int clear_socket_buffer(tcp_client_t *cli) {
    char discard_buf[4096];
    ssize_t bytes_read;

    while (1) {
        bytes_read = read(cli->fd, discard_buf, sizeof(discard_buf));

        if (bytes_read > 0) {
            // Data was read and discarded; keep looping until empty
            continue;
        } else if (bytes_read == 0) {
            // Peer closed the connection (EOF)
            return 1; 
        } else {
            // bytes_read == -1
            if (errno == EINTR) {
                // Interrupted by a signal; retry the read
                continue;
            }
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // Buffer is completely empty
                return 0;
            }
            // An actual socket error occurred
            return -1;
        }
    }
}