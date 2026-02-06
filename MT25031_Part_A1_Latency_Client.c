/*
 * MT25031_Part_A1_Latency_Client.c
 *
 * Multithreaded TCP client for latency measurement.
 * Each thread connects to the server and measures message
 * receive latency over a fixed number of iterations.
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
#define ITER 1000

/*
 * Per-thread data structure.
 * msg_size : size of each message received
 * min      : minimum observed latency (microseconds)
 * max      : maximum observed latency (microseconds)
 * sum      : cumulative latency for average calculation
 */
typedef struct {
    int msg_size;
    double min, max, sum;
} thread_arg_t;

/**
 * @brief Thread routine for latency measurement.
 *
 * Each thread establishes a TCP connection to the server and
 * repeatedly receives a fixed number of messages. For each
 * iteration, the time taken to receive the messages is measured
 * using CLOCK_MONOTONIC and recorded in microseconds.
 *
 * @param arg Pointer to thread_arg_t structure.
 * @return NULL on completion.
 */
void *lat_thread(void *arg) {
    thread_arg_t *t = arg;

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in s = {0};
    s.sin_family = AF_INET;
    s.sin_port = htons(PORT);
    inet_pton(AF_INET, "10.0.0.1", &s.sin_addr);
    connect(sock, (struct sockaddr*)&s, sizeof(s));

    char *buf = malloc(t->msg_size);

    /* Initialize latency statistics */
    t->min = 1e9;
    t->max = 0;
    t->sum = 0;

    /* Measure latency over ITER iterations */
    for (int i = 0; i < ITER; i++) {
        struct timespec a, b;
        clock_gettime(CLOCK_MONOTONIC, &a);

        for (int j = 0; j < FIELDS; j++)
            recv(sock, buf, t->msg_size, 0);

        clock_gettime(CLOCK_MONOTONIC, &b);

        /* Latency calculated in microseconds */
        double lat = (b.tv_sec - a.tv_sec) * 1e6 +
                     (b.tv_nsec - a.tv_nsec) / 1e3;

        if (lat < t->min) t->min = lat;
        if (lat > t->max) t->max = lat;
        t->sum += lat;
    }

    free(buf);
    close(sock);
    return NULL;
}

/**
 * @brief Program entry point.
 *
 * Creates multiple latency-measuring threads, collects
 * per-thread latency statistics, and computes overall
 * minimum, maximum, and average latency.
 *
 * @param argc Argument count
 * @param argv Argument vector
 * @return 0 on successful execution
 */
int main(int argc, char *argv[]) {
    int msg = atoi(argv[1]);
    int th = atoi(argv[2]);

    pthread_t tid[th];
    thread_arg_t args[th];

    /* Create latency measurement threads */
    for (int i = 0; i < th; i++) {
        args[i].msg_size = msg;
        pthread_create(&tid[i], NULL, lat_thread, &args[i]);
    }

    /* Aggregate latency statistics across threads */
    double min = 1e9, max = 0, sum = 0;
    for (int i = 0; i < th; i++) {
        pthread_join(tid[i], NULL);
        if (args[i].min < min) min = args[i].min;
        if (args[i].max > max) max = args[i].max;
        sum += args[i].sum;
    }

    printf("Min latency: %.3f us\n", min);
    printf("Max latency: %.3f us\n", max);
    printf("Avg latency: %.3f us\n", sum / (th * ITER));
}
