# Network Defense and Monitoring Simulation (ndm-simulator)

An academic **NS-3** network simulation project developed for coursework at **NIT Warangal**. It builds runnable C++ simulations with normal TCP/UDP traffic and simulated attack-like traffic patterns, exports real packet/flow measurements (FlowMonitor + ICMP `PingReport`) to CSV datasets, visualizes genuine packet events in **NetAnim**, and analyzes the individual experiments in Python (Pandas + Matplotlib).

**GitHub Repository:** https://github.com/UmeshChandra0608/ndm-simulator

> **Academic Scope Notice:** All experiments run strictly inside NS-3. There are **no real network attacks**, **no raw forged SYN packet flood**, **no standalone `UDP_FLOOD` scenario** (UDP flood runs inside `COMBINED` and `ENHANCED` only), **no open/closed port-state classifier**, and **no intrusion detection, blocking, or mitigation system (IDS/firewall)** implemented in this repository.

---

## Project Structure

```text
Network-Defense-Project/
├── source/
│   ├── network-defense.cc               # Original 4-node baseline simulation
│   ├── network-defense-attacks.cc       # Original 4-node individual scenarios
│   ├── network-defense-visual.cc        # 4-node individual scenarios with NetAnim XML output
│   ├── network-defense-combined.cc      # 4-node concurrent COMBINED simulation
│   └── network-defense-enhanced.cc      # Separate 8-node ENHANCED demonstration (6 sources)
├── datasets/
│   ├── network-defense-baseline.csv / .flowmon
│   ├── network-defense-NORMAL.csv / .flowmon
│   ├── network-defense-SYN_FLOOD.csv / .flowmon
│   ├── network-defense-ICMP_FLOOD.csv / .flowmon
│   ├── network-defense-PORT_SCAN.csv / .flowmon
│   ├── network-defense-COMBINED.csv / .flowmon     # 4-node concurrent run
│   └── network-defense-ENHANCED.csv / .flowmon     # 8-node demonstration run
├── visualization/
│   ├── network-defense-NORMAL-animation.xml
│   ├── network-defense-SYN_FLOOD-animation.xml
│   ├── network-defense-ICMP_FLOOD-animation.xml
│   ├── network-defense-PORT_SCAN-animation.xml
│   ├── network-defense-COMBINED-animation.xml
│   └── network-defense-enhanced-animation.xml
├── analysis/
│   ├── analyze_network.py               # Merges the 5 individual 4-node CSVs & summarizes
│   ├── generate_graphs.py               # Generates 4 comparison bar charts
│   ├── create_topology.py               # Generates 4-node topology diagram
│   └── create_enhanced_topology.py      # Generates 8-node enhanced topology diagram
├── results/
│   ├── combined_traffic_dataset.csv     # Merged individual experiments (NOT the COMBINED run)
│   ├── scenario_summary.csv             # Summary of the 5 individual experiments
│   ├── packet_loss_comparison.png
│   ├── throughput_comparison.png
│   ├── delay_comparison.png
│   ├── packet_comparison.png
│   ├── network_topology.png             # 4-node topology diagram
│   └── enhanced_topology.png            # 8-node enhanced topology diagram
├── documentation/
│   ├── DEMO_GUIDE.md                    # Step-by-step live demo guide & professor Q&A
│   └── CHANGELOG.md                     # Change log & backup references
├── README.md
└── REPORT.md                            # Complete technical project report
```

---

## Three Distinct Experiment Groups

Keep these three groups clearly separate when analyzing or presenting results:

1. **Original Four-Node Individual Experiments** (`network-defense.cc`, `network-defense-attacks.cc`, `network-defense-visual.cc`):
   - `BASELINE`, `NORMAL`, `SYN_FLOOD`, `ICMP_FLOOD`, `PORT_SCAN`.
   - Merged by `analysis/analyze_network.py` into `results/combined_traffic_dataset.csv` and summarized in `results/scenario_summary.csv`.
2. **Original Four-Node Concurrent `COMBINED` Simulation** (`network-defense-combined.cc`):
   - Runs normal TCP, normal UDP, UDP flood (`:6001`), ICMP Echo Requests, repeated TCP connection attempts, and TCP port scan (`5000–5019`) **simultaneously** on the 4-node topology.
   - Stored separately in `datasets/network-defense-COMBINED.csv` (not merged into `results/combined_traffic_dataset.csv`).
3. **Enhanced Eight-Node `ENHANCED` Demonstration** (`network-defense-enhanced.cc`):
   - Separate demonstration topology giving **each of the 6 traffic generators its own dedicated node (`Nodes 0–5`) and link (`5 Mbps, 2 ms`)** into the router (`Node 6`) and server (`Node 7`).
   - Stored separately in `datasets/network-defense-ENHANCED.csv` and `visualization/network-defense-enhanced-animation.xml` (not merged into `results/combined_traffic_dataset.csv`).

---

## Prerequisites (WSL2 Ubuntu 24.04)

- **Windows 11 + WSL2 Ubuntu 24.04** (with WSLg enabled for NetAnim GUI playback)
- **NS-3 (`3-dev`)** built in `/home/vijay/network-simulation/ns-3`
- **C++ compiler toolchain** (`g++`, `cmake`, `ninja` or `make`)
- **NetAnim (Qt6 build)** at `/home/vijay/netanim/build/netanim`
- **Python 3** with `pandas` and `matplotlib` (tested with `pandas 2.1.4`, `matplotlib 3.6.3`)

