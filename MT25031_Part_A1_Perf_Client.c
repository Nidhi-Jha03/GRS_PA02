// MT25031_Part_A1_Perf_Client.c
// Multithreaded TCP client for performance testing

// Enable POSIX features (for time-related functions)
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>      
#include <stdlib.h>     
#include <unistd.h>     
#include <string.h>     
#include <arpa/inet.h>  
#include <pthread.h>    

#define PORT 8080

#define FIELDS 8

#define TEST_DURATION 10

// Structure to pass arguments to each thread
typedef struct {
    int msg_size;   // Size of each message to be received
} thread_arg_t;

// Thread function: each thread runs this function independently
void *perf_thread(void *arg) {
    // Cast generic argument to thread-specific structure
    thread_arg_t *t = (thread_arg_t *)arg;

    // Create a TCP socket
    int sock = socket(AF_INET, SOCK_STREAM, 0);

    // Define server address structure
    struct sockaddr_in serv;
    serv.sin_family = AF_INET;              // IPv4
    serv.sin_port = htons(PORT);            // Convert port to network byte order
    inet_pton(AF_INET, "10.0.0.1", &serv.sin_addr); // Server IP address

    // Connect to the server
    connect(sock, (struct sockaddr*)&serv, sizeof(serv));

    // Allocate buffer for receiving messages
    char *buf = malloc(t->msg_size);

    // Record the start time of the test
    time_t start = time(NULL);

    // Run the receive loop for TEST_DURATION seconds
    while (time(NULL) - start < TEST_DURATION) {
        // Receive a fixed number of messages per iteration
        for (int i = 0; i < FIELDS; i++) {
            recv(sock, buf, t->msg_size, 0);
        }
    }

    // Free allocated memory
    free(buf);

    // Close the socket
    close(sock);

    // Exit the thread
    return NULL;
}

int main(int argc, char *argv[]) {
    // Check for correct number of command-line arguments
    if (argc != 3) {
        printf("Usage: %s <msg_size> <threads>\n", argv[0]);
        return 1;
    }

    // Parse command-line arguments
    int msg_size = atoi(argv[1]);   // Size of each message
    int threads = atoi(argv[2]);    // Number of threads to create

    // Arrays to store thread IDs and thread arguments
    pthread_t tid[threads];
    thread_arg_t args[threads];

    // Create the specified number of threads
    for (int i = 0; i < threads; i++) {
        args[i].msg_size = msg_size;
        pthread_create(&tid[i], NULL, perf_thread, &args[i]);
    }

    // Wait for all threads to complete
    for (int i = 0; i < threads; i++)
        pthread_join(tid[i], NULL);

    return 0;
}
