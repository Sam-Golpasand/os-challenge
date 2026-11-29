#!/bin/sh
#
# Run this on the server VM.
# It builds the server with the number of threads you give it, and starts it.
#
# How to use:
#     sh experiments/thread-count/run_server.sh 4
# Stop the server with Ctrl+C when the test is done.

THREADS=${1:?usage: run_server.sh <threads> [port]}
PORT=${2:-5003}

make clean > /dev/null
make THREADS="$THREADS" || exit 1

echo "Server built with $THREADS worker threads, listening on port $PORT"
exec ./server "$PORT"