---

## Quick Start — Exact WSL2 Commands

### 1. Copy source files into NS-3 `scratch/` (if setting up fresh)

```bash
cd /home/vijay/network-simulation/submission/Network-Defense-Project
cp source/*.cc /home/vijay/network-simulation/ns-3/scratch/
```

### 2. Build the simulations

```bash
cd /home/vijay/network-simulation/ns-3
./ns3 build network-defense network-defense-attacks network-defense-visual network-defense-combined network-defense-enhanced --jobs=2
```

Expected result: all targets build cleanly (or report `ninja: no work to do.` if already up to date).

### 3. Run the simulations (safe temporary output folder example)

To test without overwriting any existing files inside `ns-3/`, pass `--cwd`:

```bash
cd /home/vijay/network-simulation/ns-3
mkdir -p /tmp/ndm-test

./ns3 run --no-build --cwd=/tmp/ndm-test network-defense
./ns3 run --no-build --cwd=/tmp/ndm-test "network-defense-attacks --scenario=NORMAL"
./ns3 run --no-build --cwd=/tmp/ndm-test "network-defense-attacks --scenario=SYN_FLOOD"
./ns3 run --no-build --cwd=/tmp/ndm-test "network-defense-attacks --scenario=ICMP_FLOOD"
./ns3 run --no-build --cwd=/tmp/ndm-test "network-defense-attacks --scenario=PORT_SCAN"
./ns3 run --no-build --cwd=/tmp/ndm-test network-defense-combined
./ns3 run --no-build --cwd=/tmp/ndm-test network-defense-enhanced
```

To generate the 4 individual NetAnim animation XML traces from `network-defense-visual.cc`:

```bash
./ns3 run --no-build --cwd=/tmp/ndm-test "network-defense-visual --scenario=NORMAL"
./ns3 run --no-build --cwd=/tmp/ndm-test "network-defense-visual --scenario=SYN_FLOOD"
./ns3 run --no-build --cwd=/tmp/ndm-test "network-defense-visual --scenario=ICMP_FLOOD"
./ns3 run --no-build --cwd=/tmp/ndm-test "network-defense-visual --scenario=PORT_SCAN"
```

### 4. Open and play simulations in NetAnim

```bash
/home/vijay/netanim/build/netanim
```

In the NetAnim window:
1. Click the **Open XML trace file** icon (top-left folder icon).
2. Select one of the XML files in `/home/vijay/network-simulation/submission/Network-Defense-Project/visualization/`, for example:
   - `network-defense-enhanced-animation.xml` (recommended 8-node view showing all 6 traffic sources clearly)
   - `network-defense-COMBINED-animation.xml` (4-node concurrent view)
   - `network-defense-NORMAL-animation.xml`, `SYN_FLOOD`, `ICMP_FLOOD`, or `PORT_SCAN`
3. Uncheck the **Grid** icon if you want a clean white background (helpful for `enhanced`, where Nodes 4 and 5 sit at negative Y coordinates above the `(0, 0)` grid).
4. Press **Play** and advance past `t = 2.0 s` (normal traffic starts) and `t = 3.0 s` (all 6 traffic streams active).

> **Important Reproducibility Note (NetAnim):** The improved node and link label rendering comes from a **locally modified NetAnim build outside this repository** (`/home/vijay/netanim/build/netanim`, with minimal fixes in `animnode.h`, `animnode.cpp`, `animatorscene.cpp`, `animatormode.cpp`, and `animlink.cpp`). **Cloning this repository alone does not install or apply those NetAnim modifications.** The animation XML files themselves are standard `netanim-3.109` traces and open in stock NetAnim, though link labels in `network-defense-enhanced-animation.xml` will appear oversized at zoomed-out views without the local NetAnim patch.

### 5. Run Python analysis and generate graphs

Run from the **submission repository root**:

```bash
cd /home/vijay/network-simulation/submission/Network-Defense-Project
python3 analysis/analyze_network.py
python3 analysis/generate_graphs.py
python3 analysis/create_topology.py
python3 analysis/create_enhanced_topology.py
```

These generate:
- `results/combined_traffic_dataset.csv` and `results/scenario_summary.csv` (from the 5 individual 4-node datasets only)
- `results/packet_loss_comparison.png`, `throughput_comparison.png`, `delay_comparison.png`, `packet_comparison.png`
- `results/network_topology.png` (4-node) and `results/enhanced_topology.png` (8-node)

---

## Known Raw CSV Labeling Note (`BASELINE`)

In `source/network-defense.cc` (line 176), the raw CSV writer outputs `"NORMAL"` instead of `"BASELINE"` in the `scenario` column of `datasets/network-defense-baseline.csv`. This original file is preserved intentionally to keep the baseline experiment unchanged. `analysis/analyze_network.py` explicitly assigns the `scenario` label from its dataset dictionary key (`"BASELINE"`), so `results/combined_traffic_dataset.csv` and `results/scenario_summary.csv` label it **`BASELINE`** accurately.

---

## Additional Documentation

- **Full Technical Report:** [REPORT.md](REPORT.md)
- **Live Demonstration Guide & Professor Q&A:** [documentation/DEMO_GUIDE.md](documentation/DEMO_GUIDE.md)
- **Project Change Log:** [documentation/CHANGELOG.md](documentation/CHANGELOG.md)
