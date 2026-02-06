/*
 * MT25031_Part_A1_Server.c
 *
 * This program implements the baseline TCP server for Part A1.
 * It uses a simple send()-based approach and serves as the
 * reference implementation for later optimizations.
 *
 * The server handles multiple clients concurrently by creating
 * one thread per client connection. Each client continuously
 * receives fixed-size messages from the server.
 *
 * Each message is composed of 8 separate fields, all allocated
 * on the heap. Each field is sent individually using send(),
 * which results in multiple user-space to kernel-space copies.
 *
 * Due to repeated copying during transmission, this design
 * is classified as a two-copy baseline implementation.
 *
 * Namespace usage:
 *   Run inside ns_server:
 *     sudo ip netns exec ns_server ./server_a1 <msg_size> <max_clients>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>

#define PORT 8080
#define FIELDS 8   // Each message contains 8 separate fields

/*
 * Message structure.
 * Each field is dynamically allocated on the heap.
 */
typedef struct {
    char *field[FIELDS];
} message_t;

/*
 * Arguments passed to each client handler thread.
 * client_fd : socket descriptor of the connected client
 * msg_size  : size of each message field
 */
typedef struct {
    int client_fd;
    int msg_size;
} thread_arg_t;

/*
 * Sends the entire buffer over the socket.
 * Handles partial sends by looping until all bytes are transmitted.
 */
void send_all(int sockfd, const char *buf, int len) {
    int sent = 0;
    while (sent < len) {
        int n = send(sockfd, buf + sent, len - sent, 0);
        if (n <= 0) {
            perror("send");
            break;
        }
        sent += n;
    }
}

/*
 * Allocates and initializes a message structure.
 * Each field is allocated separately and filled with data.
 */
message_t *create_message(int msg_size) {
    message_t *msg = malloc(sizeof(message_t));
    if (!msg) return NULL;

    for (int i = 0; i < FIELDS; i++) {
        msg->field[i] = malloc(msg_size);
        memset(msg->field[i], 'A' + i, msg_size);
    }
    return msg;
}

/*
 * Frees all memory associated with a message.
 */
void destroy_message(message_t *msg) {
    for (int i = 0; i < FIELDS; i++)
        free(msg->field[i]);
    free(msg);
}

/*
 * Thread routine that handles communication with one client.
 * The same message is sent repeatedly to the client.
 */
void *client_handler(void *arg) {
    thread_arg_t *targ = (thread_arg_t *)arg;
    int client_fd = targ->client_fd;
    int msg_size = targ->msg_size;
    free(targ);

    message_t *msg = create_message(msg_size);
    if (!msg) {
        close(client_fd);
        return NULL;
    }

    /* Continuously send the message fields */
    while (1) {
        for (int i = 0; i < FIELDS; i++) {
            send_all(client_fd, msg->field[i], msg_size);
        }
    }

    destroy_message(msg);
    close(client_fd);
    return NULL;
}

/*
 * Creates, binds, and starts listening on the server socket.
 */
int setup_server_socket(int port, int backlog) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        exit(1);
    }

    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        exit(1);
    }

    if (listen(fd, backlog) < 0) {
        perror("listen");
        exit(1);
    }

    return fd;
}

/*
 * Main function.
 * Accepts incoming client connections and assigns each
 * client to a detached thread for concurrent handling.
 */
int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Usage: %s <msg_size> <max_clients>\n", argv[0]);
        exit(1);
    }

    int msg_size = atoi(argv[1]);
    int max_clients = atoi(argv[2]);

    int server_fd = setup_server_socket(PORT, max_clients);

    printf("A1 Server running | msg_size=%d | max_clients=%d\n",
           msg_size, max_clients);

    while (1) {
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0) {
            perror("accept");
            continue;
        }

        thread_arg_t *targ = malloc(sizeof(thread_arg_t));
        targ->client_fd = client_fd;
        targ->msg_size = msg_size;

        pthread_t tid;
        pthread_create(&tid, NULL, client_handler, targ);
        pthread_detach(tid);
    }

    close(server_fd);
    return 0;
}
