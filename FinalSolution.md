# Final Report os-challenge

This project has been carried out by:
Albert Kirk - s256201
Eyup Erman
Hashim Khuraam - s____
Magnus Dregheim
Sam Golpasand - s256281



## Main structure

The entry point for the project is the main function in `main.c`. It first checks if there are any command line arguments, for the port number, and safely exits if there isn't any port given. Thereafter it runs the `startServer()` function. We implemented it this way to maintain high cohesion and low coupling since now we can swap out the server functionality without changing the main function.

After running the startServer function - making sure to pass in the user given port - we begin to configure the server file descriptor inside of `utils/tcpHandler.c`. We start by creating the socket, tell it to use the TCP protocol, accept any ip address connecting to our particular point and attach it to the user given port number and finally start listening on that port. 

We then initialize the scheduler given in the `Makefile`. For the final project we have carried out an experiment and chosen the priority based scheduler. Read the report for more details. We then start creating workers equal to the core count set in the `CORE_COUNT` variable. The workers use the `workerThread()` function which we will talk about later. 

Now our server is ready to start accepting requests. We go inside the infinite while loop to continue accepting new requests. When a new request comes, we start by reading the contents of the requests and saving it to our `Request` struct. We save the clients return address, the buffer with the request and its priority level. This Request is then pushed to the chosen scheduler backlog.

It is important to note that the priority in the struct is a bit redundant and could easily be ommitted since the buffer already stores the data for it. We just decided that it was fine to leave for convenience sake.

The priority scheduler then builds an array of 16 `Queue`s. Each of these queues carry the tasks `Request`, a counter for the head, tail and a total count for the queue. As i previously mentioned there are 16 of these queues in an array called `priorityQueue[]`. We use the indexes og this array as a stand in for the priority level of that certain task. Thus all priority level 4 tasks gets sent to the `priorityQueue[3]` queue. We then initialize the conditional mutex's in the `schedulerInit()` function. This has already been called in `tcpHandler.c` but deserves to be mentioned again.  

When a specific job gets pushed, we start by calculating what index we need to insert the task into in the `priorityQueue[]` array. Since arrays are 0 indexed we just minus the priority by 1. 

We then lock our queue and start with adding our task to the queue by mapping the request to the queue request in the correct index and increament the tail and total count. Something to point out in this function is the way tail is manages, since just because we have reached the end of the queue does not mean there might not be some space at the start of the queue which have finished and been popped. Therefore we take the modulo of the entire queue size. 

Since we just pushed a request to the queue, we also send out the notEmpty flag condition, just in case another thread was idle, waiting for the queue to fill up. 

Then we have the pop that first, locks the mutex, and searches each of the priority queues going from high to low priority, trying to find the first queue which has some waiting jobs. When it finds one, it saves that job, increaments head in a similair way the push function did with tail, and returns it to the requester using pass by reference. 

Since we just removed a request since we know for a fact that it isnt full and can safely tell any other workers waiting to push that it is safe to do so.


Now to the workerThreads which acutally facilitates the decryption and return of a task. 