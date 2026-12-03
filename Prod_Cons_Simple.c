/*
 * Name: Balram Panwar
 * Email ID: balram.panwar@gmail.com
 * Name of the file: Prod_Cons_Simple.c
 * Win10
 * Microsoft Visual Studio
 * This program demonstrates a thread-safe producer-consumer problem solution using pthreads with proper synchronization to avoid race conditions. 
 * The producer and consumer run indefinitely, producing and consuming items from the shared buffer.
 * cond_producer is a condition variable to signal the producer when there is space in the buffer. 
 * cond_consumer is a condition variable to signal the consumer when there are items in the buffer.
 * Produces items and adds them to the buffer. If the buffer is full, it waits for the consumer to consume an item. 
 * Signals the consumer whenever it adds a new item to the buffer.
 * Consumes items from the buffer. If the buffer is empty, it waits for the producer to produce an item. 
 * Signals the producer whenever it consumes an item from the buffer
 */
=============================1st Way Balram recommended============================================================
#include <stdio.h>
#include <pthread.h>

#define BUF_SIZE 8
#define NUM_ITEMS 20

typedef struct {
    int data[BUF_SIZE];
    int head;
    int tail;

    pthread_mutex_t mutex;
    pthread_cond_t not_empty;
    pthread_cond_t not_full;
} CircularBuffer;

void init(CircularBuffer *cb)
{
    cb->head = 0;
    cb->tail = 0;

    pthread_mutex_init(&cb->mutex, NULL);
    pthread_cond_init(&cb->not_empty, NULL);
    pthread_cond_init(&cb->not_full, NULL);
}

int isEmpty(CircularBuffer *cb)
{
    return cb->head == cb->tail;
}

int isFull(CircularBuffer *cb)
{
    return ((cb->head + 1) % BUF_SIZE) == cb->tail;
}

void writeBuffer(CircularBuffer *cb, int value)
{
    pthread_mutex_lock(&cb->mutex);

    // Wait if buffer is full
    while (isFull(cb)) {
        pthread_cond_wait(&cb->not_full, &cb->mutex);
    }

    cb->data[cb->head] = value;
    cb->head = (cb->head + 1) % BUF_SIZE;

    printf("Produced: %d\n", value);

    // Wake consumer
    pthread_cond_signal(&cb->not_empty);

    pthread_mutex_unlock(&cb->mutex);
}

int readBuffer(CircularBuffer *cb)
{
    int value;

    pthread_mutex_lock(&cb->mutex);

    // Wait if buffer is empty
    while (isEmpty(cb)) {
        pthread_cond_wait(&cb->not_empty, &cb->mutex);
    }

    value = cb->data[cb->tail];
    cb->tail = (cb->tail + 1) % BUF_SIZE;

    // Wake producer
    pthread_cond_signal(&cb->not_full);

    pthread_mutex_unlock(&cb->mutex);

    return value;
}

void *producer(void *arg)
{
    CircularBuffer *cb = (CircularBuffer *)arg;

    for (int i = 1; i <= NUM_ITEMS; i++) {
        writeBuffer(cb, i);
    }

    return NULL;
}

void *consumer(void *arg)
{
    CircularBuffer *cb = (CircularBuffer *)arg;

    for (int i = 1; i <= NUM_ITEMS; i++) {
        int value = readBuffer(cb);

        printf("Consumed: %d\n", value);
    }

    return NULL;
}

int main(void)
{
    CircularBuffer cb;
    pthread_t producer_thread;
    pthread_t consumer_thread;

    init(&cb);

    pthread_create(&producer_thread, NULL, producer, &cb);
    pthread_create(&consumer_thread, NULL, consumer, &cb);

    pthread_join(producer_thread, NULL);
    pthread_join(consumer_thread, NULL);

    pthread_mutex_destroy(&cb.mutex);
    pthread_cond_destroy(&cb.not_empty);
    pthread_cond_destroy(&cb.not_full);

    return 0;
}
================================================================================================
==============================2nd Way=======================================================================
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define BUFFER_SIZE 5

// Shared buffer
int buffer[BUFFER_SIZE];
int count = 0;  // Number of items in the buffer

// Mutex and condition variables
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond_producer = PTHREAD_COND_INITIALIZER;
pthread_cond_t cond_consumer = PTHREAD_COND_INITIALIZER;

void* producer(void* arg) {
    int item;

    while (1) {
        item = rand() % 100;  // Produce a random item
        pthread_mutex_lock(&mutex);

        while (count == BUFFER_SIZE) {
            // Buffer is full, wait for the consumer to consume
            pthread_cond_wait(&cond_producer, &mutex);
        }

        // Add the item to the buffer
        buffer[count] = item;
        count++;
        printf("Producer produced: %d\n", item);

        // Signal the consumer that an item is available
        pthread_cond_signal(&cond_consumer);
        pthread_mutex_unlock(&mutex);

        sleep(1);  // Simulate time taken to produce an item
    }

    return NULL;
}

void* consumer(void* arg) {
    int item;

    while (1) {
        pthread_mutex_lock(&mutex);

        while (count == 0) {
            // Buffer is empty, wait for the producer to produce
            pthread_cond_wait(&cond_consumer, &mutex);
        }

        // Remove the item from the buffer
        item = buffer[--count];
        printf("Consumer consumed: %d\n", item);

        // Signal the producer that there is space available
        pthread_cond_signal(&cond_producer);
        pthread_mutex_unlock(&mutex);

        sleep(1);  // Simulate time taken to consume an item
    }

    return NULL;
}

int main() {
    pthread_t producer_thread, consumer_thread;

    // Create the producer and consumer threads
    pthread_create(&producer_thread, NULL, producer, NULL);
    pthread_create(&consumer_thread, NULL, consumer, NULL);

    // Wait for the threads to finish (they won't in this infinite loop example)
    pthread_join(producer_thread, NULL);
    pthread_join(consumer_thread, NULL);

    // Destroy mutex and condition variables (unreachable in this example)
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&cond_producer);
    pthread_cond_destroy(&cond_consumer);

    return 0;
}
