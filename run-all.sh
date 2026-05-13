#!/bin/bash
# Run the AQM Battle simulation for all three algorithms
# Must be executed from an ns-3 installation directory where
# the scratch/aqm-battle.cc file is placed.

for aqm in DropTail RED CoDel; do
    echo "Running with AQM=$aqm..."
    ./ns3 run "scratch/aqm-battle --aqm=${aqm}"
done
echo "All simulations complete."
