/*
 * receive()
 * send() ; echo
 */


#include <iostream>
#include <cstring>
#include "../transport/udp.h"

void verify_connection(Transport& transport) {
	char buf[8] = {};
	transport.rx(buf, sizeof buf);
	uint32_t x;
	std::memcpy(&x, &buf, sizeof x);
	std::cout << "verify_connection packet: " << x << '\n';
}

void ping_pong_rcv(Transport& transport) {
	char buf[8] = {};

	while (1) {
		if (transport.rx(buf, sizeof buf) > 0) {
			transport.tx(buf, sizeof buf);
		}
	}
}

int main(int argc, char* argv[]) {
	if (argc != 5) {
		std::cout << "./x local_addr local_port peer_addr peer_port\n";
		exit(1);
	}

	Transport transport = Transport(make_addr(argv[1], argv[2]), make_addr(argv[3], argv[4]));
	verify_connection(transport);

	ping_pong_rcv(transport);

	return 0;
}
