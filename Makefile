# Name-Nidhi Jha
# Roll Number-MT25031
# ============================
# PA02 Assignment Makefile
# ============================

CC = gcc
CFLAGS = -Wall -O2 -pthread

# ----------------------------
# Server binaries
# ----------------------------
SERVER_A1 = server_a1
SERVER_A2 = server_a2
SERVER_A3 = server_a3

# ----------------------------
# Client binaries (ALL PARTS)
# ----------------------------
A1_TP = a1_throughput_client
A1_LAT = a1_latency_client
A1_PERF = a1_perf_client

A2_TP = a2_throughput_client
A2_LAT = a2_latency_client
A2_PERF = a2_perf_client

A3_TP = a3_throughput_client
A3_LAT = a3_latency_client
A3_PERF = a3_perf_client

# ----------------------------
# Source files
# ----------------------------
SERVER_A1_SRC = MT25031_Part_A1_Server.c
SERVER_A2_SRC = MT25031_Part_A2_Server.c
SERVER_A3_SRC = MT25031_Part_A3_Server.c

A1_TP_SRC   = MT25031_Part_A1_Throughput_Client.c
A1_LAT_SRC  = MT25031_Part_A1_Latency_Client.c
A1_PERF_SRC = MT25031_Part_A1_Perf_Client.c

A2_TP_SRC   = MT25031_Part_A2_Throughput_Client.c
A2_LAT_SRC  = MT25031_Part_A2_Latency_Client.c
A2_PERF_SRC = MT25031_Part_A2_Perf_Client.c

A3_TP_SRC   = MT25031_Part_A3_Throughput_Client.c
A3_LAT_SRC  = MT25031_Part_A3_Latency_Client.c
A3_PERF_SRC = MT25031_Part_A3_Perf_Client.c

# ----------------------------
# Default target
# ----------------------------
all: servers clients

# ----------------------------
# Build servers
# ----------------------------
servers: $(SERVER_A1) $(SERVER_A2) $(SERVER_A3)

$(SERVER_A1): $(SERVER_A1_SRC)
	$(CC) $(CFLAGS) -o $@ $<

$(SERVER_A2): $(SERVER_A2_SRC)
	$(CC) $(CFLAGS) -o $@ $<

$(SERVER_A3): $(SERVER_A3_SRC)
	$(CC) $(CFLAGS) -o $@ $<

# ----------------------------
# Build clients
# ----------------------------
clients: \
	$(A1_TP) $(A1_LAT) $(A1_PERF) \
	$(A2_TP) $(A2_LAT) $(A2_PERF) \
	$(A3_TP) $(A3_LAT) $(A3_PERF)

$(A1_TP): $(A1_TP_SRC)
	$(CC) $(CFLAGS) -o $@ $<

$(A1_LAT): $(A1_LAT_SRC)
	$(CC) $(CFLAGS) -o $@ $<

$(A1_PERF): $(A1_PERF_SRC)
	$(CC) $(CFLAGS) -o $@ $<

$(A2_TP): $(A2_TP_SRC)
	$(CC) $(CFLAGS) -o $@ $<

$(A2_LAT): $(A2_LAT_SRC)
	$(CC) $(CFLAGS) -o $@ $<

$(A2_PERF): $(A2_PERF_SRC)
	$(CC) $(CFLAGS) -o $@ $<

$(A3_TP): $(A3_TP_SRC)
	$(CC) $(CFLAGS) -o $@ $<

$(A3_LAT): $(A3_LAT_SRC)
	$(CC) $(CFLAGS) -o $@ $<

$(A3_PERF): $(A3_PERF_SRC)
	$(CC) $(CFLAGS) -o $@ $<

# ----------------------------
# Namespace helpers (Part B)
# ----------------------------
NS_SERVER = ns_server
NS_CLIENT = ns_client

ns-setup:
	sudo ip netns del $(NS_SERVER) 2>/dev/null || true
	sudo ip netns del $(NS_CLIENT) 2>/dev/null || true
	sudo ip netns add $(NS_SERVER)
	sudo ip netns add $(NS_CLIENT)
	sudo ip link add veth_server type veth peer name veth_client
	sudo ip link set veth_server netns $(NS_SERVER)
	sudo ip link set veth_client netns $(NS_CLIENT)
	sudo ip netns exec $(NS_SERVER) ip addr add 10.0.0.1/24 dev veth_server
	sudo ip netns exec $(NS_CLIENT) ip addr add 10.0.0.2/24 dev veth_client
	sudo ip netns exec $(NS_SERVER) ip link set veth_server up
	sudo ip netns exec $(NS_CLIENT) ip link set veth_client up
	sudo ip netns exec $(NS_SERVER) ip link set lo up
	sudo ip netns exec $(NS_CLIENT) ip link set lo up
	@echo "[OK] Namespaces ready"

ns-clean:
	sudo ip netns del $(NS_SERVER) 2>/dev/null || true
	sudo ip netns del $(NS_CLIENT) 2>/dev/null || true
	@echo "[OK] Namespaces cleaned"

# ----------------------------
# Clean
# ----------------------------
clean:
	rm -f \
	server_a1 server_a2 server_a3 \
	a1_throughput_client a1_latency_client a1_perf_client \
	a2_throughput_client a2_latency_client a2_perf_client \
	a3_throughput_client a3_latency_client a3_perf_client

.PHONY: all clean servers clients ns-setup ns-clean
