# OS Main report

This project has been carried out by:
Albert Kirk - s256201
Eyup Erman - s245038
Hashim Khuraam - s255969
Magnus Dragheim - s255528
Sam Golpasand - s256281

## Main flow

The entry point is the `main` function in `main.c`. It checks for a port number in the command-line arguments, safely exits if none is given, and runs `startServer()`. We implemented it this way to maintain high cohesion and low coupling, allowing us to swap out the server functionality without changing `main`.

Inside `utils/tcpHandler.c`, `startServer()` configures the server file descriptor by creating a TCP socket, accepting any IP address, binding it to the user-given port, and listening on that port. It then initializes the scheduler chosen in the `Makefile` (the priority-based scheduler, detailed in the report below) and spawns worker threads equal to `CORE_COUNT` using `workerThread()`.


Once initialized, the server enters an infinite `while` loop to accept incoming requests. For each request, it reads the contents and saves the client's return address, the request buffer, and the priority level into a `Request` struct, which is then pushed to the scheduler backlog. While the priority field in the struct is redundant since the buffer already stores it, we kept it for convenience.


The priority scheduler uses an array of 16 `Queue`s called `priorityQueue[]`, where each queue tracks its `Request` tasks along with `head`, `tail`, and total `count` variables. Because arrays are 0-indexed, we subtract 1 from a task's priority to find its index—for example, priority level 4 tasks go to `priorityQueue[3]`. The conditional mutexes are also initialized in `schedulerInit()` (called earlier in `tcpHandler.c`).


When pushing a job, we calculate its target index (`priority - 1`), lock the queue, insert the task, and increment `tail` and `count`. To wrap around and reuse freed space at the front of the circular buffer, `tail` is updated using modulo queue size. Finally, we signal the `notEmpty` flag condition to wake any idle worker threads.


Conversely, `pop` locks the mutex and scans `priorityQueue[]` from high to low priority to find the first queue with waiting jobs. It saves the job, increments `head` using the same modulo logic, signals that the queue is no longer full so waiting threads can push, and returns the job via pass-by-reference.

Next, `workerThread()` handles decryption and responses. Each worker repeatedly pops a batch of requests from the scheduler and calls `cacheLookup()` in `utils/cache.c`. The cache is a fixed array of 4096 entries—each storing a hash, its answer, and a state (empty, pending, or done)—protected by a single mutex. On a cache miss, the worker marks an empty slot as pending, releases the lock, and runs `decrypt()`. Afterwards, `cacheInsert()` stores the answer, marks the entry done, and broadcasts on a condition variable. If another worker looks up the same hash while it is pending, it waits on that condition variable instead of duplicating the search; if it is already done, the answer is returned immediately. Finally, the worker sends the answer to the client and closes the socket (explored further in the cache experiment below).


Overall, this design follows a producer-consumer pattern. The main thread acts as the producer by accepting requests and pushing them to the scheduler, while the worker threads act as consumers by receiving, decrypting, and sending back the answers.