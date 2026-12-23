CXX      := g++
CC       := gcc
HDR      := third_party/HdrHistogram_c

CXXFLAGS := -Wall -Wextra -std=c++23 -O2
CFLAGS   := -O2
CPPFLAGS := -Itransport -I$(HDR)/include -MMD -MP
LDLIBS   := -lm

HDR_OBJ     := build/hdr_histogram.o
CLIENT_OBJS := client/client.o transport/udp.o $(HDR_OBJ)
SERVER_OBJS := server/server.o transport/udp.o
OBJS        := $(sort $(CLIENT_OBJS) $(SERVER_OBJS))

.PHONY: all clean compdb
all: client_bin server_bin

client_bin: $(CLIENT_OBJS)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

server_bin: $(SERVER_OBJS)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

%.o: %.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(HDR_OBJ): $(HDR)/src/hdr_histogram.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

compdb:
	python3 scripts/gen_compdb.py

clean:
	rm -f client_bin server_bin $(OBJS) $(OBJS:.o=.d)

-include $(OBJS:.o=.d)
