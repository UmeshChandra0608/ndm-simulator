# Live Academic Demonstration Guide (NIT Warangal)

Use this step-by-step guide during your professor demonstration. It cleanly separates **NS-3 simulation execution**, **generated datasets**, **NetAnim visual playback**, and **Python analysis** — with exact WSL2 commands that actually work in your environment.

---

## Pre-Demo Checklist (5 Minutes Before Presenting)

1. Open your **Ubuntu 24.04 WSL2** terminal.
2. Confirm both folders are accessible:
   ```bash
   ls /home/vijay/network-simulation/ns-3/scratch/network-defense*.cc
   ls /home/vijay/network-simulation/submission/Network-Defense-Project/visualization/*.xml
   ```
3. Confirm the patched NetAnim executable exists:
   ```bash
   ls -lh /home/vijay/netanim/build/netanim
   ```
4. Pre-open two diagram images (or view them from Windows Explorer / Ubuntu viewer):
   - `results/network_topology.png` (original 4-node topology)
   - `results/enhanced_topology.png` (enhanced 8-node topology)

---

## Step-by-Step Demonstration Sequence (~8–10 Minutes)

### Step 1: Project Introduction & Topologies (1 min)
Explain clearly:
> "This is a runnable NS-3 network simulation project that generates real TCP, UDP, and ICMP packet traffic, exports FlowMonitor and ICMP PingReport statistics to CSV datasets, replays actual packet events in NetAnim, and analyzes the individual experiments in Python."

Show **`results/network_topology.png`** first (original 4-node assignment topology):
- Node 0: TCP client (`10.1.1.1`)
- Node 1: UDP / ICMP client (`10.1.2.1`)
- Node 2: Router (IPv4 forwarding)
- Node 3: Server (`10.1.3.2`, TCP `:5000`, UDP `:6000`, UDP flood `:6001` in `COMBINED`)
- All links: `5 Mbps`, `2 ms` delay.

Then show **`results/enhanced_topology.png`** (separate 8-node demonstration topology):
- Each of the 6 traffic generators gets its **own node (`0–5`) and dedicated link** into Router (`Node 6`) → Server (`Node 7`, `10.1.7.2`), making every traffic source independently visible in NetAnim.

---

### Step 2: Live NS-3 Simulation Run & Dataset Output (2 min)
Run into `/tmp/demo-run` so your verified submission datasets are never overwritten:

```bash
cd /home/vijay/network-simulation/ns-3
mkdir -p /tmp/demo-run
./ns3 run --no-build --cwd=/tmp/demo-run network-defense-enhanced
```

**What to point out in the terminal output:**
- `Total nodes: 8`, `Traffic sources: 6`, `Router node ID: 6`, `Server node ID: 7`.
- `FlowMonitor records: 84` (82 TCP + 2 UDP).
- `ICMP transmitted: 600`, `ICMP received: 585`, `ICMP average RTT: 149.53 ms`.
- **Important nuance to mention proactively:** NS-3's `Ping` console prints integer-truncated `2% packet loss`, while the **exact loss is `15 / 600 = 2.500000%`**, which is what the CSV exports.

Inspect a few lines of the generated CSV:
```bash
head -n 8 /tmp/demo-run/network-defense-enhanced.csv
tail -n 3 /tmp/demo-run/network-defense-enhanced.csv
```
Point out:
- Rows with `flow_id >= 1`: FlowMonitor TCP/UDP records (including reverse-direction TCP ACK flows!).
- Last row (`flow_id = 0`, `protocol = ICMP`): separate `PingReport` summary row, because standard IPv4 FlowMonitor did not record ICMP flows.

*(Optional: you can also run any original 4-node scenario live if asked!)*
```bash
./ns3 run --no-build --cwd=/tmp/demo-run "network-defense-attacks --scenario=NORMAL"
./ns3 run --no-build --cwd=/tmp/demo-run "network-defense-attacks --scenario=SYN_FLOOD"
./ns3 run --no-build --cwd=/tmp/demo-run "network-defense-attacks --scenario=ICMP_FLOOD"
./ns3 run --no-build --cwd=/tmp/demo-run "network-defense-attacks --scenario=PORT_SCAN"
./ns3 run --no-build --cwd=/tmp/demo-run network-defense-combined
```

