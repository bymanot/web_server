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

    struct TcpRequest request_buffer[16];

    info.queue.buffer = request_buffer,
    info.queue.capacity = 16;
    info.queue.count = 0;
    info.queue.head = 0;
    info.queue.tail = 0;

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
    }

    close(fd);
}

void* worker(void* arg) {
    struct WorkerInfo* info = (struct WorkerInfo*)arg;

    char client_ip_address[16] = {0};

    for (;;) {
        struct TcpRequest tcp_request = work_queue_pop(&info->queue);

        if (inet_ntop(AF_INET, &tcp_request.info.sin_addr, client_ip_address,
                    sizeof(client_ip_address)) == NULL) { 
            perror("inet_ntop");
        }

        LOG_MESSAGE("New connection from %s:%d, fd: %d", client_ip_address,
                ntohs(tcp_request.info.sin_port), tcp_request.fd);

        struct HttpRequest request;

        request_deserialize(&request, tcp_request.fd);
        LOG_MESSAGE("Method: %d, Path: %s, Version: %s",
                request.method, request.path, request.version);

        struct HttpResponse response;
        if (http_response_create(&response, &request) < 0) {
            EXIT_ERROR("^");
        }

        response_serialize_and_send(&response);
        http_response_destroy(&response);

        close(tcp_request.fd);
    }

    return NULL;
}
