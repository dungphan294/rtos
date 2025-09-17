#include "config.h"
#include "logger.h"

int main()
{
    program_start = time(NULL);                   // Initialize program start time
    signal(SIGINT, handle_sigint);                // Handle Ctrl+C to gracefully exit and log
    sem_init(&group_queue, 0, 0);                 // Starts at 0, as no groups are present yet
    sem_init(&single_queue, 0, 0);                // Starts at 0, as no single riders are present yet
    pthread_mutex_init(&group_queue_lock, NULL);  // Initialize mutex for group queue
    pthread_mutex_init(&single_queue_lock, NULL); // Initialize mutex for single queue
    pthread_t t1, t2, t3;                         // Thread identifiers
    pthread_create(&t1, NULL, group_create, NULL);
    pthread_create(&t2, NULL, single_create, NULL);
    pthread_create(&t3, NULL, cart_loader, NULL);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    pthread_join(t3, NULL);
    sem_destroy(&group_queue);                 // Clean up semaphore
    sem_destroy(&single_queue);                // Clean up semaphore
    pthread_mutex_destroy(&group_queue_lock);  // Clean up mutex
    pthread_mutex_destroy(&single_queue_lock); // Clean up mutex
    return 0;
}



