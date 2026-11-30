#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdio.h>
#include <pthread.h>

#include "http.h"
#include "input_output.h"
#include "util.h"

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

// struct WorkerArgs {
//     struct TcpRequest* request;
//     struct WorkQueue* queue;
// };

void* worker(void* arg) {
    struct WorkQueue* queue = (struct WorkQueue*)arg;

    char client_ip_address[16];

    for (;;) {

        // Important: Check that the size passed to ntop is expected
        if (inet_ntop(AF_INET, &tcp_request->info.sin_addr, client_ip_address,
                    sizeof(tcp_request->info)) == NULL) { 
            perror("inet_ntop");
        }

        LOG_MESSAGE("New connection from %s:%d", client_ip_address,
                ntohs(tcp_request->info.sin_port));

        struct HttpRequest request;

        request_deserialize(&request, tcp_request->fd);
        LOG_MESSAGE("Method: %d, Path: %s, Version: %s",
                request.method, request.path, request.version);

        struct HttpResponse response;
        if (http_response_create(&response, &request) < 0) {
            EXIT_ERROR("^");
        }

        response_serialize_and_send(&response);
        http_response_destroy(&response);

        close(tcp_request->fd);
    }

    return NULL;
}

int main() {
    int fd = socket_initialize();

    struct sockaddr_in client_address;
    socklen_t client_address_length = sizeof(client_address);

    struct TcpRequest request_buffer[16];
    struct WorkQueue queue = {
        .buffer = request_buffer,
        .capacity = 16,
        .count = 0,
        .head = 0,
        .tail = 0,
    };
    pthread_t worker_threads[WORKER_THREAD_COUNT];
    for (int i = 0; i < WORKER_THREAD_COUNT; i++) {
        pthread_create(&worker_threads[i], NULL, worker, (void*)&queue);
    }

    for (;;) {
        int fd_accept = accept(fd, (struct sockaddr*)&client_address,
                &client_address_length);

        if (fd_accept < 0) {
            perror("accept");
            EXIT_ERROR("^");
        }

    }

    close(fd);
}

