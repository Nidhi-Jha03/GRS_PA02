Name-Nidhi Jha
Roll No-MT25031

1. Assignment Overview

This assignment studies the impact of different data transfer mechanisms on TCP performance in Linux. Three server implementations are developed and compared:

A1 (Two-Copy): Traditional TCP send using send(), involving user-space packing and kernel copying.

Performed using CSV data and plotted graphsName: Nidhi Jha
Roll Number: MT25031
Course: Operating Systems / Computer Networks
Assignment: PA02

1. Introduction

This assignment evaluates the performance impact of different TCP data transmission techniques in Linux. Three server implementations are developed and compared:

A1 (Two-Copy): Traditional TCP send using send()

A2 (One-Copy): Scatter-gather transmission using sendmsg() and iovec

A3 (Zero-Copy): Zero-copy transmission using sendmsg() with MSG_ZEROCOPY

The comparison focuses on throughput, latency, and CPU/cache behavior. All experiments are conducted in isolated Linux network namespaces to ensure reproducibility and avoid interference from the host system.

2. Files and Directory Contents

The assignment directory contains:

Server implementations

MT25031_Part_A1_Server.c

MT25031_Part_A2_Server.c

MT25031_Part_A3_Server.c

Client Programs Used for Evaluation
Throughput Clients

These clients measure total data received over a fixed duration and compute throughput in Gbps.

A1: MT25031_Part_A1_Throughput_Client.c

A2: MT25031_Part_A2_Throughput_Client.c

A3: MT25031_Part_A3_Throughput_Client.c

Latency Clients

These clients measure per-message latency using high-resolution timestamps and report minimum, maximum, and average latency.

A1: MT25031_Part_A1_Latency_Client.c

A2: MT25031_Part_A2_Latency_Client.c

A3: MT25031_Part_A3_Latency_Client.c

Performance (Perf) Clients

These clients are executed under perf stat to collect low-level hardware and kernel performance metrics such as cycles, instructions, cache misses, and context switches.

A1: MT25031_Part_A1_Perf_Client.c

A2: MT25031_Part_A2_Perf_Client.c

A3: MT25031_Part_A3_Perf_Client.c

Makefile – compilation and namespace helper targets

MT25031_Part_C.sh – automated experiment script

Graph plotting scripts

CSV files generated after experiments

3. System Requirements

Linux (tested on Ubuntu)

GCC compiler

make

iproute2 (for network namespaces)

perf

Root privileges (required for namespaces and performance counters)

4. Compilation Instructions

All server and client binaries can be compiled using the provided Makefile.

Compile everything
make

Clean all compiled binaries
make clean

5. Part A – Server Implementations
A1: Two-Copy Server

Uses send() to transmit data

Message consists of 8 heap-allocated fields

Data is copied from user space to kernel space on every send

A2: One-Copy Server

Uses sendmsg() with iovec

Avoids user-space packing of fields

Still performs one kernel copy

A3: Zero-Copy Server

Uses sendmsg() with MSG_ZEROCOPY

Kernel references user memory pages directly

NIC performs DMA from user memory, reducing CPU overhead

6. Part B – Manual Testing Using Network Namespaces

For manual verification, server and client programs are run in separate network namespaces.

Create namespaces
make ns-setup

This creates:

ns_server – server namespace

ns_client – client namespace

A virtual Ethernet link between them

Run server (Terminal 1)
sudo ip netns exec ns_server ./server_a1 1024 1

Run client (Terminal 2)
sudo ip netns exec ns_client ./a1_throughput_client 1024 1


The same steps apply for latency and perf clients, as well as A2 and A3 servers.

Cleanup namespaces
make ns-clean

7. Part C – Automated Experiments

Part C automates all experiments using the script MT25031_Part_C.sh.

The script:

Creates network namespaces

Runs all server versions (A1, A2, A3)

Tests multiple message sizes and thread counts

Measures throughput, latency, and performance counters

Stores results in CSV files

Run the automation script
chmod +x MT25031_Part_C.sh
sudo ./MT25031_Part_C.sh


⚠️ The script must be run with sudo because network namespaces are privilege-scoped.

8. Output Files

After execution, the following CSV files are generated:

MT25031_Part_C_Throughput.csv

MT25031_Part_C_Latency.csv

MT25031_Part_C_Perf.csv

These files are used for analysis and graph generation.

9. Graph Generation

Graph scripts take hard-coded data in form of arrays and generate visual comparisons of:

Throughput vs message size

Latency vs thread count

Cache misses vs message size

CPU cycles per byte

To generate all graphs together:

python3 MT25031_Part_D_Graph.py

10. Notes

Throughput is reported as aggregate throughput across all threads

Zero-copy applies only to the send path

Small messages may fall back to copy-based transmission

Network namespaces ensure isolation and repeatability

11. Summary

Implemented and compared two-copy, one-copy, and zero-copy TCP servers

Performed manual validation using namespaces (Part B)

Automated benchmarking and data collection (Part C)

Analyzed results using generated CSV files and plots
