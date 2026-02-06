/*
 * MT25031_Part_A2_Server.c
 *
 * This program implements a multithreaded TCP server for Part A2.
 * The goal is to reduce user-space copying while sending messages.
 *
 * Message buffers are allocated once using mmap() and pinned in
 * memory using mlock() so they are not swapped out during execution.
 * The server uses sendmsg() with iovec to send multiple message
 * fields directly, avoiding manual packing in user space.
 *
 * Since data still moves from user space to kernel space,
 * this implementation is classified as a one-copy design.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/uio.h>
#include <sys/mman.h>

#define PORT 8080
#define FIELDS 8   // Each message consists of 8 separate fields

/* Represents one message made of multiple buffers */
typedef struct {
    char *field[FIELDS];
} message_t;

/* Arguments passed to each client handling thread */
typedef struct {
    int client_fd;
    int msg_size;
} thread_arg_t;

/*
 * Allocates message buffers once and keeps them pinned in memory.
 * Each field is allocated separately so it can be sent using iovec.
 */
message_t *create_message(int msg_size) {
    message_t *msg = malloc(sizeof(message_t));
    if (!msg) {
        perror("malloc message_t");
        exit(1);
    }

    for (int i = 0; i < FIELDS; i++) {
        msg->field[i] = mmap(NULL,
                             msg_size,
                             PROT_READ | PROT_WRITE,
                             MAP_PRIVATE | MAP_ANONYMOUS,
                             -1,
                             0);

        if (msg->field[i] == MAP_FAILED) {
            perror("mmap");
            exit(1);
        }

        /* Fill buffer with simple data */
        memset(msg->field[i], 'A' + i, msg_size);

        /* Prevent the buffer from being swapped out */
        if (mlock(msg->field[i], msg_size) != 0) {
            perror("mlock");
            exit(1);
        }
    }

    return msg;
}

/* Frees message buffers and releases pinned memory */
void destroy_message(message_t *msg, int msg_size) {
    for (int i = 0; i < FIELDS; i++) {
        munlock(msg->field[i], msg_size);
        munmap(msg->field[i], msg_size);
    }
    free(msg);
}

/*
 * Handles communication with one connected client.
 * A message is created once and sent repeatedly using sendmsg().
 */
void *client_handler(void *arg) {
    thread_arg_t *t = (thread_arg_t *)arg;
    int fd = t->client_fd;
    int msg_size = t->msg_size;
    free(t);

    /* Create and pin message buffers */
    message_t *msg = create_message(msg_size);

    /* Setup scatter-gather buffers */
    struct iovec iov[FIELDS];
    struct msghdr hdr;
    memset(&hdr, 0, sizeof(hdr));

    for (int i = 0; i < FIELDS; i++) {
        iov[i].iov_base = msg->field[i];
        iov[i].iov_len  = msg_size;
    }

    hdr.msg_iov = iov;
    hdr.msg_iovlen = FIELDS;

    /* Continuously send the same message */
    while (1) {
        sendmsg(fd, &hdr, 0);
    }

    destroy_message(msg, msg_size);
    close(fd);
    return NULL;
}

/*
 * Creates and initializes the listening socket.
 */
int setup_server(int backlog) {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) {
        perror("socket");
        exit(1);
    }

    int opt = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        exit(1);
    }

    if (listen(s, backlog) < 0) {
        perror("listen");
        exit(1);
    }

    return s;
}

/*
 * Main function.
 * Accepts incoming client connections and assigns each client
 * to a detached thread for handling.
 */
int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Usage: %s <msg_size> <max_clients>\n", argv[0]);
        return 1;
    }

    int msg_size = atoi(argv[1]);
    int max_clients = atoi(argv[2]);

    int server_fd = setup_server(max_clients);

    while (1) {
        int cfd = accept(server_fd, NULL, NULL);
        if (cfd < 0) {
            perror("accept");
            continue;
        }

        thread_arg_t *t = malloc(sizeof(thread_arg_t));
        t->client_fd = cfd;
        t->msg_size = msg_size;

        pthread_t tid;
        pthread_create(&tid, NULL, client_handler, t);
        pthread_detach(tid);
    }
}
