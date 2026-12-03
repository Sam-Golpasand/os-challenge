# Project structure

The project structure is basically a main file in the root, which is our main access point, and two folders: `utils` and `schedulers`. The `utils` folder holds the functions needed by the server, like `tcpHandler.c`, which opens the socket and handles requests, and `decrypt.c`, which cracks the hash. The schedulers folder holds the different ways we can queue and choose requests and the `cache.c` for the cache logic.

Here is what the main files and folders do (made with AI):
```text
.
├── main.c                    # Starts the server
├── Makefile                  # Builds the server with the chosen scheduler
├── utils/
│   ├── tcpHandler.c/.h       # Opens the socket and handles incoming requests
│   ├── decrypt.c/.h          # Cracks the hashes
│   ├── cache.c/.h            # Stores answers so we can reuse them
│   └── lonesha256.h          # SHA-256 functions
├── schedulers/
│   ├── scheduler.h           # Shared scheduler interface
│   ├── fifo.c                # FIFO scheduler
│   ├── fifo_batch.c          # FIFO scheduler that pops batches
│   ├── prio.c                # Priority scheduler
│   └── prio_batch.c          # Priority scheduler that pops batches
```

In regard to the `Makefile`, we use a wildcard to include everything inside the `utils` folder, and then choose one scheduler implementation to build. The default is the priority scheduler. To try another one, run `make SCHED=fifo`, `make SCHED=fifo_batch`, or `make SCHED=prio_batch`. 

A lot of the boilerplate code in `tcpHandler.c` was inspired by [this YouTube tutorial](https://www.youtube.com/watch?v=set7R_bHG_k), with the changes needed for our project added by us. The `Makefile` was also made by us and adapted from material from the 02322 Machine-oriented Programming course.

