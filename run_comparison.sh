#!/bin/bash

# ==========================================
# GEM5 BATCH EXPERIMENT SCRIPT (PARALLEL)
# ==========================================

# 1. CONFIGURATION
# Path to GEM5 binary (Standard Docker path)
GEM5_BIN="/gem5/build/X86/gem5.opt"

# Python configuration script
CONFIG_SCRIPT="gem5_config.py"

# Parallelism control (4, 3, 2, or 1) to run simulations in parallel 
CORE_COUNT=4

# Validate CORE_COUNT and convert to integer PARALLEL (only allow 1-4)
if [[ "$CORE_COUNT" =~ ^[1-4]$ ]]; then
  PARALLEL=$CORE_COUNT
else
  echo "Invalid CORE_COUNT ('$CORE_COUNT'). Allowed values: 4, 3, 2, 1. Falling back to 1."
  PARALLEL=1
fi

# List of workloads (The file name and path to the bin files)
WORKLOADS=(
  "workload/matrix_multiplication"
  "workload/quicksort"
  "workload/breadth_first_search"
  "workload/streaming"
)

# List of Replacement Policies to test
POLICIES=("LRU" "FIFO" "Random" "RRIP")

# ==========================================
# 2. EXECUTION LOOP
# ==========================================

echo "--- Starting Parallel Simulation (up to $PARALLEL job(s) at once) ---"

# Counter to track active background jobs
count=0

# Function to run a single simulation
run_sim() {
  local WLOAD=$1
  local POLICY=$2
  local WNAME=$(basename "$WLOAD")
  local OUT_DIR="m5out/${WNAME}/${POLICY}"
  local TAG="[$WNAME/$POLICY]"

  echo "[START] $WNAME using $POLICY..."
  mkdir -p "$OUT_DIR"

  # Run GEM5: send GEM5 stdout through a prefixer and tee to file so prints appear live in terminal
  # suppress GEM5 stderr
  stdbuf -oL "$GEM5_BIN" --outdir="$OUT_DIR" "$CONFIG_SCRIPT" \
    --cmd="$WLOAD" \
    --l2_policy="$POLICY" 2>/dev/null \
    | awk -v tag="$TAG" '{ print tag " " $0; fflush() }' \
    | tee "$OUT_DIR/bin_stdout.txt"

  echo "[DONE]  $WNAME using $POLICY"
}

# Nested loops to go through every combination of workload and policy
for WLOAD in "${WORKLOADS[@]}"; do
  for POLICY in "${POLICIES[@]}"; do
  
  if [ "$PARALLEL" -le 1 ]; then
    # Run sequentially (foreground)
    run_sim "$WLOAD" "$POLICY"
  else
    # Run in background
    run_sim "$WLOAD" "$POLICY" &
    ((count++))

    # If PARALLEL jobs, wait for them to finish before starting more
    if [ $((count % PARALLEL)) -eq 0 ]; then
      echo "--- Batch of $PARALLEL running... waiting for completion ---"
      wait
    fi
  fi

  done
done

# Wait for any remaining background jobs (only needed when PARALLEL > 1)
if [ "$PARALLEL" -gt 1 ]; then
  wait
fi

echo "=========================================="
echo "All experiments completed successfully."
echo "Parallelism used: $PARALLEL"
echo "Results are stored in the 'm5out' folder."
echo "=========================================="