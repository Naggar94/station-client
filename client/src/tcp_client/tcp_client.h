/* tcp_client.h */
#ifndef TCP_CLIENT_H
#define TCP_CLIENT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Non-blocking IPv4 TCP client with EDGE-TRIGGERED epoll event waiting.
 *
 * EDGE-TRIGGERED CONTRACT (important):
 *   - `readable` fires when data ARRIVES or peer closes. Drain recv() in a
 *     loop until it returns -1/EAGAIN (or 0 for EOF). If you don't drain,
 *     you may never be woken again for that socket.
 *   - `writable` fires when the send buffer TRANSITIONS to having space.
 *     After you get `writable`, send until you hit -1/EAGAIN. If you leave
 *     the socket always-writable without draining, the next event may be
 *     delayed until the buffer fills and drains again.
 *   - `error` fires once when EPOLLERR/EPOLLHUP occurs; treat as terminal
 *     (check SO_ERROR via getsockopt if you need the specific errno).
 *
 * Usage:
 *   tcp_client_t cli;
 *   if (tcp_client_connect(&cli, "127.0.0.1", 9000, 3000) != 0) { ... }
 *   if (tcp_client_epoll_init(&cli, true, true) != 0)         { ... }
 *
 *   tcp_event_t ev[8];
 *   int n = tcp_client_wait(&cli, 1000, ev, 8);
 *   for (int i = 0; i < n; i++) {
 *       if (ev[i].readable) {
 *           for (;;) {
 *               ssize_t r = recv(ev[i].fd, buf, sizeof buf, 0);
 *               if (r > 0)  { / * consume * / }
 *               else if (r == 0) { / * EOF * / break; }
 *               else if (errno == EAGAIN || errno == EWOULDBLOCK) break;
 *               else { / * real error * / break; }
 *           }
 *       }
 *       if (ev[i].writable) { / * send until EAGAIN * / }
 *       if (ev[i].error)    { / * terminal * / }
 *   }
 *
 *   tcp_client_destroy(&cli);
 *
 * All functions return 0 (or >=0) on success, -1 on failure with errno set.
 * The connected socket is non-blocking: recv()/send() may return -1/EAGAIN.
 */


typedef struct {
    int fd;        /* connected socket (non-blocking) */
    int epoll_fd;  /* epoll instance watching fd  */
} tcp_client_t;

typedef struct {
    int fd;        /* file descriptor that became ready */
    int readable;  /* EPOLLIN  set  */
    int writable;  /* EPOLLOUT set  */
    int error;     /* EPOLLERR or EPOLLHUP set */
} tcp_event_t;

typedef struct {
    uint8_t *data;
    size_t length;
    size_t capacity;
} tcp_read_buffer_t;

typedef struct {
    const uint8_t *out_buf; /* Borrowed buffer; must remain valid until sent */
    size_t out_len;         /* Total length of the buffer */
    size_t out_sent;        /* Number of bytes already sent */
} tcp_send_state_t;

typedef enum {
    TCP_CLIENT_IO_ERROR = -1,
    TCP_CLIENT_IO_COMPLETE = 0,
    TCP_CLIENT_IO_DRAINED = 0,
    TCP_CLIENT_IO_EOF = 1,
    TCP_CLIENT_IO_WRITE_BUFFER_FULL = 2
} tcp_client_io_status_t;

/*
 * Connect to host:port over IPv4. Blocks up to timeout_ms waiting for the
 * TCP handshake to complete. On success, cli->fd is a connected non-blocking
 * socket and cli->epoll_fd is -1 (not yet initialized).
 *
 * timeout_ms < 0 means "wait forever".
 * Returns 0 on success, -1 on error (errno set).
 */
int tcp_client_connect(
    tcp_client_t *cli, 
    const char *host, 
    int port, 
    int timeout_ms,
    bool read, 
    bool write
);

/*
 * Create an epoll instance and register cli->fd with
 *     EPOLLIN | EPOLLOUT | EPOLLET
 * i.e. edge-triggered. See the EDGE-TRIGGERED CONTRACT above.
 * Returns 0 on success, -1 on error.
 */
int tcp_client_epoll_init(tcp_client_t *cli, bool read, bool write);

/*
 * Wait for events on cli->fd. Fills up to max_events entries in `out` and
 * returns the number written (>= 0), or -1 on error.
 *
 * timeout_ms < 0 means "wait forever".
 * Returns 0 on timeout (no events).
 */
int tcp_client_wait(tcp_client_t *cli, int timeout_ms,
                    tcp_event_t *out, int max_events);

/*
 * Close the connected socket and the epoll instance. Both fields are reset
 * to -1, so calling this twice is safe.
 */
void tcp_client_destroy(tcp_client_t *cli);

/*
 * Drain all currently available socket data into buffer, growing it from
 * 1024 bytes as needed. Data is appended to existing buffer contents.
 * Returns TCP_CLIENT_IO_DRAINED on EAGAIN, TCP_CLIENT_IO_EOF on peer close,
 * or TCP_CLIENT_IO_ERROR with errno set.
 */
tcp_client_io_status_t tcp_client_read(tcp_client_t *cli, tcp_read_buffer_t *buffer);

/* Free/reset a read buffer. */
void tcp_read_buffer_destroy(tcp_read_buffer_t *buffer);

/*
 * Drain the pending send state until complete, waiting on EAGAIN. The out_buf
 * is borrowed and must remain valid until TCP_CLIENT_IO_COMPLETE is returned.
 */
tcp_client_io_status_t tcp_client_write(tcp_client_t *cli, tcp_send_state_t *state);

int clear_socket_buffer(tcp_client_t *cli);

#endif /* TCP_CLIENT_H */