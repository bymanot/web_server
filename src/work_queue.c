#include "work_queue.h"

struct TcpRequest work_queue_pop(struct WorkQueue* queue) {
    pthread_mutex_lock(&queue->mutex);

    while (queue->count == 0) {
        pthread_cond_wait(&queue->not_empty, &queue->mutex);
    }

    struct TcpRequest request = queue->buffer[queue->head];
    queue->head = (queue->head + 1) % queue->capacity;
    queue->count--;

    pthread_cond_signal(&queue->not_full);
    pthread_mutex_unlock(&queue->mutex);


    return request;
}

// Request by value?
void work_queue_push(struct WorkQueue* queue, struct TcpRequest request) {
    pthread_mutex_lock(&queue->mutex);

    while (queue->count == queue->capacity) {
        pthread_cond_wait(&queue->not_full, &queue->mutex);
    }

    queue->buffer[queue->tail] = request;
    queue->tail = (queue->tail + 1) % queue->capacity;
    queue->count++;

    pthread_cond_signal(&queue->not_empty);
    pthread_mutex_unlock(&queue->mutex);
}
