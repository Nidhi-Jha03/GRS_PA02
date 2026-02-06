import matplotlib.pyplot as plt

# ============================================================
# Combined Graphs Script
# This file generates all 4 required graphs in a single run.
# Data, labels, and plots are unchanged from individual files.
# ============================================================

fig, axs = plt.subplots(2, 2, figsize=(14, 10))

# ============================================================
# GRAPH 1: Throughput vs Message Size (Threads = 4)
# ============================================================

msg_size = [64, 512, 1024, 4096]

throughput_a1 = [2.137, 5.002, 8.467, 20.685]
throughput_a2 = [4.868, 32.528, 46.477, 69.449]
throughput_a3 = [4.729, 29.299, 44.714, 68.695]

ax = axs[0, 0]
ax.plot(msg_size, throughput_a1, marker='o', label="Two-Copy (A1)")
ax.plot(msg_size, throughput_a2, marker='s', label="One-Copy (A2)")
ax.plot(msg_size, throughput_a3, marker='^', label="Zero-Copy (A3)")

ax.set_xlabel("Message Size (bytes)")
ax.set_ylabel("Throughput (Gbps)")
ax.set_title("Throughput vs Message Size (Threads = 4)")
ax.legend()
ax.grid(True)

for x, y in zip(msg_size, throughput_a1):
    ax.annotate(f"{y}", (x, y), textcoords="offset points", xytext=(-10, -10),
                ha='right', color='tab:blue')

for x, y in zip(msg_size, throughput_a2):
    ax.annotate(f"{y}", (x, y), textcoords="offset points", xytext=(0, 12),
                ha='center', color='tab:orange')

for x, y in zip(msg_size, throughput_a3):
    ax.annotate(f"{y}", (x, y), textcoords="offset points", xytext=(10, -5),
                ha='left', color='tab:green')

# ============================================================
# GRAPH 2: Cache Misses vs Message Size (Threads = 4)
# ============================================================

l1_a1 = [391302885, 962369209, 993981405, 1727117536]
l1_a2 = [145801806, 808460391, 1289821959, 2223297811]
l1_a3 = [144185679, 771104287, 1319172134, 2195384031]

llc_a1 = [63573, 201999, 273267, 2921245]
llc_a2 = [4056903, 18310200, 104083158, 515036432]
llc_a3 = [3504594, 17708855, 92347765, 521988675]

ax = axs[0, 1]
ax.plot(msg_size, l1_a1, marker='o', label="A1 L1 Misses")
ax.plot(msg_size, l1_a2, marker='s', label="A2 L1 Misses")
ax.plot(msg_size, l1_a3, marker='^', label="A3 L1 Misses")

ax.plot(msg_size, llc_a1, marker='o', linestyle='--', label="A1 LLC Misses")
ax.plot(msg_size, llc_a2, marker='s', linestyle='--', label="A2 LLC Misses")
ax.plot(msg_size, llc_a3, marker='^', linestyle='--', label="A3 LLC Misses")

ax.set_xlabel("Message Size (bytes)")
ax.set_ylabel("Cache Misses")
ax.set_title("Cache Misses vs Message Size (Threads = 4)")
ax.legend()
ax.grid(True)

# ============================================================
# GRAPH 3: Latency vs Thread Count (Message Size = 1024 bytes)
# ============================================================

threads = [1, 2, 4, 8]

lat_a1 = [2.445, 3.199, 2.241, 5.384]
lat_a2 = [4.469, 2.735, 2.465, 5.437]
lat_a3 = [2.342, 4.400, 3.845, 4.710]

ax = axs[1, 0]
ax.plot(threads, lat_a1, marker='o', label="Two-Copy (A1)")
ax.plot(threads, lat_a2, marker='s', label="One-Copy (A2)")
ax.plot(threads, lat_a3, marker='^', label="Zero-Copy (A3)")

ax.set_xlabel("Thread Count")
ax.set_ylabel("Average Latency (microseconds)")
ax.set_title("Latency vs Thread Count (Message Size = 1024 bytes)")
ax.legend()
ax.grid(True)

for x, y in zip(threads, lat_a1):
    ax.annotate(f"{y}", (x, y), textcoords="offset points", xytext=(0,5), ha='center')
for x, y in zip(threads, lat_a2):
    ax.annotate(f"{y}", (x, y), textcoords="offset points", xytext=(0,5), ha='center')
for x, y in zip(threads, lat_a3):
    ax.annotate(f"{y}", (x, y), textcoords="offset points", xytext=(0,5), ha='center')

# ============================================================
# GRAPH 4: CPU Cycles per Byte vs Message Size (Threads = 4)
# ============================================================

cycles_a1 = [40.68, 14.22, 7.26, 3.06]
cycles_a2 = [21.03, 2.82, 1.91, 1.36]
cycles_a3 = [19.93, 3.06, 1.98, 1.38]

ax = axs[1, 1]
ax.plot(msg_size, cycles_a1, marker='o', label="Two-Copy (A1)")
ax.plot(msg_size, cycles_a2, marker='s', label="One-Copy (A2)")
ax.plot(msg_size, cycles_a3, marker='^', label="Zero-Copy (A3)")

ax.set_xlabel("Message Size (bytes)")
ax.set_ylabel("CPU Cycles per Byte")
ax.set_title("CPU Cycles per Byte vs Message Size (Threads = 4)")
ax.legend()
ax.grid(True)

for x, y in zip(msg_size, cycles_a1):
    ax.annotate(f"{y}", (x, y), textcoords="offset points",
                xytext=(-10, -10), ha='right', color='tab:blue')
for x, y in zip(msg_size, cycles_a2):
    ax.annotate(f"{y}", (x, y), textcoords="offset points",
                xytext=(0, 12), ha='center', color='tab:orange')
for x, y in zip(msg_size, cycles_a3):
    ax.annotate(f"{y}", (x, y), textcoords="offset points",
                xytext=(10, -5), ha='left', color='tab:green')


fig.text(0.5, 0.01,
         "System: Ubuntu Linux, Kernel 6.8.0-94-generic, x86_64, TCP, perf tool",
         ha='center')

plt.tight_layout()
plt.show()