---

### Step 3: NetAnim Visual Playback — Enhanced 8-Node Animation (3 min)
Launch the patched NetAnim GUI:
```bash
/home/vijay/netanim/build/netanim
```

1. Click the **Open XML** icon (top-left folder icon).
2. Open:
   `/home/vijay/network-simulation/submission/Network-Defense-Project/visualization/network-defense-enhanced-animation.xml`
3. Uncheck the **Grid** toggle for a clean white background (Nodes 4 & 5 sit at negative Y coordinates above the `(0, 0)` grid).
4. Click **Play** (optionally slow the update-rate slider slightly so individual packets are easy to follow).

**What to point out as real packets move:**
- **Node 0 (`TCP CLIENT :5000`, blue)** — starts at `t = 2.0 s`, continuous `BulkSend` traffic toward server port `5000` (with return ACKs).
- **Node 1 (`UDP CLIENT :6000`, green)** — starts at `t = 2.0 s`, `1 Mbps` constant UDP flow toward port `6000`.
- **Node 2 (`TCP ATTEMPTS`, orange)** — starts at `t = 3.0 s`, 20 repeated short TCP connection attempts (`MaxBytes = 1`).
- **Node 3 (`ICMP FLOOD`, purple)** — starts at `t = 3.0 s`, `Ping` Echo Requests (`ICMP: type=8 code=0`) every `10 ms` and Echo Replies back from server.
- **Node 4 (`UDP FLOOD :6001`, red)** — starts at `t = 3.0 s`, `2 Mbps` UDP stream toward port `6001` (driving bottleneck congestion on the router→server link).
- **Node 5 (`PORT SCAN`, brown)** — starts at `t = 3.0 s`, sequential TCP connection attempts across ports `5000–5019`.
- **Node 6 (`ROUTER`, gold)** → **Node 7 (`SERVER`, dark red)** — all 6 streams converge on the single `5 Mbps` bottleneck link (`10.1.7.0/24`).
- Emphasize: **These are genuine NS-3-recorded packet events (`18,820` events), not a static image or manual animation.**

*(Optional: open `visualization/network-defense-COMBINED-animation.xml` to compare the 4-node concurrent layout with the 8-node view.)*

---

### Step 4: Python Analysis & Graphs (2 min)
Run the analysis pipeline from the submission repository root:

```bash
cd /home/vijay/network-simulation/submission/Network-Defense-Project
python3 analysis/analyze_network.py
python3 analysis/generate_graphs.py
```

Explain what the professor sees:
- `results/combined_traffic_dataset.csv` and `results/scenario_summary.csv` merge **only the 5 individual 4-node experiments** (`BASELINE`, `NORMAL`, `SYN_FLOOD`, `ICMP_FLOOD`, `PORT_SCAN`).
- `COMBINED` and `ENHANCED` stay **separate** in `datasets/` and are not mixed into `results/combined_traffic_dataset.csv`.
- Show the 4 generated graphs in `results/`:
  - `packet_loss_comparison.png`
  - `throughput_comparison.png` *(note: arithmetic mean per flow record, not aggregate network throughput)*
  - `delay_comparison.png` *(note: `ICMP_FLOOD` is RTT, whereas TCP/UDP are one-way FlowMonitor delay)*
  - `packet_comparison.png` *(note: includes reverse-direction TCP flows for `NORMAL`/`BASELINE`/`SYN_FLOOD`/`PORT_SCAN`)*

---

## Likely Professor Questions & Accurate Answers

### Q1: "Is `SYN_FLOOD` a real SYN flood attack?"
> "No. It models repeated short TCP connection attempts using 20 `BulkSend` instances with `MaxBytes = 1` directed at port `5000`. It is not a raw forged SYN packet flood and does not exhaust an operating-system TCP backlog."

