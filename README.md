# AQM Battle: Performance of Queue Management Algorithms in ns-3

A network simulation project comparing three active queue management (AQM) algorithms – **DropTail**, **RED**, and **CoDel** – under mixed TCP/UDP traffic over a bottleneck link.

## Motivation
Modern networks must balance high throughput for bulk transfers with low latency for real-time applications like voice or video. This project simulates such a scenario and evaluates how each AQM algorithm performs in terms of:
- TCP throughput (bulk data)
- UDP delay (real-time traffic)
- UDP packet loss

## Topology
Client 0 (TCP) ─┐
Client 1 (UDP) ─┼─ Left Router ── Bottleneck (10 Mbps, 20 ms) ── Right Router ─┬─ Server 0 (TCP)
Client 2 ─┘ └─ Server 1 (UDP)
text
- **Bottleneck link:** 10 Mbps bandwidth, 20 ms one-way delay
- **All other links:** 1 Gbps, 2 ms delay
- **Traffic:**  
  - TCP NewReno bulk flow (unlimited)  
  - CBR over UDP at 500 kbps (packet size 1000 bytes)

## Algorithms Evaluated
| Algorithm  | Behaviour |
|------------|-----------|
| **DropTail** | Simple FIFO with tail drop when queue is full |
| **RED**     | Random early detection – probabilistic drops before queue fills |
| **CoDel**    | Controlled delay – drops packets that exceed a target sojourn time |

## Repository Structure
├── aqm-battle.cc # ns-3 simulation script
├── run-all.sh # Bash script to run all three AQM variants
├── plot_results.py # Python script to generate comparison charts
├── results-*.csv # Output metrics (created by simulation)
├── tcp_throughput.png # Plot: TCP throughput comparison
├── udp_delay.png # Plot: UDP mean delay comparison
├── udp_loss.png # Plot: UDP packet loss comparison
└── README.md
text

## Prerequisites
- **ns-3** (version 3.41 or later) installed and built
- **Python 3** with the following packages (installable via pip/venv):
  - `matplotlib`
  - `pandas`
  - `numpy`

## How to Run

1. **Place the simulation script inside ns-3**  
   Copy `aqm-battle.cc` into the `scratch/` directory of your ns 3 installation.

2. **Copy the run script**  
   Place `run-all.sh` in the ns 3 root folder (where the `ns3` script is located).

3. **Make the run script executable and execute it**  
   ```bash
   chmod +x run-all.sh
   ./run-all.sh
This will run the simulation three times (DropTail, RED, CoDel) and produce three CSV files:
results-DropTail.csv, results-RED.csv, results-CoDel.csv.
4.	Generate the plots
bash
python3 plot_results.py
Three PNG charts will be created in the same directory.
Results
https://tcp_throughput.png
https://udp_delay.png
https://udp_loss.png
Key findings:
•	DropTail: Highest TCP throughput, but excessive UDP delay and loss due to buffer filling.
•	RED: Moderately lower TCP throughput, but significantly reduced UDP latency.
•	CoDel: Keeps UDP delay extremely low (~2 ms) while maintaining >80% of DropTail’s TCP throughput – the best trade off for mixed traffic.
Technologies
•	ns-3 – discrete-event network simulator
•	C++ – simulation logic
•	Python (Pandas, Matplotlib) – data parsing and visualisation
Author
Mahya Tavasoli – Master’s student in Information & Communication Systems



