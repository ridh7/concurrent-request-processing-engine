import pandas as pd
import matplotlib.pyplot as plt
import sys
import os

csv_path = sys.argv[1] if len(sys.argv) > 1 else "benchmark.csv"
df = pd.read_csv(csv_path)

fig, axes = plt.subplots(2, 2, figsize=(14, 9))
fig.suptitle("Concurrent Engine — Benchmark Results", fontsize=14, fontweight="bold")

# 1. Throughput over time
ax = axes[0][0]
ax.plot(df["time_ms"] / 1000, df["throughput"] / 1000, color="tab:blue", linewidth=1.5)
ax.set_xlabel("Time (s)")
ax.set_ylabel("Throughput (K tasks/sec)")
ax.set_title("Throughput Over Time")
ax.grid(True, alpha=0.3)

# 2. Queue depth over time with overload events
ax = axes[0][1]
ax.plot(df["time_ms"] / 1000, df["queue_depth"], color="tab:orange", linewidth=1.5)
ax.set_xlabel("Time (s)")
ax.set_ylabel("Queue Depth")
ax.set_title("Queue Depth Over Time")
ax.grid(True, alpha=0.3)

# Shade overload regions
overload_changes = df["overload_events"].diff().fillna(0)
overload_times = df.loc[overload_changes > 0, "time_ms"] / 1000
for t in overload_times:
    ax.axvline(x=t, color="red", alpha=0.3, linestyle="--", linewidth=0.8)
if len(overload_times) > 0:
    ax.axvline(x=overload_times.iloc[0], color="red", alpha=0.3, linestyle="--",
               linewidth=0.8, label="Overload event")
    ax.legend()

# 3. Cumulative tasks processed
ax = axes[1][0]
ax.plot(df["time_ms"] / 1000, df["processed"] / 1000, color="tab:green", linewidth=1.5)
ax.set_xlabel("Time (s)")
ax.set_ylabel("Tasks Processed (K)")
ax.set_title("Cumulative Tasks Processed")
ax.grid(True, alpha=0.3)

# 4. Request type distribution over time
ax = axes[1][1]
ax.stackplot(
    df["time_ms"] / 1000,
    df["gets"] / 1000,
    df["puts"] / 1000,
    df["deletes"] / 1000,
    labels=["GETs (60%)", "PUTs (30%)", "DELETEs (10%)"],
    colors=["tab:cyan", "tab:purple", "tab:red"],
    alpha=0.7,
)
ax.set_xlabel("Time (s)")
ax.set_ylabel("Cumulative Requests (K)")
ax.set_title("Request Type Distribution")
ax.legend(loc="upper left")
ax.grid(True, alpha=0.3)

plt.tight_layout()

output_path = os.path.splitext(csv_path)[0] + ".png"
plt.savefig(output_path, dpi=150)
print(f"Saved to {output_path}")
plt.show()
