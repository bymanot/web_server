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

    struct TcpRequest request_buffer[16];
    struct WorkQueue queue = {
        .buffer = request_buffer,
        .capacity = 16,
        .count = 0,
        .head = 0,
        .tail = 0,
    };

    pthread_t thread_pool[WORKER_THREAD_COUNT];

    for (int i = 0; i < WORKER_THREAD_COUNT; i++) {
        pthread_create(&thread_pool[i], NULL, worker, (void*)&queue);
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

        work_queue_push(&queue, request);

    }

    close(fd);
}

void* worker(void* arg) {
    struct WorkQueue* queue = (struct WorkQueue*)arg;

    char client_ip_address[16] = {0};

    for (;;) {
        struct TcpRequest tcp_request = work_queue_pop(queue);
        // Important: Check that the size passed to ntop is expected
        if (inet_ntop(AF_INET, &tcp_request.info.sin_addr, client_ip_address,
                    sizeof(tcp_request.info)) == NULL) { 
            perror("inet_ntop");
        }

        LOG_MESSAGE("New connection from %s:%d", client_ip_address,
                ntohs(tcp_request.info.sin_port));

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
