
import pandas as pd
from pathlib import Path

# Project directories
ROOT = Path(".")
DATASETS = ROOT / "datasets"
RESULTS = ROOT / "results"
RESULTS.mkdir(exist_ok=True)

# Actual NS-3 simulation datasets
files = {
    "BASELINE": "network-defense-baseline.csv",
    "NORMAL": "network-defense-NORMAL.csv",
    "SYN_FLOOD": "network-defense-SYN_FLOOD.csv",
    "ICMP_FLOOD": "network-defense-ICMP_FLOOD.csv",
    "PORT_SCAN": "network-defense-PORT_SCAN.csv",
}

frames = []

for scenario, filename in files.items():
    path = DATASETS / filename

    if not path.exists():
        raise FileNotFoundError(f"Missing dataset: {path}")

    df = pd.read_csv(path)

    if df.empty:
        print(f"WARNING: {scenario} has no measurement rows.")
        continue

    df["scenario"] = scenario
    frames.append(df)

if not frames:
    raise RuntimeError("No simulation measurements were found.")

# Combine the original measurements without changing source CSV files
combined = pd.concat(frames, ignore_index=True)
combined.to_csv(RESULTS / "combined_traffic_dataset.csv", index=False)

# Calculate scenario-level metrics
summary = combined.groupby("scenario").agg(
    measured_flows=("flow_id", "count"),
    transmitted_packets=("tx_packets", "sum"),
    received_packets=("rx_packets", "sum"),
    lost_packets=("lost_packets", "sum"),
    transmitted_bytes=("tx_bytes", "sum"),
    received_bytes=("rx_bytes", "sum"),
    average_flow_throughput_mbps=("throughput_mbps", "mean"),
    average_record_delay_ms=("mean_delay_ms", "mean"),
).reset_index()

# Calculate packet loss from actual packet counts
summary["packet_loss_percent"] = (
    summary["lost_packets"] / summary["transmitted_packets"] * 100
).fillna(0)

summary.to_csv(RESULTS / "scenario_summary.csv", index=False)

# Print results
print("\n=== NETWORK DEFENSE SIMULATION ANALYSIS ===")
print(summary.to_string(index=False))

print("\nGenerated files:")
print("- results/combined_traffic_dataset.csv")
print("- results/scenario_summary.csv")
print("\nAnalysis completed successfully.")
