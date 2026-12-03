#ifndef DECRYPTCHUNK_H
#define DECRYPTCHUNK_H

int decryptChunk(const uint8_t *hash, uint64_t lo, uint64_t hi, const int *stop, uint64_t *answer);

#endif
