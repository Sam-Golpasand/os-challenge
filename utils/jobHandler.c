#include "jobHandler.h"
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "cache.h"
#include "schedulers/scheduler.h"


Request job(uint8_t buffer) {
    uint64_t start, end;
    memcpy(&start, buffer + 32, sizeof(start));
    memcpy(&end, buffer + 40, sizeof(end));
    start = be64toh(start);
    end = be64toh(end);


    uint64_t cached;
    if (cacheLookupReady(buffer, &cached) &&
        be64toh(cached) >= start && be64toh(cached) < end) {
        send(newSocket, &cached, sizeof(cached), 0);
        close(newSocket);
        continue;
        }

    // nothing to search
    if (end <= start) {
        uint64_t zero = 0;
        send(newSocket, &zero, sizeof(zero), 0);
        close(newSocket);
        continue;
    }

    // create the shared job. The worker that finishes it frees it.
    Job *job = calloc(1, sizeof(Job));
    if (job == NULL) {
        close(newSocket);
        continue;
    }
    job->client = newSocket;
    memcpy(job->hash, buffer, 32);
    job->priority = buffer[48] < 1 ? 1 : (buffer[48] > 16 ? 16 : buffer[48]);
    job->next = start;
    job->end = end;
}