#ifndef DECRYPT_H
#define DECRYPT_H

#include <stdint.h>

int decrypt(uint8_t *buffer, uint64_t *answer);

int decryptChunk(uint8_t *buffer, uint64_t *answer, uint64_t *next, uint64_t limit);

#endif