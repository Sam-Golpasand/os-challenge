#!/bin/sh
#
# Run this on the client VM.
# It runs the client 3 times and saves the scores in results.csv.
#
# How to use:
#     sh experiments/thread-count/run_client.sh 4
# Use the same number of threads as the server.

THREADS=${1:?usage: run_client.sh <threads>}

# Same settings as run-client-final.sh, but only 100 requests so it is faster.
# The seeds are fixed, so every test gets the same requests.
PATHTOCOMMON=/home/vagrant/os-challenge-common
SERVER=192.168.101.10
PORT=5003
TOTAL=100
START=0
DIFFICULTY=30000000
REP_PROB_PERCENT=20
DELAY_US=600000
PRIO_LAMBDA=1.5
SEEDS="1111 2222 3333"

# Make the logs folder and results.csv
DIR=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$DIR/logs"
CSV="$DIR/results.csv"
[ -f "$CSV" ] || echo "threads,seed,reliability,score" > "$CSV"

# Find the client program
ARCH=$(uname -m)
[ "$ARCH" = "aarch64" ] && ARCH=arm64
CLIENT="$PATHTOCOMMON/$ARCH/bin/linux/client"
if [ ! -x "$CLIENT" ]; then
    echo "Client binary not found at $CLIENT" >&2
    exit 1
fi

# Run the client once for each seed
for SEED in $SEEDS; do
    LOG="$DIR/logs/threads${THREADS}_seed${SEED}.txt"
    echo ">>> threads=$THREADS seed=$SEED"
    "$CLIENT" $SERVER $PORT $SEED $TOTAL $START $DIFFICULTY \
        $REP_PROB_PERCENT $DELAY_US $PRIO_LAMBDA > "$LOG"

    # Get the reliability and score from the last line of the output
    RELIABILITY=$(grep "^Results:" "$LOG" | tail -1 | awk '{print $2}')
    SCORE=$(grep "^Results:" "$LOG" | tail -1 | awk '{print $3}')
    echo "    reliability=$RELIABILITY score=$SCORE"
    echo "$THREADS,$SEED,$RELIABILITY,$SCORE" >> "$CSV"
done
