#!/bin/bash

# ============================================================
# Automated Experiment Script for Throughput, Latency, and Perf
#
# This script runs experiments for A1, A2, and A3 server versions
# using Linux network namespaces. It evaluates performance across
# multiple message sizes and thread counts and stores results
# in CSV files for analysis.
# ============================================================

# Namespace names for isolation
SERVER_NS="ns_server"
CLIENT_NS="ns_client"

# IP configuration for virtual network
SERVER_IP="10.0.0.1"
CLIENT_IP="10.0.0.2"

PORT=8080
DURATION=10
SERVER_TIMEOUT=$((DURATION + 3))

# Test parameters
MSG_SIZES=(64 512 1024 4096)
THREADS=(1 2 4 8)
VERSIONS=("A1" "A2" "A3")

# perf tool for hardware counters
PERF=perf

# Output CSV files
TP_CSV="MT25031_Part_C_Throughput.csv"
LAT_CSV="MT25031_Part_C_Latency.csv"
PERF_CSV="MT25031_Part_C_Perf.csv"

# Write CSV headers
echo "version,msg_size,threads,total_gb,duration_sec,throughput_gbps" > $TP_CSV
echo "version,msg_size,threads,min_latency_us,max_latency_us,avg_latency_us" > $LAT_CSV
echo "version,msg_size,threads,cycles,instructions,l1_loads,l1_misses,llc_loads,llc_misses,context_switches" > $PERF_CSV

# -------------------------
# Network Namespace Setup
# -------------------------
# Remove old namespaces if they exist
ip netns del $SERVER_NS 2>/dev/null || true
ip netns del $CLIENT_NS 2>/dev/null || true

# Create fresh namespaces
ip netns add $SERVER_NS
ip netns add $CLIENT_NS

# Create veth pair for communication between namespaces
ip link add veth_server type veth peer name veth_client
ip link set veth_server netns $SERVER_NS
ip link set veth_client netns $CLIENT_NS

# Assign IP addresses
ip netns exec $SERVER_NS ip addr add $SERVER_IP/24 dev veth_server
ip netns exec $CLIENT_NS ip addr add $CLIENT_IP/24 dev veth_client

# Bring up interfaces
ip netns exec $SERVER_NS ip link set veth_server up
ip netns exec $CLIENT_NS ip link set veth_client up
ip netns exec $SERVER_NS ip link set lo up
ip netns exec $CLIENT_NS ip link set lo up

echo "[INFO] Namespaces ready"

# -------------------------
# Main Experiment Loop
# -------------------------
for ver in "${VERSIONS[@]}"; do

  # Select binaries based on version
  if [ "$ver" == "A1" ]; then
    SERVER=server_a1
    TCLIENT=a1_throughput_client
    LCLIENT=a1_latency_client
    PCLIENT=a1_perf_client
  elif [ "$ver" == "A2" ]; then
    SERVER=server_a2
    TCLIENT=a2_throughput_client
    LCLIENT=a2_latency_client
    PCLIENT=a2_perf_client
  else
    SERVER=server_a3
    TCLIENT=a3_throughput_client
    LCLIENT=a3_latency_client
    PCLIENT=a3_perf_client
  fi

  for size in "${MSG_SIZES[@]}"; do
    for th in "${THREADS[@]}"; do

      echo "[RUN] $ver size=$size threads=$th"

      ############################
      # THROUGHPUT MEASUREMENT
      ############################
      # Start server inside server namespace
      sudo ip netns exec $SERVER_NS ./$SERVER $size $th > /dev/null 2>&1 &
      SERVER_PID=$!
      sleep 2

      # Run throughput client and capture its output
      OUT=$(sudo ip netns exec $CLIENT_NS ./$TCLIENT $size $th)

      # Stop server after test
      sudo kill $SERVER_PID 2>/dev/null || true
      sleep 1

      # Extract total bytes, time, and throughput from client output
      BYTES=$(echo "$OUT" | grep "Total bytes" | awk '{print $4}')
      TIME=$(echo "$OUT" | grep "Time taken" | awk '{print $3}')
      THR=$(echo "$OUT" | grep "Throughput" | awk '{print $2}')

      # Convert total bytes to GB for CSV output
      TOTAL_GB=$(awk "BEGIN {printf \"%.3f\", $BYTES/1000000000}")

      # Log throughput results
      echo "$ver,$size,$th,$TOTAL_GB,$TIME,$THR" >> $TP_CSV

      ############################
      # LATENCY MEASUREMENT
      ############################
      # Run latency client and capture output
      OUT=$(sudo ip netns exec $CLIENT_NS ./$LCLIENT $size $th)

      # Extract latency statistics
      MIN=$(echo "$OUT" | sed -n 's/Min latency: \([0-9.]*\).*/\1/p')
      MAX=$(echo "$OUT" | sed -n 's/Max latency: \([0-9.]*\).*/\1/p')
      AVG=$(echo "$OUT" | sed -n 's/Avg latency: \([0-9.]*\).*/\1/p')

      # Default to zero if parsing fails
      [ -z "$MIN" ] && MIN=0
      [ -z "$MAX" ] && MAX=0
      [ -z "$AVG" ] && AVG=0

      # Log latency results
      echo "$ver,$size,$th,$MIN,$MAX,$AVG" >> $LAT_CSV

      ############################
      # PERFORMANCE COUNTERS
      ############################
      # Start server again for perf measurement
      sudo ip netns exec $SERVER_NS ./$SERVER $size $th > /dev/null 2>&1 &
      SERVER_PID=$!
      sleep 2

      # Collect hardware/software counters using perf
      sudo ip netns exec $CLIENT_NS \
        $PERF stat -e cycles,instructions,L1-dcache-loads,L1-dcache-load-misses,LLC-loads,LLC-load-misses,context-switches \
        ./$PCLIENT $size $th 2> perf_tmp.txt

      sudo kill $SERVER_PID 2>/dev/null || true
      sleep 1

      # Parse perf output
      CYC=$(grep " cycles" perf_tmp.txt | awk '{print $1}' | tr -d ',')
      INS=$(grep " instructions" perf_tmp.txt | awk '{print $1}' | tr -d ',')
      L1L=$(grep "L1-dcache-loads" perf_tmp.txt | awk '{print $1}' | tr -d ',')
      L1M=$(grep "L1-dcache-load-misses" perf_tmp.txt | awk '{print $1}' | tr -d ',')
      LLCL=$(grep "LLC-loads" perf_tmp.txt | awk '{print $1}' | tr -d ',')
      LLCM=$(grep "LLC-load-misses" perf_tmp.txt | awk '{print $1}' | tr -d ',')
      CS=$(grep "context-switches" perf_tmp.txt | awk '{print $1}' | tr -d ',')

      [ "$L1M" == "<not" ] && L1M=0

      # Log perf results
      echo "$ver,$size,$th,$CYC,$INS,$L1L,$L1M,$LLCL,$LLCM,$CS" >> $PERF_CSV
      rm -f perf_tmp.txt

    done
  done
done

# -------------------------
# Cleanup
# -------------------------
# Remove namespaces after all experiments
ip netns del $SERVER_NS
ip netns del $CLIENT_NS

echo "[DONE] CSV files generated:"
echo "  $TP_CSV"
echo "  $LAT_CSV"
echo "  $PERF_CSV"
