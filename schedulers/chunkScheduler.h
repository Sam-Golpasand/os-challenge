#ifndef CHUNKSCHEDULER_H
#define CHUNKSCHEDULER_H

#include <stdint.h>

#ifndef CHUNK_SIZE
#define CHUNK_SIZE 10000
#endif

typedef struct Job {
    int client;
    uint8_t hash[32];
    uint8_t priority;
    uint64_t next;
    uint64_t end;
    int outstanding;
    int found;           // 1 when the answer is found (read without lock)
    uint64_t answer;
} Job;

typedef struct {
    Job *job;
    uint64_t low;
    uint64_t high;
} Chunk;

void schedulerInit();
void schedulerPush(Job *job);
void schedulerPopChunk(Chunk *out);
int schedulerChunkDone(Chunk *chunk, int foundIt, uint64_t answer);

#endif
