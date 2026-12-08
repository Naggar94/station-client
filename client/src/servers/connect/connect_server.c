#include "connect_server.h"
#include "app_config.h"
#include <stdio.h>
#include <errno.h>
#include <string.h>

int server_up(server_conn_t *s)
{
    if (tcp_client_connect(&s->cli, s->host, s->port,
                           CONNECT_TIMEOUT_MS, s->read, s->write) != 0) {
        fprintf(stderr, "[%s] connect %s:%d failed: %s\n",
                s->name, s->host, s->port, strerror(errno));
        return -1;
    }
    fprintf(stdout, "[%s] connected to %s:%d (fd=%d, epfd=%d)\n",
            s->name, s->host, s->port, s->cli.fd, s->cli.epoll_fd);
    return 0;
}