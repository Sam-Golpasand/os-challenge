//
// Created by Albi :0 on 03/12/2026.
//
#include "scheduler.h"

#include <pthread.h>

#define QUEUE_CAPACITY 16384

typedef struct {
    Job *queue[QUEUE_CAPACITY];
    int head;
    int tail;
    int count;
} Queue;

static Queue priorityQueue[16];
static int totalCount;

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t notFull = PTHREAD_COND_INITIALIZER;
static pthread_cond_t notEmpty = PTHREAD_COND_INITIALIZER;

void schedulerInit() {
    totalCount = 0;
    for (int i = 0; i < 16; i++) {
        priorityQueue[i].count = 0;
        priorityQueue[i].head = 0;
        priorityQueue[i].tail = 0;
    }
}

void schedulerPush(Job *job) {
    Queue *q = &priorityQueue[job->priority - 1];

    pthread_mutex_lock(&lock);

    while (q->count == QUEUE_CAPACITY) {
        pthread_cond_wait(&notFull, &lock);
    }

    q->queue[q->tail] = job;
    q->tail = (q->tail + 1) % QUEUE_CAPACITY;
    q->count++;
    totalCount++;

    pthread_cond_signal(&notEmpty);
    pthread_mutex_unlock(&lock);
}

// Remove the job at the front of a queue. Caller must hold the lock.
static void removeHead(Queue *q) {
    q->head = (q->head + 1) % QUEUE_CAPACITY;
    q->count--;
    totalCount--;
    pthread_cond_signal(&notFull);
}

void schedulerPopChunk(Chunk *out) {
    pthread_mutex_lock(&lock);

    while (totalCount == 0) {
        pthread_cond_wait(&notEmpty, &lock);
    }

    for (int i = 15; i >= 0; i--) {
        Queue *q = &priorityQueue[i];
        if (q->count == 0) {
            continue;
        }

        // The job at the front is the one being worked on. We do NOT remove
        // it: other workers can take the next chunk of the same job.
        Job *job = q->queue[q->head];

        uint64_t left = job->end - job->next;
        uint64_t size = left > CHUNK_SIZE ? CHUNK_SIZE : left;

        out->job = job;
        out->lo = job->next;
        out->hi = job->next + size;

        job->next = out->hi;
        job->outstanding++;

        // Nothing left to hand out, so the job leaves the queue.
        if (job->next >= job->end) {
            removeHead(q);
        }
        break;
    }

    pthread_mutex_unlock(&lock);
}

int schedulerChunkDone(Chunk *chunk, int foundIt, uint64_t answer) {
    Job *job = chunk->job;
    Queue *q = &priorityQueue[job->priority - 1];
    int finish = 0;

    pthread_mutex_lock(&lock);

    job->outstanding--;

    if (foundIt && !job->found) {
        job->answer = answer;
        __atomic_store_n(&job->found, 1, __ATOMIC_RELAXED);

        // No more chunks should be handed out. If the job is still in the
        // queue, it must be at the front, so we can remove it right here.
        if (job->next < job->end) {
            job->next = job->end;
            removeHead(q);
        }
    }

    // Last worker out sends the reply.
    if (job->outstanding == 0 && job->next >= job->end) {
        finish = 1;
    }

    pthread_mutex_unlock(&lock);
    return finish;
}