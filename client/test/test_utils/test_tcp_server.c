#define _POSIX_C_SOURCE 200809L

#include "test_tcp_server.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

static int send_all(int fd, const uint8_t *data, size_t length)
{
	size_t sent = 0U;
	while (sent < length) {
		ssize_t result = send(fd, &data[sent], length - sent, MSG_NOSIGNAL);
		if (result > 0) {
			sent += (size_t)result;
		} else if (result < 0 && errno == EINTR) {
			continue;
		} else {
			return -1;
		}
	}
	return 0;
}

static void run_echo_server(int listen_fd, size_t expected_request_length)
{
	int epoll_fd = epoll_create1(EPOLL_CLOEXEC);
	if (epoll_fd < 0) {
		_exit(1);
	}

	struct epoll_event listen_event;
	memset(&listen_event, 0, sizeof(listen_event));
	listen_event.events = EPOLLIN | EPOLLET;
	listen_event.data.fd = listen_fd;
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, listen_fd, &listen_event) < 0) {
		_exit(1);
	}

	struct epoll_event ready_event;
	int event_count;
	do {
		event_count = epoll_wait(epoll_fd, &ready_event, 1, 5000);
	} while (event_count < 0 && errno == EINTR);
	if (event_count != 1 || (ready_event.events & EPOLLIN) == 0U) {
		_exit(1);
	}

	int client_fd = accept(listen_fd, NULL, NULL);
	if (client_fd < 0) {
		_exit(1);
	}

	size_t received = 0U;
	uint8_t chunk[512];
	while (received < expected_request_length) {
		size_t remaining = expected_request_length - received;
		size_t read_size = remaining < sizeof(chunk) ? remaining : sizeof(chunk);
		ssize_t result = recv(client_fd, chunk, read_size, 0);
		if (result > 0) {
			if (send_all(client_fd, chunk, (size_t)result) != 0) {
				_exit(1);
			}
			received += (size_t)result;
		} else if (result < 0 && errno == EINTR) {
			continue;
		} else {
			_exit(1);
		}
	}

	close(client_fd);
	close(epoll_fd);
	close(listen_fd);
	_exit(0);
}

int test_tcp_server_start(test_tcp_server_t *server, uint16_t port, size_t expected_request_length)
{
	if (server == NULL || port == 0U || expected_request_length == 0U) {
		errno = EINVAL;
		return -1;
	}

	int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (listen_fd < 0) {
		return -1;
	}

	int reuse_address = 1;
	if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &reuse_address, sizeof(reuse_address)) < 0) {
		close(listen_fd);
		return -1;
	}

	struct sockaddr_in address;
	memset(&address, 0, sizeof(address));
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	address.sin_port = htons(port);
	if (bind(listen_fd, (struct sockaddr *)&address, sizeof(address)) < 0 || listen(listen_fd, 1) < 0) {
		int saved_errno = errno;
		close(listen_fd);
		errno = saved_errno;
		return -1;
	}

	pid_t process_id = fork();
	if (process_id < 0) {
		int saved_errno = errno;
		close(listen_fd);
		errno = saved_errno;
		return -1;
	}
	if (process_id == 0) {
		run_echo_server(listen_fd, expected_request_length);
	}

	close(listen_fd);
	server->process_id = process_id;
	return 0;
}

int test_tcp_server_stop(test_tcp_server_t *server)
{
	if (server == NULL || server->process_id <= 0) {
		errno = EINVAL;
		return -1;
	}

	int child_status = 0;
	pid_t result;
	do {
		result = waitpid(server->process_id, &child_status, 0);
	} while (result < 0 && errno == EINTR);
	server->process_id = -1;

	if (result < 0) {
		return -1;
	}
	if (!WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0) {
		errno = ECHILD;
		return -1;
	}
	return 0;
}
