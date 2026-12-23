#include "../transport/udp.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <vector>
#include <cstring>
#include <unistd.h>
#include <memory>
#include <stdexcept>
#include <filesystem>

#include <thread>
#include <pthread.h>
#include <unistd.h>
#include <sched.h>

#include <hdr/hdr_histogram.h>

constexpr uint64_t CYCLES = 1'000'000U;

struct HdrDeleter { void operator()(hdr_histogram* h) { hdr_close(h); }};
using HdrPtr = std::unique_ptr<hdr_histogram, HdrDeleter>;

HdrPtr make_histogram(int64_t lo = 1, int64_t hi = 1'000'000'000, int sigfigs = 3) {
	hdr_histogram* h = nullptr;
	if (hdr_init(lo, hi, sigfigs, &h) != 0)
		throw std::runtime_error("hdr_init failed");
	return HdrPtr{h};
}

void record_histogram(hdr_histogram* histogram) {	
	std::filesystem::create_directories("data/runs");
	auto now = std::chrono::zoned_time{
		std::chrono::current_zone(),
		std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now())
	};
	std::string file_name = "data/runs/" + std::format("{:%Y%m%d_%H%M%S}", now) + ".hgrm";
	FILE* f = nullptr;
	if ((f = fopen(file_name.c_str(), "w")) == nullptr)
		throw std::runtime_error("record_histogram failed");
	hdr_percentiles_print(histogram, f, 5, 1000.0, CLASSIC);
	std::fclose(f);
} 

void verify_server_connection(Transport& transport) {
	uint32_t x = 1234567890;
	std::cout << x << '\n';
	char buf[8] = {};
	std::memcpy(&buf, &x, sizeof x);
	transport.tx(buf, sizeof buf);
	// print on server side just to verify
}

void rx_loop(std::stop_token stop_token, Transport& transport, std::vector<int64_t>& t_recv) {
	char buf[8] = {};
	while (!stop_token.stop_requested()) {
		ssize_t rx_retval = transport.rx(buf, sizeof buf);
		if (rx_retval < 1)
			continue;

		auto t1 = std::chrono::steady_clock::now();
		auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t1.time_since_epoch());
		
		uint64_t i;
		std::memcpy(&i, buf, sizeof i);

		t_recv[i] = ns.count();
	}
}

void tx_loop(std::stop_source stop_source, Transport& transport, std::vector<int64_t>& t_send, uint64_t iterations) {
	char buf[8] = {};
	for (uint64_t i = 0; i < iterations; ++i) {
		std::memcpy(buf, &i, sizeof i);	// should probably precompute this
		
		auto t0 = std::chrono::steady_clock::now();
		auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t0.time_since_epoch());
		t_send[i] = ns.count();

		transport.tx(buf, sizeof buf);
	}
	
	std::this_thread::sleep_for(std::chrono::seconds(1));
	transport.end(); // wake recv if blocked
	stop_source.request_stop(); // end recv loop
}

void print_latencies(std::vector<int64_t>& latencies, uint64_t iterations) {
	for (uint64_t i = 0; i < iterations; ++i) {
		std::cout << std::setw(6) << i << ": ";

		double us = static_cast<double>(latencies[i]) / 1000;
		if (latencies[i] < 0)
			std::cout << static_cast<int>(latencies[i]) << '\n';
		else
			std::cout << std::fixed << std::setprecision(10) << us << '\n';
	}	
}

// argv: local_addr, local_port, peer_addr, peer_port
int main(int argc, char* argv[]) {
	if (argc != 5) {
		std::cout << "./x local_addr local_port peer_addr peer_port\n";
		exit(1);
	}

	HdrPtr histogram = make_histogram();
	Transport transport = Transport(make_addr(argv[1], argv[2]), make_addr(argv[3], argv[4]));
	verify_server_connection(transport);

	std::vector<int64_t> t_send(CYCLES, -1), t_recv(CYCLES, -1);\

	std::jthread rx_thread(rx_loop, std::ref(transport), std::ref(t_recv));
	std::jthread tx_thread(tx_loop, rx_thread.get_stop_source(), std::ref(transport), std::ref(t_send), CYCLES);
	rx_thread.join();
	tx_thread.join();

	std::vector<int64_t> latencies(CYCLES, -1);
	for (uint64_t i = 0; i < CYCLES; ++i) {
		if (t_send[i] == -1 || t_recv[i] == -1)
			continue;
		latencies[i] = t_recv[i] - t_send[i];
		hdr_record_value(histogram.get(), latencies[i]);
	}

	print_latencies(latencies, CYCLES);
	record_histogram(histogram.get());

	return 0;
}
