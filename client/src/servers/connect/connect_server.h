#ifndef CONNECT_SERVER_H
#define CONNECT_SERVER_H

#include "tcp_client.h"

typedef struct {
    const char *name;
    const char *host;
    int         port;
    bool        read;
    bool        write;
    tcp_client_t cli;
} server_conn_t;

int server_up(server_conn_t *s);

#endif