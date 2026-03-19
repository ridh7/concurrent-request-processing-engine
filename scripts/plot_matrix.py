import pandas as pd
import matplotlib.pyplot as plt
import numpy as np
import sys
import os

csv_path = sys.argv[1] if len(sys.argv) > 1 else "benchmarks/matrix/summary.csv"
df = pd.read_csv(csv_path)

fig, axes = plt.subplots(1, 2, figsize=(16, 6))
fig.suptitle("Producer vs Worker Scaling", fontsize=14, fontweight="bold")

# 1. Line plot: throughput vs workers, one line per producer count
ax = axes[0]
for p in sorted(df["producers"].unique()):
    subset = df[df["producers"] == p].sort_values("workers")
    ax.plot(subset["workers"], subset["throughput"] / 1000, marker="o",
            linewidth=2, label=f"{p} producers")
ax.set_xlabel("Workers")
ax.set_ylabel("Throughput (K tasks/sec)")
ax.set_title("Throughput vs Workers (by producer count)")
ax.set_xticks(sorted(df["workers"].unique()))
ax.legend()
ax.grid(True, alpha=0.3)

# 2. Heatmap: workers x producers -> throughput
ax = axes[1]
pivot = df.pivot(index="producers", columns="workers", values="throughput")
pivot_k = pivot / 1000

im = ax.imshow(pivot_k.values, cmap="YlGn", aspect="auto")

ax.set_xticks(range(len(pivot_k.columns)))
ax.set_xticklabels(pivot_k.columns)
ax.set_yticks(range(len(pivot_k.index)))
ax.set_yticklabels(pivot_k.index)
ax.set_xlabel("Workers")
ax.set_ylabel("Producers")
ax.set_title("Throughput Heatmap (K tasks/sec)")

# Annotate cells with values
for i in range(len(pivot_k.index)):
    for j in range(len(pivot_k.columns)):
        val = pivot_k.values[i, j]
        ax.text(j, i, f"{val:.0f}K", ha="center", va="center",
                fontsize=10, fontweight="bold")

plt.colorbar(im, ax=ax, label="K tasks/sec")
plt.tight_layout()

output_path = os.path.join(os.path.dirname(csv_path), "matrix.png")
plt.savefig(output_path, dpi=150)
print(f"Saved to {output_path}")
plt.show()
