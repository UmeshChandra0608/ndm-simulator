"""Generate a topology diagram for the enhanced eight-node NS-3 simulation.

Matches /home/vijay/network-simulation/ns-3/scratch/network-defense-enhanced.cc
without modifying the original four-node topology diagram (results/network_topology.png).
"""

import matplotlib
matplotlib.use("Agg")

import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch
from pathlib import Path

output = Path("results/enhanced_topology.png")
output.parent.mkdir(parents=True, exist_ok=True)

fig, ax = plt.subplots(figsize=(15.5, 9.8))
ax.set_xlim(0, 15.5)
ax.set_ylim(0, 9.8)
ax.axis("off")


def draw_node(x, y, w, h, title, details, edge_color, fill_color, title_size=10.5, detail_size=8.2):
    box = FancyBboxPatch(
        (x, y),
        w,
        h,
        boxstyle="round,pad=0.08,rounding_size=0.14",
        linewidth=2.0,
        edgecolor=edge_color,
        facecolor=fill_color,
        zorder=3,
    )
    ax.add_patch(box)
    ax.text(
        x + w / 2,
        y + h * 0.72,
        title,
        ha="center",
        va="center",
        fontsize=title_size,
        fontweight="bold",
        color="#1a1a1a",
        zorder=4,
    )
    ax.text(
        x + w / 2,
        y + h * 0.33,
        details,
        ha="center",
        va="center",
        fontsize=detail_size,
        color="#222222",
        linespacing=1.28,
        zorder=4,
    )


# Six independent traffic sources (left column, Node 0 at top -> Node 5 at bottom)
# Exact colors match NetAnim node colors in network-defense-enhanced.cc
sources = [
    (
        "Node 0: Normal TCP Client",
        "10.1.1.1 | BulkSend -> Port 5000\nSendSize: 1024 B | 2.0–10.0 s",
        "#2878dc",
        "#edf4fd",
        "10.1.1.0/24  (5 Mbps, 2 ms)",
    ),
    (
        "Node 1: Normal UDP Client",
        "10.1.2.1 | OnOff 1 Mbps -> Port 6000\nPacketSize: 1024 B | 2.0–10.0 s",
        "#28aa64",
        "#ebf9f1",
        "10.1.2.0/24  (5 Mbps, 2 ms)",
    ),
    (
        "Node 2: TCP Connection Attempts",
        "10.1.3.1 | 20x BulkSend -> Port 5000\nMaxBytes: 1 B (0.1 s step) | 3.0–8.5 s",
        "#f08c1e",
        "#fef4e7",
        "10.1.3.0/24  (5 Mbps, 2 ms)",
    ),
    (
        "Node 3: ICMP Echo Request Flood",
        "10.1.4.1 | Ping 600 pkts -> 10.1.7.2\n1024 B, 10 ms interval | 3.0–9.0 s",
        "#9650c8",
        "#f5eefb",
        "10.1.4.0/24  (5 Mbps, 2 ms)",
    ),
    (
        "Node 4: UDP Flood Source",
        "10.1.5.1 | OnOff 2 Mbps -> Port 6001\nPacketSize: 1024 B | 3.0–9.0 s",
        "#dc3c3c",
        "#fdecec",
        "10.1.5.0/24  (5 Mbps, 2 ms)",
    ),
    (
        "Node 5: TCP Port Scanner",
        "10.1.6.1 | 20x BulkSend -> Ports 5000–5019\nMaxBytes: 1 B (0.15 s step) | 3.0–8.5 s",
        "#8c643c",
        "#f6f1eb",
        "10.1.6.0/24  (5 Mbps, 2 ms)",
    ),
]

src_x, src_w, src_h = 0.45, 3.85, 1.05
y_positions = [7.65, 6.28, 4.91, 3.54, 2.17, 0.80]

# Router (Node 6) and Server (Node 7)
router_x, router_y, router_w, router_h = 8.05, 3.90, 2.45, 1.75
server_x, server_y, server_w, server_h = 12.60, 3.70, 2.50, 2.15

draw_node(
    router_x, router_y, router_w, router_h,
    "Node 6: Router",
    "IPv4 Global Routing\n10.1.1.2 – 10.1.6.2\n10.1.7.1 (to server)",
    "#e6aa28", "#fff9e6", title_size=11.5, detail_size=8.6,
)

draw_node(
    server_x, server_y, server_w, server_h,
    "Node 7: Server",
    "10.1.7.2\nTCP Sink: 5000\nUDP Sink: 6000\nUDP Flood Sink: 6001\n(0.5–11.0 s)",
    "#b42828", "#fceaea", title_size=11.5, detail_size=8.6,
)

# Draw sources and links to router
router_left_x = router_x
router_center_y = router_y + router_h / 2

for idx, (title, details, edge, fill, subnet_label) in enumerate(sources):
    y = y_positions[idx]
    draw_node(src_x, y, src_w, src_h, title, details, edge, fill)

    start = (src_x + src_w, y + src_h / 2)
    # Fan connection points cleanly along the left edge of the router box
    target_y = router_y + router_h * (0.86 - idx * 0.144)
    end = (router_left_x, target_y)

    ax.annotate(
        "",
        xy=end,
        xytext=start,
        arrowprops=dict(arrowstyle="<->", linewidth=1.8, color=edge),
        zorder=2,
    )

    # Place subnet label near the left-middle of each link (clear of router fan-in)
    lx = start[0] + (end[0] - start[0]) * 0.42
    ly = start[1] + (end[1] - start[1]) * 0.42 + 0.18
    ax.text(
        lx, ly, subnet_label,
        ha="center", va="bottom",
        fontsize=7.6, color="#333333",
        bbox=dict(boxstyle="round,pad=0.14", facecolor="white", edgecolor="none", alpha=0.88),
        zorder=5,
    )

# Router -> Server link
ax.annotate(
    "",
    xy=(server_x, router_center_y),
    xytext=(router_x + router_w, router_center_y),
    arrowprops=dict(arrowstyle="<->", linewidth=2.4, color="#333333"),
    zorder=2,
)
ax.text(
    (router_x + router_w + server_x) / 2,
    router_center_y + 0.25,
    "10.1.7.0/24\n5 Mbps | 2 ms",
    ha="center", va="bottom",
    fontsize=8.3, color="#222222",
    bbox=dict(boxstyle="round,pad=0.16", facecolor="white", edgecolor="none", alpha=0.92),
    zorder=5,
)

# Titles and academic note
ax.text(
    7.75, 9.35,
    "Enhanced Eight-Node NS-3 Network Defense Demonstration",
    ha="center", va="center",
    fontsize=16.5, fontweight="bold", color="#111111",
)
ax.text(
    7.75, 8.95,
    "Separate demonstration topology: 6 independent traffic sources  ->  central router (Node 6)  ->  server (Node 7)",
    ha="center", va="center",
    fontsize=10.2, color="#444444",
)

# Subtle legend / scope box
ax.text(
    7.75, 0.28,
    "Simulation duration: 12.0 s  |  All links: Point-to-Point, 5 Mbps, 2 ms  |  Source: source/network-defense-enhanced.cc  |  "
    "Note: Simulated traffic patterns only (no IDS/blocking or raw forged SYN)",
    ha="center", va="center",
    fontsize=8.1, color="#555555",
)

plt.tight_layout()
plt.savefig(output, dpi=300, bbox_inches="tight")
plt.close()
print(f"Enhanced topology diagram created: {output}")
