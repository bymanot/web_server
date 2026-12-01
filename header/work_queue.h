#pragma once

#include <pthread.h>
#include <arpa/inet.h>

#define WORKER_THREAD_COUNT 8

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

struct TcpRequest work_queue_pop(struct WorkQueue*);

// Request by value?
void work_queue_push(struct WorkQueue*, struct TcpRequest);
