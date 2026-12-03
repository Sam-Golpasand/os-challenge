CC = gcc
CFLAGS = -Wall -O3 -pthread -I.
TARGET = server

SCHED ?= prio

# Number of worker threads (see experiments/thread-count). Default: 8 (fastest in the experiment)
THREADS ?= 8
CFLAGS += -DCORE_COUNT=$(THREADS)

COMMON_SRC = utils/cache.c

# Select the matching handler and decryption implementation
ifeq ($(SCHED),chunkedPrio)
    HANDLER_SRC = utils/jobHandler.c
    DECRYPT_SRC = utils/decryptChunk.c
else
    HANDLER_SRC = utils/tcpHandler.c
    DECRYPT_SRC = utils/decrypt.c
endif

SCHED_SRC = schedulers/$(SCHED).c
SRC       = main.c main.c $(COMMON_SRC) $(DECRYPT_SRC) $(HANDLER_SRC) $(SCHED_SRC)

OBJS = $(SRC:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET)
	$(RM) $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) schedulers/*.o $(TARGET)