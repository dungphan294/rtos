#ifndef CONFIG_H
#define CONFIG_H

#include <stdio.h>
#include <pthread.h>   // For POSIX threads
#include <semaphore.h> // For POSIX semaphores
#include <unistd.h>    // For sleep function
#include <stdlib.h>    // For rand and srand
#include <signal.h>    // For signal handling
#include <time.h>      // For time functions
#include <string.h>    // For string manipulation

// LOG CONFIGURATION
#define MAX_LOG_ENTRIES 10000    // Maximum size of the log file
#define MAX_LOG_LENGTH 128        // characters per log entry
#define LOG_FILE "queue_log.txt" // Name of the log file

// QUEUE CONFIGURATION
#define MAX_QUEUE 100           // Maximum size of the group queue
#define VIP_CART_CAPACITY 6        // Fixed seats per row
#define CART_CAPACITY 12        // Fixed seats per row
#define CART_INTERVAL 10         // Time interval between cart arrivals
#define EMPTY_INTERVAL 100000   // Time interval for empty carts
#define SINGLE_RIDER_INTERVAL 2 // Time interval for single riders
#define GROUP_RIDER_INTERVAL 1  // Time interval for group riders

// extern declarations for global variables
extern sem_t group_queue;                 // counting semaphore to represent number of groups in queue
extern sem_t single_queue;                // counting semaphore to represent number of single riders in queue
extern pthread_mutex_t group_queue_lock;  // Mutex to protect access to the group queue
extern pthread_mutex_t single_queue_lock; // Mutex to protect access to the single rider queue
extern int group_list[MAX_QUEUE];         // Holds the number of riders in groups. 2 or 3
extern int front;                         // Index for the front of the group queue
extern int rear;                          // Index for the rear of the group queue
extern int single_riders;                 // Count of single riders waiting in the queue
extern int max_group_size;                // Maximum group size (2 or max_group_size)
extern int max_group;                     // Maximum number of groups that can fit in the cart
extern time_t program_start;              // Start time of the program

// Function to create groups of riders
// This function runs in a separate thread and creates groups of riders at regular intervals.
void *group_create(void *arg);
// Function to create single riders
// This function runs in a separate thread and creates single riders at regular intervals.
void *single_create(void *arg);
// Function to load carts with groups and single riders
// This function runs in a separate thread and loads carts with groups and single riders at regular intervals
void *cart_loader(void *arg);

#endif // CONFIG_H