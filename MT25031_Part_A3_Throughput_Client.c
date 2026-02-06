/*
 * MT25031_Part_A3_Throughput_Client.c
 *
 * Multithreaded TCP client used to measure throughput.
 * Message size and number of threads are provided at runtime.
 * Each thread connects to the server and receives data for a fixed duration.
 */

#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <time.h>

#define PORT 8080
#define FIELDS 8
#define TEST_DURATION 10

/*
 * Structure holding per-thread configuration and results.
 * msg_size : size of each received message
 * bytes    : total bytes received by the thread
 */
typedef struct {
    int msg_size;
    long long bytes;
} thread_arg_t;

/*
 * Global start time shared by all threads
 * Used to enforce a common test duration.
 */
struct timespec start_time;

/**
 * @brief Client thread routine.
 *
 * Each thread establishes its own TCP connection to the server,
 * repeatedly receives fixed-size messages, and counts the total
 * number of bytes received until the test duration expires.
 *
 * @param arg Pointer to thread_arg_t containing thread parameters.
 * @return NULL when the thread completes execution.
 */
void *client_thread(void *arg) {
    thread_arg_t *t = arg;

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in s = {0};
    s.sin_family = AF_INET;
    s.sin_port = htons(PORT);
    inet_pton(AF_INET, "10.0.0.1", &s.sin_addr);
    connect(sock, (struct sockaddr *)&s, sizeof(s));

    char *buf = malloc(t->msg_size);
    long long local = 0;
    struct timespec now;

    /* Receive data until TEST_DURATION is reached */
    while (1) {
        for (int i = 0; i < FIELDS; i++) {
            int n = recv(sock, buf, t->msg_size, 0);
            if (n > 0)
                local += n;
        }

        clock_gettime(CLOCK_MONOTONIC, &now);
        double elapsed =
            (now.tv_sec - start_time.tv_sec) +
            (now.tv_nsec - start_time.tv_nsec) / 1e9;

        if (elapsed >= TEST_DURATION)
            break;
    }

    /* Store total bytes received by this thread */
    t->bytes = local;

    free(buf);
    close(sock);
    return NULL;
}

/**
 * @brief Program entry point.
 *
 * Parses command-line arguments, initializes timing,
 * spawns multiple client threads, aggregates per-thread
 * results, and computes overall throughput.
 *
 * @param argc Argument count
 * @param argv Argument vector
 * @return 0 on success, 1 on invalid usage
 */
int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Usage: %s <message_size> <threads>\n", argv[0]);
        return 1;
    }

    int msg = atoi(argv[1]);
    int th = atoi(argv[2]);

    pthread_t tid[th];
    thread_arg_t args[th];

    /* Record common test start time */
    clock_gettime(CLOCK_MONOTONIC, &start_time);

    /* Create client threads */
    for (int i = 0; i < th; i++) {
        args[i].msg_size = msg;
        args[i].bytes = 0;
        pthread_create(&tid[i], NULL, client_thread, &args[i]);
    }

    /* Collect per-thread results */
    long long total = 0;
    for (int i = 0; i < th; i++) {
        pthread_join(tid[i], NULL);
        printf("Thread %d bytes: %lld\n", i + 1, args[i].bytes);
        total += args[i].bytes;
    }

    /* Compute elapsed time and throughput */
    struct timespec end;
    clock_gettime(CLOCK_MONOTONIC, &end);

    double elapsed =
        (end.tv_sec - start_time.tv_sec) +
        (end.tv_nsec - start_time.tv_nsec) / 1e9;

    double throughput = (total * 8.0) / (elapsed * 1e9);

    printf("Total bytes received: %lld\n", total);
    printf("Time taken: %.3f seconds\n", elapsed);
    printf("Throughput: %.3f Gbps\n", throughput);

    return 0;
}
