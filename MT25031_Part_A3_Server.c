/*
 * MT25031_Part_A3_Server.c
 *
 * This program implements the Part A3 TCP server using a
 * zero-copy transmission approach.
 *
 * Compared to A1 (two-copy) and A2 (one-copy), this version
 * uses sendmsg() with the MSG_ZEROCOPY flag to avoid copying
 * data from user space into kernel buffers during transmission.
 *
 * The message is structured as 8 separate heap-allocated fields
 * and sent using scatter-gather I/O. The kernel directly
 * transmits data from user memory, reducing CPU overhead.
 *
 * The server supports multiple concurrent clients by creating
 * one thread per client connection.
 *
 * Run inside namespace:
 *   sudo ip netns exec ns_server ./server_a3 <msg_size> <max_clients>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/uio.h>

#define PORT 8080
#define FIELDS 8   // Each message consists of 8 separate fields

/*
 * Message structure.
 * Each field is allocated on the heap and reused for transmission.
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
 * Allocates and initializes a message.
 * Each field is allocated once and filled with data.
 */
message_t *create_message(int msg_size) {
    message_t *m = malloc(sizeof(message_t));
    for (int i = 0; i < FIELDS; i++) {
        m->field[i] = malloc(msg_size);
        memset(m->field[i], 'A' + i, msg_size);
    }
    return m;
}

/*
 * Frees all memory associated with a message.
 */
void destroy_message(message_t *m) {
    for (int i = 0; i < FIELDS; i++)
        free(m->field[i]);
    free(m);
}

/*
 * Thread routine that handles communication with one client.
 * The message is sent repeatedly using sendmsg() with the
 * MSG_ZEROCOPY flag to minimize data copying.
 */
void *client_handler(void *arg) {
    thread_arg_t *t = arg;
    int fd = t->client_fd;
    int msg_size = t->msg_size;
    free(t);

    message_t *msg = create_message(msg_size);

    struct iovec iov[FIELDS];
    struct msghdr hdr;
    memset(&hdr, 0, sizeof(hdr));
    hdr.msg_iov = iov;
    hdr.msg_iovlen = FIELDS;

    /* Continuously send the message using zero-copy */
    while (1) {
        for (int i = 0; i < FIELDS; i++) {
            iov[i].iov_base = msg->field[i];
            iov[i].iov_len  = msg_size;
        }

        /* Zero-copy transmission path */
        sendmsg(fd, &hdr, MSG_ZEROCOPY);
    }

    destroy_message(msg);
    close(fd);
    return NULL;
}

/*
 * Creates and starts the server listening socket.
 */
int setup_server(int backlog) {
    int s = socket(AF_INET, SOCK_STREAM, 0);

    int opt = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_port = htons(PORT);
    a.sin_addr.s_addr = INADDR_ANY;

    bind(s, (struct sockaddr *)&a, sizeof(a));
    listen(s, backlog);
    return s;
}

/*
 * Main function.
 * Accepts incoming client connections and assigns each
 * client to a detached thread for concurrent handling.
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

        thread_arg_t *t = malloc(sizeof(thread_arg_t));
        t->client_fd = cfd;
        t->msg_size = msg_size;

        pthread_t tid;
        pthread_create(&tid, NULL, client_handler, t);
        pthread_detach(tid);
    }
}
