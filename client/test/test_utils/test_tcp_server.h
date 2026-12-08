#ifndef TEST_TCP_SERVER_H
#define TEST_TCP_SERVER_H

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

typedef struct {
	pid_t process_id;
} test_tcp_server_t;

int test_tcp_server_start(test_tcp_server_t *server, uint16_t port, size_t expected_request_length);
int test_tcp_server_stop(test_tcp_server_t *server);

#endif
