# AQM Battle: Performance of Queue Management Algorithms in ns-3

A network simulation project comparing **DropTail**, **RED**, and **CoDel** under mixed traffic (TCP bulk + UDP real-time) over a bottleneck link.

## Motivation
Modern networks must balance high throughput for bulk data with low latency for interactive applications. This project evaluates three queue management strategies to understand their trade-offs.

## Topology
Dumbbell network with 3 clients, 2 routers (bottleneck between them), and 2 servers:
- Bottleneck: 10 Mbps, 20 ms delay
- All other links: 1 Gbps, 2 ms
- 1 TCP NewReno bulk flow
- 1 CBR-over-UDP flow (500 kbps, simulating video/VoIP)

## How to Run
1. **Install ns-3** (version 3.41 used) and place `aqm-battle.cc` in the `scratch/` folder of your ns‑3 installation.
2. Copy `run-all.sh` into the ns‑3 root and make it executable:
   ```bash
   chmod +x run-all.sh
   ./run-all.sh
Generate CSVs (results-DropTail.csv, results-RED.csv, results-CoDel.csv).

Plot the results:

bash
python3 plot_results.py
Results
Key observations:

CoDel keeps UDP delay extremely low (~2 ms) while still delivering good TCP throughput.

DropTail gives the highest TCP throughput but causes excessive UDP latency/saturation.

RED provides a middle-ground, reducing delay compared to DropTail but not as aggressively as CoDel.

https://tcp_throughput.png
https://udp_delay.png
https://udp_loss.png

## Technologies
ns-3 – discrete-event network simulator

C++ – simulation script

Python (Pandas, Matplotlib) – data analysis and plotting


## Author
Mahya Tavasoli – Master’s student in Information & Communication Systems



