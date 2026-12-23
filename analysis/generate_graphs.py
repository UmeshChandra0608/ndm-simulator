
import pandas as pd
import matplotlib.pyplot as plt
from pathlib import Path

RESULTS = Path("results")
SUMMARY_FILE = RESULTS / "scenario_summary.csv"

if not SUMMARY_FILE.exists():
    raise FileNotFoundError("scenario_summary.csv not found. Run analyze_network.py first.")

df = pd.read_csv(SUMMARY_FILE)

# Keep a consistent scenario order
scenario_order = [
    "BASELINE",
    "NORMAL",
    "ICMP_FLOOD",
    "SYN_FLOOD",
    "PORT_SCAN"
]

df["scenario"] = pd.Categorical(
    df["scenario"],
    categories=scenario_order,
    ordered=True
)
df = df.sort_values("scenario")

def create_bar_graph(column, title, ylabel, filename):
    plt.figure(figsize=(10, 6))
    plt.bar(df["scenario"].astype(str), df[column])
    plt.title(title)
    plt.xlabel("Simulation Scenario")
    plt.ylabel(ylabel)
    plt.xticks(rotation=20)
    plt.grid(axis="y", linestyle="--", alpha=0.5)
    plt.tight_layout()
    plt.savefig(RESULTS / filename, dpi=300)
    plt.close()
    print(f"Created: results/{filename}")

# Graph 1: Packet loss
create_bar_graph(
    "packet_loss_percent",
    "Packet Loss Comparison",
    "Packet Loss (%)",
    "packet_loss_comparison.png"
)

# Graph 2: Average flow throughput
create_bar_graph(
    "average_flow_throughput_mbps",
    "Average Flow Throughput Comparison",
    "Average Flow Throughput (Mbps)",
    "throughput_comparison.png"
)

# Graph 3: Average recorded delay
create_bar_graph(
    "average_record_delay_ms",
    "Average Recorded Delay Comparison",
    "Average Recorded Delay (ms)",
    "delay_comparison.png"
)

# Graph 4: Transmitted vs received packets
plt.figure(figsize=(10, 6))
x = range(len(df))
width = 0.38

plt.bar(
    [i - width / 2 for i in x],
    df["transmitted_packets"],
    width,
    label="Transmitted"
)
plt.bar(
    [i + width / 2 for i in x],
    df["received_packets"],
    width,
    label="Received"
)

plt.title("Transmitted vs Received Packets")
plt.xlabel("Simulation Scenario")
plt.ylabel("Number of Packets")
plt.xticks(list(x), df["scenario"].astype(str), rotation=20)
plt.legend()
plt.grid(axis="y", linestyle="--", alpha=0.5)
plt.tight_layout()
plt.savefig(RESULTS / "packet_comparison.png", dpi=300)
plt.close()

print("Created: results/packet_comparison.png")
print("\nAll four graphs generated successfully.")

