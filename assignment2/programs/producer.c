// ============================================
// producer.c - Producer process starter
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

    // Close semaphores (don't unlink - other processes may be using)
    if (mutex != SEM_FAILED) sem_close(mutex);
    if (empty != SEM_FAILED) sem_close(empty);
    if (full != SEM_FAILED) sem_close(full);
}

void signal_handler(int sig) {
    printf("\nProducer: Caught signal %d, cleaning up...\n", sig);
    cleanup();
    exit(0);
}

static void die(const char *msg) {
    perror(msg);
    cleanup();
    exit(1);
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <producer_id> <num_items>\n", argv[0]);
        exit(1);
    }

    int producer_id = atoi(argv[1]);
    int num_items = atoi(argv[2]);

    // Set up signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // Seed random number generator
    srand(time(NULL) + producer_id);

    // TODO: Attach to shared memory

  int created_shm = 0;

    shm_id = shmget(SHM_KEY, sizeof(shared_buffer_t), IPC_CREAT | IPC_EXCL | 0666);
    if (shm_id >= 0) {
        created_shm = 1;
    } else {
        if (errno != EEXIST) die("shmget(create)");
        shm_id = shmget(SHM_KEY, sizeof(shared_buffer_t), 0666);
        if (shm_id < 0) die("shmget(open)");
    }

    buffer = (shared_buffer_t*) shmat(shm_id, NULL, 0);
    if (buffer == (void*)-1) {
        buffer = NULL;
        die("shmat");
    }

    if (created_shm) {
        buffer->head = 0;
        buffer->tail = 0;
        buffer->count = 0;
        for (int i = 0; i < BUFFER_SIZE; i++) {
            buffer->buffer[i].value = 0;
            buffer->buffer[i].producer_id = 0;
        }
    }
    // TODO: Open semaphores

mutex = sem_open(SEM_MUTEX, O_CREAT, 0644, 1);
    if (mutex == SEM_FAILED) die("sem_open(mutex)");

    empty = sem_open(SEM_EMPTY, O_CREAT, 0644, BUFFER_SIZE);
    if (empty == SEM_FAILED) die("sem_open(empty)");

    full = sem_open(SEM_FULL, O_CREAT, 0644, 0);
    if (full == SEM_FAILED) die("sem_open(full)");

    printf("Producer %d: Starting to produce %d items\n", producer_id, num_items);

    // TODO: Main production loop
    for (int i = 0; i < num_items; i++) {
        // Create item
        item_t item;
        item.value = producer_id * 1000 + i;
        item.producer_id = producer_id;

        // TODO: Wait for empty slot
 	if (sem_wait(empty) < 0) die("sem_wait(empty)");
        // TODO: Enter critical section
        if (sem_wait(mutex) < 0) die("sem_wait(mutex)");
	// TODO: Add item to buffer
	buffer->buffer[buffer->head] = item;
        buffer->head = (buffer->head + 1) % BUFFER_SIZE;
        buffer->count++;

        printf("Producer %d: Produced value %d\n", producer_id, item.value);
        fflush(stdout);

        // TODO: Exit critical section
         if (sem_post(mutex) < 0) die("sem_post(mutex)");
        // TODO: Signal item available
	if (sem_post(full) < 0) die("sem_post(full)");

        // Simulate production time
        usleep(rand() % 100000);
    }

    printf("Producer %d: Finished producing %d items\n", producer_id, num_items);
    cleanup();
    return 0;
}
