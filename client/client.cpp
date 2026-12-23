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

#include <hdr/hdr_histogram.h>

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

constexpr uint64_t CYCLES = 1'000'000U;

void verify_server_connection(Transport& transport) {
	uint32_t x = 1234567890;
	std::cout << x << '\n';
	char buf[8] = {};
	std::memcpy(&buf, &x, sizeof x);
	transport.tx(buf, sizeof buf);
	// print on server side just to verify
}

std::vector<int64_t> ping_pong(Transport& transport, uint64_t iterations, hdr_histogram* histogram) {
	std::vector<int64_t> latencies(CYCLES);
	char buf[8] = {};

	for (uint64_t i = 0; i < iterations; ++i) {
		std::memcpy(buf, &i, sizeof i);

		auto t0 = std::chrono::steady_clock::now();
		transport.tx(buf, sizeof buf);
		ssize_t rx_ret = transport.rx(buf, sizeof buf);
		auto t1 = std::chrono::steady_clock::now();

		uint64_t seq;
		std::memcpy(&seq, &buf, sizeof seq);

		if (rx_ret < 1) { // invalid rx
			latencies[i] = -1;
			continue;
		} else if (seq != i) { // out of sequence packet
			latencies[i] = -2;
			continue;
		}

		int64_t diff_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
		latencies[i] = diff_ns;
		hdr_record_value(histogram, diff_ns);
	}

	return latencies;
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

	auto latencies = ping_pong(transport, CYCLES, histogram.get());
	print_latencies(latencies, CYCLES);

	record_histogram(histogram.get());

	return 0;
}
