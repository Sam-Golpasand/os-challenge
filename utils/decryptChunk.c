#define LONESHA256_STATIC
#include "lonesha256.h"
#if defined(__linux__)
  #include <endian.h>
#elif defined(__APPLE__)
  #include <libkern/OSByteOrder.h>
  #define htobe64(x) OSSwapHostToBigInt64(x)
  #define htole64(x) OSSwapHostToLittleInt64(x)
  #define be64toh(x) OSSwapBigToHostInt64(x)
  #define le64toh(x) OSSwapLittleToHostInt64(x)
#endif
#include <stdint.h>
#include <string.h>

int decryptChunk(const uint8_t *hash, uint64_t lo, uint64_t hi, const int *stop, uint64_t *answer) {

    uint8_t out[32];

    for (uint64_t i = lo; i < hi; i++) {

        // every 1024 numbers: has another worker already found the answer?
        if (((i - lo) & 1023) == 0 && __atomic_load_n(stop, __ATOMIC_RELAXED)) {
            return 1;
        }

        uint64_t input = htole64(i);
        lonesha256(out, (uint8_t *)&input, sizeof(input));

        if (memcmp(hash, out, 32) == 0) {
            *answer = htobe64(i);
            return 0;
        }
    }

    return 1;
}

int decryptChunk(uint8_t *buffer, uint64_t *answer, uint64_t *next, uint64_t limit) {

    uint8_t out[32] = {0};

    // get the end of the search interval
    uint64_t end;
    memcpy(&end, buffer + 40, sizeof(end));
    end = be64toh(end);

    // resume from the previous search position
    uint64_t i = *next;

    // number of hashes calculated in this chunk
    uint64_t count = 0;

    while (i < end && (limit == 0 || count < limit)) {

        uint64_t input = htole64(i);

        lonesha256(out, (uint8_t *)&input, sizeof(input));

        // Check if the answer has been found
        if (memcmp(buffer, out, 32) == 0) {
            *answer = htobe64(i);
            return 0;
        }

        i++;
        count++;
    }

    // Save progress for the next chunk
    *next = i;

    // Check if the entire interval has been searched
    if (i >= end) {
        return 1;
    }

    // More work remains
    return 2;
}