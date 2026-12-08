#include "test_tcp_client.h"
#include "test_tcp_server.h"
#include "app_config.h"
#include "tcp_client.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

int test_tcp_client_round_trip(void)
{
	enum { REQUEST_SIZE = 2048 };
	uint8_t request[REQUEST_SIZE];
	uint8_t expected[REQUEST_SIZE];
	for (size_t i = 0U; i < REQUEST_SIZE; i++) {
		request[i] = (uint8_t)((i * 37U + 11U) & 0xFFU);
		expected[i] = request[i];
	}

	test_tcp_server_t server = { -1 };
	if (test_tcp_server_start(&server, TEST_SERVER_PORT, sizeof(request)) != 0) {
		fprintf(stderr, "FAIL tcp client: could not start test server: %s\n", strerror(errno));
		return 1;
	}

	int failures = 0;
	tcp_client_t client = { -1, -1 };
	tcp_read_buffer_t received = { NULL, 0U, 0U };

	if (tcp_client_connect(&client, "127.0.0.1", TEST_SERVER_PORT, 2000, true, true) != 0) {
		fprintf(stderr, "FAIL tcp client: connect failed: %s\n", strerror(errno));
		failures++;
		goto cleanup;
	}
	if (client.fd < 0 || client.epoll_fd < 0) {
		fprintf(stderr, "FAIL tcp client: connection or epoll descriptor was not initialized\n");
		failures++;
		goto cleanup;
	}

	tcp_send_state_t send_state = { request, sizeof(request), 0U };
	tcp_client_io_status_t write_status = tcp_client_write(&client, &send_state);
	while (write_status == TCP_CLIENT_IO_WRITE_BUFFER_FULL) {
		tcp_event_t event = {0};
		int event_count = tcp_client_wait(&client, 2000, &event, 1);
		if (event_count <= 0 || event.error || !event.writable || event.fd != client.fd) {
			fprintf(stderr, "FAIL tcp client: did not receive a writable event\n");
			failures++;
			goto cleanup;
		}
		write_status = tcp_client_write(&client, &send_state);
	}
	if (write_status != TCP_CLIENT_IO_COMPLETE) {
		fprintf(stderr, "FAIL tcp client: write failed: %s\n", strerror(errno));
		failures++;
		goto cleanup;
	}

	while (received.length < sizeof(expected)) {
		tcp_event_t event = {0};
		int event_count = tcp_client_wait(&client, 2000, &event, 1);
        if (event.error && errno != EAGAIN) {
            continue;
        } else if (event_count > 0 && !event.readable && event.fd != client.fd) {
			fprintf(stderr, "FAIL tcp client: did not receive a readable event\n");
			failures++;
			goto cleanup;
		}

		tcp_client_io_status_t read_status = tcp_client_read(&client, &received);
		if (read_status == TCP_CLIENT_IO_ERROR ||
			(read_status == TCP_CLIENT_IO_EOF && received.length < sizeof(expected))) {
			fprintf(stderr, "FAIL tcp client: read failed or peer closed early: %s\n", strerror(errno));
			failures++;
			goto cleanup;
		}
	}

	if (received.length != sizeof(expected) || memcmp(received.data, expected, sizeof(expected)) != 0) {
		fprintf(stderr, "FAIL tcp client: echoed payload differs from the sent payload\n");
		failures++;
	}

cleanup:
	tcp_read_buffer_destroy(&received);
	tcp_client_destroy(&client);
	if (test_tcp_server_stop(&server) != 0) {
		fprintf(stderr, "FAIL tcp client: test server exited unsuccessfully: %s\n", strerror(errno));
		failures++;
	}
	return failures;
}
