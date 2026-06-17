#!/usr/bin/env bash
#
# tests.sh - unified test runner for finalproject
#
# Runs:
#   1. Build (make)
#   2. CLI sanity check
#   3. Smoke tests for all data structures
#   4. Benchmark runs for all data structures across thread counts
#   5. Extra credit: no-spurious condition variable test
#
# Usage:
#   ./tests.sh
#
# Optional env vars:
#   SKIP_BUILD=1   -> do not run `make` (use existing binaries)

set -euo pipefail

# Always run from repo root (directory containing this script)
cd "$(dirname "$0")"

# -----------------------------
# Configuration
# -----------------------------

FINAL_BIN=./finalproject
CV_TEST_BIN=./cv_test

# All data structure names supported by --DS=
DATA_STRUCTURES=(
  "SGLStack"
  "SGLQueue"
  "Treiber"
  "MSQ"
  "FCStack"
  "FCQueue"
)

# Thread counts to test
THREAD_COUNTS_SMOKE=(1 2)
THREAD_COUNTS_BENCH=(1 2 4 8)

# Iterations per thread
ITERS_SMOKE=1000        # quick correctness smoke test
ITERS_BENCH=100000      # main performance run

# Logs
mkdir -p logs
TIMESTAMP="$(date +'%Y%m%d_%H%M%S')"
LOGFILE="logs/test_run_${TIMESTAMP}.log"

echo "=== Concurrent Containers Test Runner ==="
echo "Log file: ${LOGFILE}"
echo

# Everything goes to both stdout and logfile
exec > >(tee -a "${LOGFILE}") 2>&1

# -----------------------------
# Step 1: Build (unless skipped)
# -----------------------------
if [[ "${SKIP_BUILD-0}" -ne 1 ]]; then
  echo "[STEP] Building project with make..."
  make
  echo
else
  echo "[STEP] SKIP_BUILD=1 -> skipping make"
  echo
fi

# Check binaries exist
if [[ ! -x "${FINAL_BIN}" ]]; then
  echo "[ERROR] ${FINAL_BIN} not found or not executable."
  exit 1
fi

if [[ ! -x "${CV_TEST_BIN}" ]]; then
  echo "[WARN] ${CV_TEST_BIN} not found or not executable (extra credit test will be skipped)."
fi

# -----------------------------
# Step 2: CLI sanity check
# -----------------------------
echo "[STEP] CLI sanity check: ${FINAL_BIN} -h"
if ! ${FINAL_BIN} -h >/dev/null 2>&1; then
  echo "[WARN] -h did not return success; printing help output:"
  ${FINAL_BIN} -h || true
else
  echo "[OK] -h reported usage successfully."
fi
echo

# -----------------------------
# Step 3: Smoke tests (correctness)
# -----------------------------
echo "[STEP] Smoke tests (correctness, small iterations)"
echo "      Threads: ${THREAD_COUNTS_SMOKE[*]}, Iters/thread: ${ITERS_SMOKE}"
echo

for ds in "${DATA_STRUCTURES[@]}"; do
  for t in "${THREAD_COUNTS_SMOKE[@]}"; do
    echo "[SMOKE] DS=${ds} threads=${t} iters=${ITERS_SMOKE}"
    ${FINAL_BIN} -t "${t}" -i "${ITERS_SMOKE}" --DS="${ds}"
    echo
  done
done

echo "[STEP] Smoke tests completed."
echo

# -----------------------------
# Step 4: Benchmark tests
# -----------------------------
echo "[STEP] Benchmark tests (main results)"
echo "      Threads: ${THREAD_COUNTS_BENCH[*]}, Iters/thread: ${ITERS_BENCH}"
echo

for ds in "${DATA_STRUCTURES[@]}"; do
  echo "=== Benchmark: DS=${ds} ==="
  for t in "${THREAD_COUNTS_BENCH[@]}"; do
    echo "[BENCH] DS=${ds} threads=${t} iters=${ITERS_BENCH}"
    ${FINAL_BIN} -t "${t}" -i "${ITERS_BENCH}" --DS="${ds}"
  done
  echo
done

echo "[STEP] Benchmark tests completed."
echo

# -----------------------------
# Step 5: Extra credit - NoSpuriousCV
# -----------------------------
if [[ -x "${CV_TEST_BIN}" ]]; then
  echo "[STEP] Extra Credit: testing NoSpuriousCV via ${CV_TEST_BIN}"
  ${CV_TEST_BIN}
  echo
else
  echo "[STEP] Skipping NoSpuriousCV test (binary not present)."
  echo
fi

echo "=== All tests completed successfully ==="
echo "Log written to: ${LOGFILE}"
