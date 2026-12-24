# Project Change Log

All modifications were executed in small, reversible stages with verified backups created before editing existing files. Original four-node simulation sources, measured CSV datasets, FlowMonitor files, and NetAnim animation traces were **preserved unchanged**.

---

## Stage 1 — NetAnim Label Rendering Fixes (2026-12-24)

**Root causes identified:**
- Node descriptions (`src/animnode.cpp`) used `ItemIgnoresTransformations` with no explicit font size (default ~12 pt) and `bottomRight()` placement touching node circles.
- Link descriptions (`src/animlink.cpp`) drew `font.setPointSize(2)` in unscaled scene coordinates, producing oversized diagonal text across the 8-node `ENHANCED` view.

**Files backed up to `/home/vijay/netanim/backups/`** (two-step edit; all 6 files in that folder match NetAnim Git `HEAD` `8ea5b8b` byte-for-byte via SHA-256):
- Initial pass (4 files for node-description fixes): `animnode.h.before-label-fix`, `animnode.cpp.before-label-fix` (identical SHA-256 to pre-existing `animnode.cpp.before-font-adjustment`), `animatorscene.cpp.before-label-fix`, `animatormode.cpp.before-label-fix`.
- Follow-up pass after visual pixel inspection (5th file for oversized link descriptions): `animlink.cpp.before-label-fix`.

**Files modified in `/home/vijay/netanim/src/`:**
- `animnode.h`, `animnode.cpp`: Set node-description font to `7 pt`, black text, `1.0` document margin; added `updateDescriptionPosition()` placing labels cleanly below each node circle (`rect.left()`, `rect.bottom() + 0.10 * height`).
- `animatorscene.cpp`, `animatormode.cpp`: Replaced `setPos(sceneBoundingRect().bottomRight())` calls with `animNode->updateDescriptionPosition()`.
- `animlink.cpp`: Centered link descriptions along each link midpoint, oriented left-to-right, using rotation-invariant inverse view scaling (`1.0 / std::hypot(m11, m12)`) at `7 pt` screen size in dark gray, offset 4 px above the link line.

**Verification performed:**
- Rebuilt `/home/vijay/netanim/build/netanim` cleanly (Qt6, 0 warnings, 0 errors, timestamp `2026-12-24 05:02:42 UTC`).
- Offscreen launch smoke test exited cleanly on timeout (`124`).
- Rendered both `network-defense-enhanced-animation.xml` and `network-defense-COMBINED-animation.xml` via Qt6 offscreen test harness at `t = 0`, `t = 4.0 s`, and 75% zoom-out: **0 circle–label overlaps, 0 label–label overlaps**, visible moving packet metadata (`ICMP: type=8 code=0`, `TCP:[SYN] S=0 A=0`).

*Note:* Statistics fonts, packet movement, timeline, playback, zoom, and selection logic were untouched.

---

## Stage 2 — Enhanced Eight-Node Sync, Topology Diagram & Repo Cleanup (2026-12-24)

**Enhanced files copied into `submission/Network-Defense-Project/` (SHA-256 verified):**
- `source/network-defense-enhanced.cc` (`2e8f6cba…081c297`)
- `datasets/network-defense-ENHANCED.csv` (`5e341d01…13b55`)
- `datasets/network-defense-ENHANCED.flowmon` (`87267262…11d46d`)
- `visualization/network-defense-enhanced-animation.xml` (`2e2b6b2d…a4d43`)

**New diagram added (existing `results/network_topology.png` untouched):**
- `analysis/create_enhanced_topology.py` (syntax checked and executed).
- `results/enhanced_topology.png` (645 KB, 300 DPI; visually inspected — zero overlapping labels, exact IPs/subnets/ports/colors matching `network-defense-enhanced.cc`).

**Backup files safely relocated out of submission repo:**
- All 11 `.before-*` files copied to `/home/vijay/network-simulation/backups/repo-before-cleanup/`, individually SHA-256 verified, and only then removed from the repository:
  - `README.md.before-combined-update`
  - `REPORT.md.before-combined-update`
  - `REPORT.md.before-final-review`
  - `REPORT.md.before-throughput-correction`
  - `analysis/analyze_network.py.before-dataset-path-fix`
  - `results/combined_traffic_dataset.csv.before-analysis-test`
  - `results/delay_comparison.png.before-graph-test`
  - `results/packet_comparison.png.before-graph-test`
  - `results/packet_loss_comparison.png.before-graph-test`
  - `results/scenario_summary.csv.before-analysis-test`
  - `results/throughput_comparison.png.before-graph-test`

