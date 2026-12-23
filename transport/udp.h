#pragma once

#include <netinet/in.h>
#include <sys/types.h>

sockaddr_in make_addr(const char* ipv4, const char* port);

class Transport {
	int fd_;
public:
	Transport(const sockaddr_in& local, const sockaddr_in& peer);
	~Transport();

	Transport(const Transport&) = delete;
	Transport& operator=(const Transport&) = delete;

	void end();

	ssize_t tx(const char* buf, size_t len);
	ssize_t rx(char* buf, size_t cap);
};
