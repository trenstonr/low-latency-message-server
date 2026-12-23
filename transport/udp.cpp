#include "udp.h"

#include <unistd.h>
#include <cstdio>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

[[noreturn]] static void error(const char* msg) {
	std::perror(msg);
	exit(1);
}

sockaddr_in make_addr(const char* ipv4, const char* port) {
	sockaddr_in sa {};
	sa.sin_family = AF_INET;
	sa.sin_port = htons(atoi(port));
	if (inet_pton(AF_INET, ipv4, &sa.sin_addr) < 1)
		error("Invalid ipv4 address");
	return sa;
}

Transport::Transport(const sockaddr_in& local, const sockaddr_in& peer) {
	if ((fd_ = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
		error("socket");
	if (bind(fd_, reinterpret_cast<const struct sockaddr*>(&local), sizeof local) < 0)
		error("bind");
	if (connect(fd_, reinterpret_cast<const struct sockaddr*>(&peer), sizeof peer) < 0)
		error("connect");
}

Transport::~Transport() { close(fd_); }

void Transport::end() {
	if (shutdown(fd_, SHUT_RDWR) < 0)
		error("shutdown");
}

ssize_t Transport::tx(const char* buf, size_t len) {
	return send(fd_, buf, len, 0);
}

ssize_t Transport::rx(char* buf, size_t cap) {
	return recv(fd_, buf, cap, 0);		
}