### Q2: "Where is the standalone `UDP_FLOOD` experiment?"
> "There is no standalone `UDP_FLOOD` scenario in `network-defense-attacks.cc`. The `2 Mbps` UDP flood traffic to port `6001` is implemented inside both the 4-node `COMBINED` simulation and the 8-node `ENHANCED` demonstration, where it visibly drives bottleneck packet loss (~14%)."

### Q3: "Why does `network-defense-ICMP_FLOOD.flowmon` have 0 flows?"
> "NS-3's standard IPv4 `FlowMonitor` classifier did not produce flow records for ICMP in this configuration. Instead, we attached a callback to the `Ping` application's `Report` trace and exported ICMP metrics as a separate summary row (`flow_id = 0`) in the CSV. Its delay value is round-trip time (RTT), not one-way delay."

### Q4: "Why do `BASELINE` and `NORMAL` show identical numbers, and why does the raw `network-defense-baseline.csv` say `NORMAL`?"
> "Both use equivalent 4-node TCP (`BulkSend`) + UDP (`OnOff 1 Mbps`) configurations, so they produce identical counts (`11,622 Tx / 11,618 Rx / 4 Lost`). In `source/network-defense.cc` line 176, the raw CSV writer mistakenly outputs `NORMAL` as the `scenario` label. We preserved the original file unchanged for traceability and documented it openly. `analysis/analyze_network.py` sets the scenario name from its dictionary key, so `results/combined_traffic_dataset.csv` and `results/scenario_summary.csv` correctly label it `BASELINE`."

### Q5: "Did your simulation detect or block the attacks?"
> "No. This project focuses on network simulation, traffic generation, monitoring/measurement, dataset generation, and visualization. An intrusion detection system (IDS), automated classifier, firewall, or blocking mechanism is listed as future work, not implemented functionality."

### Q6: "Why is `ENHANCED` ICMP packet loss `2.5%` in the CSV but `2%` in the console output?"
> "Because `600` transmitted minus `585` received equals `15` lost packets: `15 / 600 × 100 = 2.5%`. NS-3's `Ping` console summary truncates that percentage to an integer (`2%`), whereas our CSV exporter computes the exact floating-point value `2.500000%`."

### Q7: "Why does `PORT_SCAN` show 40 rows and `0%` packet loss?"
> "20 destination ports (`5000–5019`) each create 2 FlowMonitor TCP flows — forward and reverse — producing 40 rows. Zero packet loss simply reflects very light packet volume (`92` packets total) over an uncongested `5 Mbps` link; it does not mean the scan was blocked or detected. The current code also does not classify ports as open or closed."

### Q8: "How do the `COMBINED` (4-node) and `ENHANCED` (8-node) runs compare?"
> "Both run the exact same 6 traffic generators simultaneously. In `COMBINED`, clients share Node 0 and Node 1 links; in `ENHANCED`, each source has its own dedicated `5 Mbps / 2 ms` link to the router (`Node 6`). Because congestion mainly occurs on the shared `router → server` link, the measurements are very close (UDP flood loss `14.14%` vs `14.00%`; ICMP loss `2.50%` in both; ICMP avg RTT `150.07 ms` vs `149.53 ms`)."

### Q9: "Why did you modify NetAnim?"
> "Stock NetAnim rendered node descriptions in default desktop font size at `bottomRight()` overlapping node circles, and rendered link descriptions with `font.setPointSize(2)` in unscaled scene coordinates (creating giant diagonal text on the 8-node view). We made minimal, backed-up Qt6 fixes in `animnode.*`, `animatorscene.cpp`, `animatormode.cpp`, and `animlink.cpp` so both node and link labels draw cleanly at `7 pt` without modifying packet playback or simulation data."

---

## Cleanup After the Demo

```bash
rm -rf /tmp/demo-run
```
