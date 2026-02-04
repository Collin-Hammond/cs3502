// ============================================
// consumer.c - Consumer process starter
// Collin Hammond cs3502 Section W03
// ============================================
#include "buffer.h"
#include <errno.h>

// Global variables for cleanup
shared_buffer_t* buffer = NULL;
sem_t* mutex = SEM_FAILED;
sem_t* empty = SEM_FAILED;
sem_t* full = SEM_FAILED;
int shm_id = -1;

void cleanup() {
    // Detach shared memory
    if (buffer != NULL) {
        shmdt(buffer);
    }

    // Close semaphores
    if (mutex != SEM_FAILED) sem_close(mutex);
    if (empty != SEM_FAILED) sem_close(empty);
    if (full != SEM_FAILED) sem_close(full);
}

void signal_handler(int sig) {
    printf("\nConsumer: Caught signal %d, cleaning up...\n", sig);
    cleanup();
    exit(0);
}

static void die(const char *msg) {
    perror(msg);
    cleanup();
    exit(1);
}

sem_t* open_existing_sem_retry(const char* name) {
    for (int i = 0; i < 50; i++) {            // try for ~5 seconds
        sem_t* s = sem_open(name, 0);
        if (s != SEM_FAILED)
            return s;

        if (errno != ENOENT)                  // real error
            return SEM_FAILED;

        usleep(100000);                       // wait 0.1 sec then retry
    }

    errno = ENOENT;
    return SEM_FAILED;
}


int shmget_retry(key_t key, size_t size, int shmflg) {
    for (int i = 0; i < 50; i++) {              // ~5 seconds total
        int id = shmget(key, size, shmflg);
        if (id >= 0) return id;

        if (errno != ENOENT) return -1;         // real error
        usleep(100000);                         // 0.1 sec
    }
    errno = ENOENT;
    return -1;
}

//NOTE: Consumer may start before producer creates IPC objects.
//Retry briefly to avoid startup race



int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <consumer_id> <num_items>\n", argv[0]);
        exit(1);
    }

    int consumer_id = atoi(argv[1]);
    int num_items = atoi(argv[2]);

    // Set up signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // Seed random number generator
    srand(time(NULL) + consumer_id * 100);

    // TODO: Attach to shared memory
    shm_id = shmget_retry(SHM_KEY, sizeof(shared_buffer_t), 0666);
    if (shm_id < 0) die("shmget(open)");

    buffer = (shared_buffer_t*) shmat(shm_id, NULL, 0);
    if (buffer == (void*)-1) {
        buffer = NULL;
        die("shmat");
    }
    // TODO: Open semaphores (don't use O_CREAT - producer creates them)
	mutex = open_existing_sem_retry(SEM_MUTEX);
	if (mutex == SEM_FAILED) die("sem_open(mutex)");

	empty = open_existing_sem_retry(SEM_EMPTY);
	if (empty == SEM_FAILED) die("sem_open(empty)");

	full = open_existing_sem_retry(SEM_FULL);
	if (full == SEM_FAILED) die("sem_open(full)");

    printf("Consumer %d: Starting to consume %d items\n", consumer_id, num_items);
    // TODO: Main consumption loop
    for (int i = 0; i < num_items; i++) {
        // TODO: Wait for full slot
        if (sem_wait(full) < 0) die("sem_wait(full)");
        // TODO: Enter critical section
        if (sem_wait(mutex) < 0) die("sem_wait(mutex)"); 
        // TODO: Remove item from buffer
         item_t item = buffer->buffer[buffer->tail];
        buffer->tail = (buffer->tail + 1) % BUFFER_SIZE;
        buffer->count--;

        printf("Consumer %d: Consumed value %d from Producer %d\n",
               consumer_id, item.value, item.producer_id);
        fflush(stdout);

        // TODO: Exit critical section
         if (sem_post(mutex) < 0) die("sem_post(mutex)");
        // TODO: Signal empty slot
          if (sem_post(empty) < 0) die("sem_post(empty)");
        // Simulate consumption time
        usleep(rand() % 100000);
    }

    printf("Consumer %d: Finished consuming %d items\n", consumer_id, num_items);
    cleanup();
    return 0;
}
