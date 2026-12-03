#ifndef CHUNKSCHEDULER_H
#define CHUNKSCHEDULER_H

#include <stdint.h>

#ifndef CHUNK_SIZE
#define CHUNK_SIZE 10000
#endif

typedef struct Job {
    int client;          // socket to send the answer on
    uint8_t hash[32];    // the hash we are reversing
    uint8_t priority;    // 1..16
    uint64_t next;       // first number nobody has been given yet
    uint64_t end;        // search stops before this number
    int outstanding;     // chunks handed out that are not finished yet
    int found;           // 1 when the answer is found (read without lock)
    uint64_t answer;     // answer in network byte order, 0 if not found
} Job;

typedef struct {
    Job *job;
    uint64_t low;         // test numbers lo .. hi-1
    uint64_t high;
} Chunk;

void schedulerInit();
void schedulerPush(Job *job);
void schedulerPopChunk(Chunk *out);
int schedulerChunkDone(Chunk *chunk, int foundIt, uint64_t answer);

#endif