**Preservation check:** All 23 pre-existing four-node submission files passed `sha256sum -c` unchanged.

---

## Stage 3 — Non-Destructive Verification (2026-12-24)

All tests ran in isolated temporary directories (`/tmp/stage3_py`, `/tmp/stage3_ns3`); zero submission or NS-3 files were modified.

- **Python syntax check (`py_compile`):** PASS on all 4 scripts (`analyze_network.py`, `generate_graphs.py`, `create_topology.py`, `create_enhanced_topology.py`).
- **Python isolated execution:** PASS — regenerated `combined_traffic_dataset.csv` and `scenario_summary.csv` matched `submission/results/` byte-for-byte; verified `COMBINED` and `ENHANCED` remain excluded from `combined_traffic_dataset.csv`; generated all 6 PNGs cleanly; independent math check passed (`< 1e-9` tolerance).
- **NS-3 build check:** PASS — all 5 targets up to date (`ninja: no work to do`).
- **NS-3 live execution tests (`--no-build --cwd=/tmp/stage3_ns3`):** PASS — `BASELINE`, `NORMAL`, `SYN_FLOOD`, `ICMP_FLOOD`, `PORT_SCAN`, `COMBINED`, and `ENHANCED` all executed and matched their stored submission CSVs **byte-for-byte**. (`network-defense-visual` binary checked; live re-run was not executed in Stage 3, though its 4 existing XML traces passed XML validation.)
- **Animation XML validation:** PASS — all 6 XML files valid `netanim-3.109` (`NORMAL`, `ICMP_FLOOD`, `SYN_FLOOD`, `PORT_SCAN`, `COMBINED`, `enhanced`).
- **FlowMonitor XML vs CSV validation:** PASS — all 7 `.flowmon` files valid and matched non-ICMP CSV packet sums exactly (`ICMP_FLOOD.flowmon` has 0 flows as expected; ICMP uses `PingReport`).
- **`BASELINE` label discrepancy confirmed:** `source/network-defense.cc:176` writes `"NORMAL"` into `datasets/network-defense-baseline.csv`; `analysis/analyze_network.py` explicitly overrides it to `"BASELINE"` in `results/combined_traffic_dataset.csv` and `results/scenario_summary.csv`.
- **Submission integrity check:** All 37 existing submission files passed `sha256sum -c` unchanged.

---

## Stage 4 — Documentation & Demo Guide (2026-12-24)

**Pre-edit backups saved to `/home/vijay/network-simulation/backups/stage4-before-docs/`:**
- `README.md.before-stage4`
- `REPORT.md.before-stage4`

**Files updated / created:**
- `README.md` (updated): Complete project overview, 3-group separation, prerequisites, exact WSL2 build/run/NetAnim/Python commands, GitHub link, `BASELINE` note, and documentation links.
- `REPORT.md` (updated): Preserved 4-node individual & `COMBINED` sections; added 8-node `ENHANCED` topology & results; embedded `network_topology.png` and `enhanced_topology.png`; verified exact ICMP packet loss (`15 / 600 = 2.500000%`, noting `Ping` console integer truncation to `2%`); documented NetAnim fixes, `BASELINE` discrepancy, Stage 3 verification, and honest limitations.
- `documentation/DEMO_GUIDE.md` (created): Live NIT Warangal demo sequence, exact commands, NetAnim walkthrough, and professor Q&A.
- `documentation/CHANGELOG.md` (created): This record.

**Safeguards maintained:** No simulation sources, datasets, `.flowmon` files, animation XMLs, graphs, topology diagrams, or `.gitignore` were altered. No Git commits, pushes, resets, or history rewrites were performed.

---

## Known Limitations / Items Preserved Intentionally

- No standalone `UDP_FLOOD` scenario (runs inside `COMBINED` and `ENHANCED` only).
- `SYN_FLOOD` uses 20 repeated short TCP `BulkSend` connection attempts, not raw forged SYN packets.
- `PORT_SCAN` attempts connections across ports `5000–5019` without port-state classification.
- No IDS, attack classifier, or blocking/mitigation mechanism is implemented.
- Raw `datasets/network-defense-baseline.csv` keeps `"NORMAL"` in its `scenario` column per Option A preservation decision.
- `network-defense-visual` was built and its 4 XML outputs validated, but it was not re-executed live during Stage 3.
