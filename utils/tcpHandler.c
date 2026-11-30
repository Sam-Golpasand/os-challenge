#include <endian.h>

#include "tcpHandler.h"
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "decrypt.h"
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include "cache.h"
#include "schedulers/scheduler.h"

// Number of worker threads in the pool. Can be overridden at compile time
// (e.g. `make THREADS=4`), which is used by the thread-count experiment
// in experiments/thread-count/.
#ifndef CORE_COUNT
#define CORE_COUNT 16
#endif

// Maximum number of hash calculations per chunk
#ifndef CHUNK_SIZE
#define CHUNK_SIZE 10000
#endif

void *workerThread(void *arg) {
    (void)arg;

    Request batch[MAX_BATCH_SIZE];

    while (1) {
        int n = schedulerPop(batch, MAX_BATCH_SIZE);

        for (int i = 0; i < n; i++) {

            uint64_t answer = 0;
            Request *task = &batch[i];
            int hit = 0;

            // Initialize a new request
            if (!task->started) {

                uint64_t start;
                uint64_t end;

                memcpy(&start, task->buffer + 32, sizeof(start));
                memcpy(&end, task->buffer + 40, sizeof(end));

                task->next = be64toh(start);
                task->started = 1;

                // Check for a completed cache result
                hit = cacheLookupReady(task->buffer, &answer);

                // Validate the cached answer
                hit = hit &&
                      be64toh(answer) >= task->next &&
                      be64toh(answer) < be64toh(end);
            }

            // Perform chunk-based processing
            if (!hit) {

                int result;

                do {
                    result = decryptChunk(
                        task->buffer,
                        &answer,
                        &task->next,
                        CHUNK_SIZE
                    );

                } while (result == 2 &&
                         !schedulerTryPush(*task));

                // Request has been returned to the queue
                if (result == 2) {
                    continue;
                }

                // Cache successful results
                if (result == 0) {
                    cacheInsert(task->buffer, answer);
                } else {
                    answer = 0;
                }
            }

            // Send the completed answer
            send(task->client, &answer, sizeof(answer), 0);

            // Close the connection
            close(task->client);
        }
    }

    return NULL;
}


int startServer(int port) {

    // The serverFD is used for the initialization of the port. It is basically our setting for
    // what port to use and listen on, and basically just waits for new connections.
    // An important thing about serverFD is that it acts as an API between our program and the OS
    // so we actually just use it like a pointer that tells the os what to do
    // The NewSocket is the one we use for comunnication. When the serverFD sees a new connection
    // incoming, we use an accept() function which creates a newSocket which will overwrite the one below
    int serverFD, newSocket;

    struct sockaddr_in address;
    int addrlen = sizeof(address);

    // create a socket and check if it is created properly
    if ((serverFD = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
       printf("Server couldn't create a socket");
      exit(EXIT_FAILURE);
    }

    int opt = 1;
    // change the options for the socket
    // The reason for the opt variable is that the function expects an address.
    if ((setsockopt(serverFD, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) < 0) {
        perror("setsocketopt failed");
        exit(EXIT_FAILURE);
    }

    // This tell us to use the TCP (AD_INET) and accept any ip address like the specs say.
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    // Here we bind the socket using the serverFD on to the address. The size of the address is also given
    if (bind(serverFD, (struct sockaddr *)&address, sizeof(address)) < 0) {
        printf("bind failed");
        exit(EXIT_FAILURE);
    }

    // Here we actually start to listen using the serverFD setting we have made.
    // Note that the integer we give is the queue length accepted. If it surpasses 10 we deny them

    if (listen(serverFD, 10000) < 0) {
        printf("Failed to listen");
        exit(EXIT_FAILURE);
    }

    schedulerInit();

    pthread_t workers[CORE_COUNT];

    for (int i = 0; i < CORE_COUNT; i++) {
        if (pthread_create(&workers[i], NULL, workerThread, NULL) != 0) {
            perror("Failed to create threads");
            exit(EXIT_FAILURE);
        }
    }

    while(1) {

        if ((newSocket = accept(serverFD, (struct sockaddr *)&address, (socklen_t *)&addrlen)) < 0) {
            perror("accept failed");
            continue;
        }

        uint8_t buffer[49] = {0};

        // Since read() function doesnt gaurentee all 49 bytes gets read, we have to add that
        // safety ourselves. 
        size_t total = 0;
        while (total < sizeof(buffer)) {
            ssize_t n = read(newSocket, buffer + total, sizeof(buffer) - total);
            if (n < 0 && errno == EINTR) {
                continue;
            }
            if (n <= 0) {
                break;
            }
            total += n;
        }
        if (total < sizeof(buffer)) {
            close(newSocket);
            continue;
        }

        Request task;
        task.client = newSocket;
        memcpy(task.buffer, buffer, 49);
        task.priority = buffer[48];

        // Initialize chunk processing
        task.next = 0;
        task.started = 0;

        schedulerPush(task);
    }

    return 0;
}
