#pragma once

#include <pthread.h>
#include <stdatomic.h>
#include <arpa/inet.h>

#define WORKER_THREAD_COUNT 16
// #define THREAD_DEBUG

struct TcpRequest {
    struct sockaddr_in info;
    int fd;
};

struct WorkQueue {
    struct TcpRequest* buffer;
    size_t capacity;
    size_t count;

    size_t head;
    size_t tail;

    pthread_mutex_t mutex;
    pthread_cond_t not_empty;
    pthread_cond_t not_full;
};

// How to do logging with this?
struct WorkerInfo {
    struct WorkQueue queue;
    pthread_t *threads;
    size_t thread_count;
#ifdef THREAD_DEBUG
    atomic_ulong tasks_processed;
    atomic_ulong active_workers;
    atomic_ulong max_active_workers;
#endif
};

/*
    Decrements work_queue->count and returns the tail of the queue.
    Blocks the if the queue is empty, unlocks the mutex and waits for signal to continue.
    The function is thread safe.
*/
struct TcpRequest work_queue_pop(struct WorkQueue*);

/*
    Pushes a new TcpRequest object to the buffer and increments work_queue->count.
    Blocks the if the queue is full, unlocks the mutex and waits for signal to continue.
    The function is thread safe.
*/
void work_queue_push(struct WorkQueue*, struct TcpRequest);
