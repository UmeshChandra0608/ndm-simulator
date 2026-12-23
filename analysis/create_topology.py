
import matplotlib
matplotlib.use("Agg")

import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch
from pathlib import Path

output = Path("results/network_topology.png")

fig, ax = plt.subplots(figsize=(13, 7))
ax.set_xlim(0, 13)
ax.set_ylim(0, 7)
ax.axis("off")

def draw_node(x, y, title, details):
    box = FancyBboxPatch(
        (x, y), 2.5, 1.5,
        boxstyle="round,pad=0.12",
        linewidth=1.8,
        edgecolor="black",
        facecolor="white"
    )
    ax.add_patch(box)
    ax.text(x + 1.25, y + 1.05, title,
            ha="center", va="center",
            fontsize=13, fontweight="bold")
    ax.text(x + 1.25, y + 0.48, details,
            ha="center", va="center",
            fontsize=9)

# Network nodes
draw_node(0.5, 4.5, "Node 0", "TCP Client\n10.1.1.1")
draw_node(0.5, 1.2, "Node 1", "UDP Client\n10.1.2.1")
draw_node(5.1, 2.85, "Node 2", "Router\nIPv4 Forwarding")
draw_node(10, 2.85, "Node 3", "Server\n10.1.3.2\nTCP: 5000 | UDP: 6000")

# Connections
connections = [
    ((3.0, 5.25), (5.1, 3.9)),
    ((3.0, 1.95), (5.1, 3.3)),
    ((7.6, 3.6), (10.0, 3.6))
]

for start, end in connections:
    ax.annotate(
        "",
        xy=end,
        xytext=start,
        arrowprops=dict(arrowstyle="<->", linewidth=2)
    )

# Link details
ax.text(3.7, 4.85, "10.1.1.0/24\n5 Mbps | 2 ms",
        ha="center", fontsize=9)
ax.text(3.7, 2.0, "10.1.2.0/24\n5 Mbps | 2 ms",
        ha="center", fontsize=9)
ax.text(8.8, 4.0, "10.1.3.0/24\n5 Mbps | 2 ms",
        ha="center", fontsize=9)

# Title and footer
ax.text(6.5, 6.5,
        "Network Defense and Monitoring Simulation",
        ha="center", fontsize=17, fontweight="bold")

ax.text(6.5, 0.35,
        "Four-node NS-3 topology | TCP and UDP traffic | Simulated attack scenarios",
        ha="center", fontsize=10)

plt.tight_layout()
plt.savefig(output, dpi=300, bbox_inches="tight")
plt.close()

print(f"Topology diagram created: {output}")
