# Thread count experiment – how to run

This experiment tests how many worker threads make the server fastest.
We try 1, 2, 4, 8 and 16 threads.

You need the two Vagrant VMs: `server` and `client`.
Run all commands from the root of this repository.

## Steps

Do these steps for each number of threads (1, 2, 4, 8, 16).
The example uses 4.

1. On the **server** VM, build and start the server with 4 threads:

   ```sh
   sh experiments/thread-count/run_server.sh 4
   ```

2. On the **client** VM, run the client. Use the same number:

   ```sh
   sh experiments/thread-count/run_client.sh 4
   ```

   This runs the client 3 times (one time per seed). Each run takes about 1 minute.

3. When the client is done, stop the server with **Ctrl+C**.

4. Go back to step 1 with the next number of threads.

## Results

- `results.csv` – the reliability and score for each run. A lower score is better.
- `logs/` – the full client output for each run.
