#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

#include "http.h"
#include "input_output.h"
#include "util.h"
#include "work_queue.h"

void* worker(void*);

int main() {
    int fd = socket_initialize();

    struct WorkerInfo info = {0};

    struct TcpRequest request_buffer[32];

    info.queue.buffer = request_buffer,
    info.queue.capacity = 16;
    info.queue.count = 0;
    info.queue.head = 0;
    info.queue.tail = 0;

#ifdef THREAD_DEBUG
    info.tasks_processed = 0;
    info.active_workers = 0;
    info.max_active_workers = 0;
#endif

    pthread_t thread_pool_memory[WORKER_THREAD_COUNT] = {0};
    info.threads = thread_pool_memory;

    for (int i = 0; i < WORKER_THREAD_COUNT; i++) {
        pthread_create(&(info.threads[i]), NULL, worker, (void*)&info);
    }

    for (;;) {
        struct sockaddr_in client_address;
        socklen_t client_address_length = sizeof(client_address);

        int fd_accept = accept(fd, (struct sockaddr*)&client_address,
                &client_address_length);

        if (fd_accept < 0) {
            perror("accept");
            EXIT_ERROR("^");
        }

        struct TcpRequest request = {
            .info = client_address,
            .fd = fd_accept,
        };

        work_queue_push(&info.queue, request);
#ifdef THREAD_DEBUG
        printf("%lu\n", info.max_active_workers);
#endif
    }

    close(fd);
}

void* worker(void* arg) {
    struct WorkerInfo* info = (struct WorkerInfo*)arg;

    char client_ip_address[16] = {0};

    for (;;) {
        struct TcpRequest tcp_request = work_queue_pop(&info->queue);

#ifdef THREAD_DEBUG
        unsigned long current_active_workers = atomic_fetch_add_explicit(
                &info->active_workers,
                1,
                memory_order_relaxed
                ) + 1;

        unsigned long prev_max_workers = atomic_load_explicit(&info->max_active_workers,
                memory_order_relaxed);

        while (current_active_workers > prev_max_workers &&
                !atomic_compare_exchange_weak_explicit(
                    &info->max_active_workers, 
                    &prev_max_workers, 
                    current_active_workers, 
                    memory_order_relaxed, 
                    memory_order_relaxed));
#endif

        if (inet_ntop(AF_INET, &tcp_request.info.sin_addr, client_ip_address,
                    sizeof(client_ip_address)) == NULL) { 
            perror("inet_ntop");
        }

        LOG_MESSAGE("New connection from %s:%d, fd: %d", client_ip_address,
                ntohs(tcp_request.info.sin_port), tcp_request.fd);

        struct HttpRequest request = {0};

        // This means that the request cannot be tokenized
        if (request_deserialize(&request, tcp_request.fd) == 0) {
            LOG_MESSAGE("Method: %d, Path: %s, Version: %s",
                    request.method, request.path, request.version);

            struct HttpResponse response;
            if (http_response_create(&response, &request) < 0) {
                EXIT_ERROR("^");
            }

            response_serialize_and_send(&response);
            http_response_destroy(&response);
        }
        // TODO: Think about how this should be properly handled
        // "Bad request" response?
        else {
            LOG_ERROR("Request couldn't be deserialized");
        }

        close(tcp_request.fd);
#ifdef THREAD_DEBUG
        atomic_fetch_sub_explicit(&info->active_workers, 1, memory_order_relaxed);
#endif
    }

    return NULL;
}
