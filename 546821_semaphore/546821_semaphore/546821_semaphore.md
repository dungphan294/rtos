# Semaphore - Baron1898

## Student information

> Student name: Van Dung Phan
>
> Student number: 546821

## Baron1898

## Semaphore - Basic Information

A **semaphore** is a synchronization primitive used in concurrent programming to control access to a common resource by multiple processes or threads. It is a variable or abstract data type that provides a simple but useful abstraction for controlling access, preventing race conditions, and ensuring safe resource sharing.

Semaphores are commonly used to:

- Manage access to critical sections.
- Limit the number of threads accessing a resource.
- Coordinate the order of execution among threads.

There are two main types of semaphores:

- **Counting semaphore:** Can take non-negative integer values, allowing a set number of threads to access a resource.
- **Binary semaphore (mutex):** Can only be 0 or 1, acting as a simple lock.

Semaphores support two main operations:

- **Wait (P or down):** Decreases the semaphore value. If the value is zero, the process waits. This operation is also known as `sem_wait` in c.
- **Signal (V or up):** Increases the semaphore value, potentially waking up waiting processes. This operation is also known as `sem_post` in c.

### Simple Baron 1898

In the Efteling (a Dutch theme and attractions park) there is a nice roller/dive coaster, which
everybody wants to ride. Therefore there are always a lot of people waiting. Most people
want to go in groups of 2 or 3 people, and then they want so sit next to each other.
Unfortunately, a row in a cart can only seat 6 people next to each other. So if a group of 2
and a group of 3 already can sit, and then if a group of 2 arrives, this latter group will want to
sit on the next row (or cart).  
Because this would mean that there will be an unused seat in a row, the concept of a single
rider queue has been invented. In the above case, the first person in the single rider queue
will be invited to fill up the row.  
To be able to let the coaster run smoothly each time, and to simplify the math, assume the
following points:

- A cart contains only one row of 6 people. And leaves around every 5 seconds.
- About every two seconds one person enters the single rider queue.
- About every second one group enters the normal queue, decide randomly if it is a group of 2 or 3 (50-50 chance). (hint: just make a semaphore queue of ‘groups’, and only when you ‘signal’ the next group, run a randomizer to ask the group in front how ‘big’ the group is. You don’t have to invent a sophisticated data structure).
- At the front of the normal queue, ask at most the first three groups, how ‘big’ they are and see if they can fit in a row of 6. This will be the case with 2+2+2 or 3+3. In the case of 2+3 or 3+2 (or 2+2 and the next group 3) one (or more) people from the single rider queue will be invited to sit in the row.
- If the normal queue is empty, the row can be filled with all single rider’s. If the single rider queue is empty, try to fill up as much as possible and a row/cart will leave with open seat’s. If both queue’s are empty the cart/row will wait till it can be filled at least with one group or one single rider.  
- When a cart leaves, neatly print the distribution of the people within that row and also the size of the queue’s at that moment.

### Task

Implement a simulation of the above system in C, you may use your own laptop and C IDE but it should be possible to port it to, and run on, a Raspberry Pi. Use only semaphores for synchronisation and the correct functioning.

Test your solution by changing the time frequencies of carts, people and groups. For instance, a cart leaves every 3 or 10 seconds. Or every 5 seconds a normal group and every second a single rider (and vice versa). Use the results the ‘prove’ that your solution works for longer periods of time.  

Hint: Thread synchronisation by means of Semaphores always uses shared memory, to share information between threads. So find out first which information you probably have to keep track of to simulate the case above.

Develop your solution by determining:

- which activities (threads) there are in your system,
- what an activity actually does,  
- where activities have to wait for each other (synchronisation)
- which data you need to let the system run correctly

### Solution - Simple

#### Brainstrom

- What kind of global variables and function need for ``Baron1898``?

```c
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

// QUEUE CONFIGURATION
#define MAX_QUEUE 100           // Maximum size of the group queue
#define CART_CAPACITY 6         // Fixed seats per row
#define CART_INTERVAL 5         // Time interval between cart arrivals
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
```

#### Function `void *group_create(void *arg);`

```c
void *group_create(void *arg)
{
    while (1)
    {
        pthread_mutex_lock(&group_queue_lock); // Lock the group queue
        if ((rear + 1) % MAX_QUEUE != front)
        {
            int group_size = rand() % (max_group_size - 1) + 2; // Random group size between 2 and max_group_size
            printf(" -> Creating group of size %d\n", group_size);
            group_list[rear] = group_size; // Add group size to the queue
            rear = (rear + 1) % MAX_QUEUE; // Update rear index
            printf("GROUP - Group added to queue. Current size: %d\n", (rear - front + MAX_QUEUE) % MAX_QUEUE);
            sem_post(&group_queue); // Signal that a group has been added
        }
        pthread_mutex_unlock(&group_queue_lock); // Unlock the group queue
        sleep(GROUP_RIDER_INTERVAL);             // Wait before creating the next group
    }
}
```

> **Purpose**
>
> This function runs continuously in a dedicated thread and **simulates the arrival of group riders** to the queue for the Baron 1898 coaster. Each group consists of **2 or 3 people**, and is added to a circular buffer queue.
>
> **Function Behavior**
>
> ```c
> while (1)
> ```
>
> - The function runs in an infinite loop to continuously generate rider groups.
>
> **Lock the queue**
>
> ```c
> pthread_mutex_lock(&group_queue_lock);
> ```
>
> - Locks the group queue to ensure **thread-safe access** (avoids race conditions).
>
> **Check if there is room in the queue**
>
> ```c
> if ((rear + 1) % MAX_QUEUE != front)
> ```
>
> - Checks whether the **circular queue** has space to add another group.
> - The condition ensures **rear does not overtake front**, which would indicate overflow.
>
> **Create a new group**
>
> ```c
> int group_size = rand() % (max_group_size - 1) + 2;
> ```
>
> - Randomly chooses a **group size of 2 or 3**.
>
> ```c
> group_list[rear] = group_size;
> rear = (rear + 1) % MAX_QUEUE;
> ```
>
> - Adds the new group size to the queue.
> - Updates the `rear` index using **modulo arithmetic** to wrap around.
>
> **Signal group availability**
>
> ```c
> sem_post(&group_queue);
> ```
>
> - Increments the **group semaphore**, allowing `cart_loader()` to know that a group is available.
>
> **Unlock the queue**
>
> ```c
> pthread_mutex_unlock(&group_queue_lock);
> ```
>
> - Unlocks the queue so other threads can access it.
>
> **Wait before creating the next group**
>
> ```c
> sleep(GROUP_RIDER_INTERVAL);
> ```
>
> - Pauses the thread for a predefined number of seconds before creating the next group.
>
> **Summary**
>
> | Step                   | Purpose                             |
> | ---------------------- | ----------------------------------- |
> | 1. Lock mutex          | Prevent concurrent access to queue  |
> | 2. Check space         | Ensure circular buffer has room     |
> | 3. Generate group      | Random size 2 or 3                  |
> | 4. Add to queue        | Place group in circular buffer      |
> | 5. Signal availability | Use semaphore to notify cart loader |
> | 6. Unlock mutex        | Release the lock                    |
> | 7. Sleep               | Simulate time between arrivals      |

---
> Output - ``main()`` function

```c
int main()
{
    sem_init(&group_queue, 0, 0);                // Starts at 0, as no groups are present yet
    pthread_mutex_init(&group_queue_lock, NULL); // Initialize mutex for group queue
    pthread_t t1;                                // Thread identifiers
    pthread_create(&t1, NULL, group_create, NULL);
    pthread_join(t1, NULL);
    sem_destroy(&group_queue);                // Clean up semaphore
    pthread_mutex_destroy(&group_queue_lock); // Clean up mutex
    return 0;
}
```

> Terminal Output

```bash
 -> Creating group of size 3
GROUP - Group added to queue. Current size: 1
 -> Creating group of size 2
GROUP - Group added to queue. Current size: 2
 -> Creating group of size 3
GROUP - Group added to queue. Current size: 3
 -> Creating group of size 3
GROUP - Group added to queue. Current size: 4
 -> Creating group of size 3
GROUP - Group added to queue. Current size: 5
 -> Creating group of size 3
GROUP - Group added to queue. Current size: 6
 -> Creating group of size 2
GROUP - Group added to queue. Current size: 7
```

#### Function `void *single_create(void *arg);`

```c
void *single_create(void *arg)
{
    while (1)
    {
        pthread_mutex_lock(&single_queue_lock);
        // Check if the queue is full
        if (single_riders >= MAX_QUEUE * 2)
        {
            printf(" -> Total single riders now is: %d.\n Queue is full. Cannot add more single riders.\n", single_riders);
            pthread_mutex_unlock(&single_queue_lock);
            sleep(SINGLE_RIDER_INTERVAL); // Wait before trying again
            continue; // Skip to the next iteration
        }
        else
        {
            single_riders++;         // Increment the count of single riders
            sem_post(&single_queue); // Signal that a single rider has been added
        }
        printf("SINGLE - Creating single rider. Total single riders in a queue: %d\n", single_riders);
        pthread_mutex_unlock(&single_queue_lock);
        sleep(SINGLE_RIDER_INTERVAL); // Wait before creating the next single rider
    }
}
```

> **Purpose**
>
> This function runs continuously in a separate thread to **simulate the arrival of single riders** at regular time intervals. These riders are added to a logical single rider queue, which is **protected by a mutex** and monitored with a counting semaphore.
>
> **Function Behavior**
>
> ```c
> while (1)
> ```
>
> The function loops forever to continuously generate single riders for the queue.
>
> **Lock the Single Rider Queue**
>
> ```c
> pthread_mutex_lock(&single_queue_lock);
> ```
>
> A mutex lock is used to safely update the shared variable `single_riders` and prevent race conditions.
>
> **Check for Queue Overflow**
>
> ```c
> if (single_riders >= MAX_QUEUE * 2)
> ```
>
> The number of single riders is limited to prevent the queue from growing too large. If the queue is full:
>
> - A message is printed.
> - The mutex is unlocked.
> - The thread sleeps briefly before retrying.
>
> ```c
> pthread_mutex_unlock(&single_queue_lock);
> sleep(SINGLE_RIDER_INTERVAL);
> continue;
> ```
>
> **Add a Single Rider to the Queue**
>
> ```c
> single_riders++;
> sem_post(&single_queue);
> ```
>
> If there is space, the single rider count is incremented, and a semaphore is posted to notify other threads (like `cart_loader`) that a single rider is now available.
>
> **Logging**
>
> ```c
> printf("SINGLE - Creating single rider. Total single riders in a queue: %d\n", single_riders);
> ```
>
> Prints a message to the console for debugging or monitoring purposes.
>
> **Unlock and Wait**
>
> ```c
> pthread_mutex_unlock(&single_queue_lock);
> sleep(SINGLE_RIDER_INTERVAL);
> ```
>
> After updating the shared state, the mutex is released, and the thread sleeps for a fixed duration to simulate time between single rider arrivals.
>
> **Summary**
>
> | Step          | Purpose                                             |
> | ------------- | --------------------------------------------------- |
> | Lock mutex    | Prevent concurrent access to the single rider count |
> | Check limit   | Prevent queue overflow                              |
> | Add rider     | Increase count and notify availability              |
> | Log           | Output current status to console                    |
> | Unlock & wait | Release lock and pause before next rider            |
>
---
> Output - ``main()`` function

```c
int main()
{
    sem_init(&single_queue, 0, 0);                // Starts at 0, as no single riders are present yet
    pthread_mutex_init(&single_queue_lock, NULL); // Initialize mutex for single queue
    pthread_t t2;                                 // Thread identifiers
    pthread_create(&t2, NULL, single_create, NULL);
    pthread_join(t2, NULL);
    sem_destroy(&single_queue);                // Clean up semaphore
    pthread_mutex_destroy(&single_queue_lock); // Clean up mutex
    return 0;
}
```

> Terminal Output

```bash
SINGLE - Creating single rider. Total single riders in a queue: 1
SINGLE - Creating single rider. Total single riders in a queue: 2
SINGLE - Creating single rider. Total single riders in a queue: 3
SINGLE - Creating single rider. Total single riders in a queue: 4
SINGLE - Creating single rider. Total single riders in a queue: 5
SINGLE - Creating single rider. Total single riders in a queue: 6
SINGLE - Creating single rider. Total single riders in a queue: 7
SINGLE - Creating single rider. Total single riders in a queue: 8
SINGLE - Creating single rider. Total single riders in a queue: 9
SINGLE - Creating single rider. Total single riders in a queue: 10
 -> Total single riders now is: 10.
 Queue is full. Cannot add more single riders.
 -> Total single riders now is: 10.
 Queue is full. Cannot add more single riders.
```

#### Function `void *cart_loader(void *arg);`

```c
void *cart_loader(void *arg)
{
    while (1)
    {
        // Wait for the next cart
        sleep(CART_INTERVAL);

        // Both queues are empty
        while ((rear == front) && (single_riders == 0))
        {
            // no groups and no singles → wait a bit
            usleep(EMPTY_INTERVAL);
        }

        int seats_left = CART_CAPACITY;
        int cart[CART_CAPACITY]; // Array to hold the groups and single riders in the cart
        int cart_count = 0;      // Counter for the number of groups and single riders in the cart

        pthread_mutex_lock(&group_queue_lock); // Lock the group queue

        int checked = 0;
        while (checked < max_group && front != rear && seats_left > 0)
        {
            sem_wait(&group_queue); // Wait for group availability

            int group_size = group_list[front]; // Peek

            if (seats_left >= group_size)
            {
                cart[cart_count++] = group_size;
                seats_left -= group_size;
                printf(" -> Group of size %d boarded (seats left %d)\n", group_size, seats_left);
                // Log the group size if space is available
                snprintf(group_log[group_log_count++], MAX_LOG_LENGTH, "[%s] Group of size %d boarded", timestamp(), group_size);
                front = (front + 1) % MAX_QUEUE; // Only remove from queue if it boards
            }
            else
            {
                printf(" -> Group of size %d did not fit (seats left %d)\n", group_size, seats_left);
                sem_post(&group_queue); // Repost semaphore since group remains
                break;                  // stop checking more groups this cycle
            }

            checked++;
        }

        pthread_mutex_unlock(&group_queue_lock);

        // Fill leftover seats with single riders (if any)
        while (seats_left > 0)
        {
            if (sem_trywait(&single_queue) == 0)
            {
                pthread_mutex_lock(&single_queue_lock);
                single_riders--;
                pthread_mutex_unlock(&single_queue_lock);
                // Log the single rider count if space is available
                snprintf(single_log[single_log_count++], 64, "[%s] Single rider boarded", timestamp());
                cart[cart_count++] = 1;
                seats_left--;
                printf(" -> Single rider boarded (seats left %d)\n", seats_left);
            }
            else
            {
                break; // no more single riders available
            }
        }

        // Final printout
        char summary[MAX_LOG_LENGTH] = "";
        printf("\nCart departing with:");
        for (int i = 0; i < cart_count; i++)
        {
            printf(" [%d]", cart[i]);
            char temp[8];
            snprintf(temp, sizeof(temp), "[%d]", cart[i]);
            strncat(summary, temp, sizeof(summary) - strlen(summary) - 1);
        }
        printf(" (empty seats: %d)\n", seats_left);

        printf(" -> Queues now — groups: %d, singles: %d\n\n",
               (rear - front + MAX_QUEUE) % MAX_QUEUE,
               single_riders);
        // Log the cart departure
        snprintf(cart_log[cart_log_count++], sizeof(summary), "%s", summary);
    }
}
```

The `cart_loader` function simulates the **loading of a roller coaster cart** at the Baron 1898 ride. It runs continuously in its own thread and performs the following tasks each time a cart "arrives" (every `CART_INTERVAL` seconds):

> **--- Function Overview ---**
>
> ```c
> void *cart_loader(void *arg)
> ```
>
> This is a thread function that:
>
> - Waits for a new cart
> - Fills the cart using a **priority strategy**: groups first, then single riders
> - Logs and prints cart loading activities
>
> ---
>
> **--- Step-by-Step Breakdown ---**
>
> **Wait for Next Cart**
>
> ```c
> sleep(CART_INTERVAL);
> ```
>
> Simulates the time between cart arrivals.
>
> **Wait if No Riders**
>
> ```c
> while ((rear == front) && (single_riders == 0)) { usleep(EMPTY_INTERVAL); }
> ```
>
> If both the group and single rider queues are empty, wait briefly (`EMPTY_INTERVAL`) and recheck.
>
> **--- Cart Preparation ---**
>
> **Initialize Cart State**
>
> ```c
> int seats_left = CART_CAPACITY;
> int cart[CART_CAPACITY]; 
> int cart_count = 0;
> ```
>
> - Prepare an array to hold riders (groups and singles)
> - Track how many are boarded (`cart_count`)
> - Track available seats
>
> **--- Group Boarding (Priority 1) ---**
>
> **Lock and Try to Board Groups**
>
> ```c
> pthread_mutex_lock(&group_queue_lock);
> ```
>
> Protect shared access to the group queue.
>
> **Check Groups in FIFO Order**
>
> ```c
> while (checked < max_group && front != rear && seats_left > 0) {
>     sem_wait(&group_queue); // Wait for a group
>     int group_size = group_list[front]; // Peek group size
> ```
>
> **Board or Skip Group**
>
> - If it fits:
>
> ```c
> cart[cart_count++] = group_size;
> seats_left -= group_size;
> front = (front + 1) % MAX_QUEUE;
> ```
>
> - If it doesn’t fit:
>
> ```c
> sem_post(&group_queue); // Repost so it remains in the queue
> break;
> ```
>
> **Unlock**
>
> ```c
> pthread_mutex_unlock(&group_queue_lock);
> ```
>
> **--- Single Rider Boarding (Priority 2) ---**
>
> **Fill Remaining Seats**
>
> ```c
> while (seats_left > 0) {
>     if (sem_trywait(&single_queue) == 0) {
>         pthread_mutex_lock(&single_queue_lock);
>         single_riders--;
>         pthread_mutex_unlock(&single_queue_lock);
>         cart[cart_count++] = 1;
>         seats_left--;
>     } else break;
> }
> ```
>
> If any seats are still open, try to fill them with single riders.
>
> **--- Log & Print Final Cart State ---**
>
> **Print Departure Summary**
>
> ```c
> printf("\nCart departing with:");
> for (int i = 0; i < cart_count; i++) printf(" [%d]", cart[i]);
> printf(" (empty seats: %d)\n", seats_left);
> ```
>
> **Print Queue Stats**
>
> ```c
> printf(" -> Queues now — groups: %d, singles: %d\n\n",
>        (rear - front + MAX_QUEUE) % MAX_QUEUE,
>        single_riders);
> ```
>
> **Log to `cart_log`, `group_log`, `single_log`** (if present)
>
> These logs are useful for tracking rider boarding events.
>
> **Key Concepts Used**
>
> - **Semaphores (`sem_wait`, `sem_trywait`, `sem_post`)**: manage availability of group and single riders.
> - **Mutexes**: ensure safe access to shared resources (`group_list`, `single_riders`).
> - **Circular Queue Logic**: implemented with `front`, `rear`, and `MAX_QUEUE`.
>
> **Purpose**
>
> Simulate a real-time ride-loading system with realistic constraints:
>
> - Prioritize groups to optimize seating
> - Fill gaps with single riders
> - Log everything for debugging or visual simulation
>
> Output - ``main()`` function

```c
int main()
{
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
```

> Terminal Output

```bash
 -> Creating group of size 3
GROUP - Group added to queue. Current size: 1
SINGLE - Creating single rider. Total single riders in a queue: 1
 -> Creating group of size 2
GROUP - Group added to queue. Current size: 2
 -> Creating group of size 3
GROUP - Group added to queue. Current size: 3
SINGLE - Creating single rider. Total single riders in a queue: 2
 -> Creating group of size 3
GROUP - Group added to queue. Current size: 4
SINGLE - Creating single rider. Total single riders in a queue: 3
 -> Group of size 3 boarded (seats left 3)
 -> Group of size 2 boarded (seats left 1)
 -> Single rider boarded (seats left 0)

Cart departing with: [3] [2] [1] (empty seats: 0)
 -> Queues now — groups: 2, singles: 2

 -> Creating group of size 3
GROUP - Group added to queue. Current size: 3
SINGLE - Creating single rider. Total single riders in a queue: 3
 -> Creating group of size 3
GROUP - Group added to queue. Current size: 4
SINGLE - Creating single rider. Total single riders in a queue: 4
SINGLE - Creating single rider. Total single riders in a queue: 5
 -> Group of size 3 boarded (seats left 3)
 -> Group of size 3 boarded (seats left 0)

Cart departing with: [3] [3] (empty seats: 0)
 -> Queues now — groups: 2, singles: 5

 -> Creating group of size 2
GROUP - Group added to queue. Current size: 3
 -> Creating group of size 2
GROUP - Group added to queue. Current size: 4
SINGLE - Creating single rider. Total single riders in a queue: 6
SINGLE - Creating single rider. Total single riders in a queue: 7
 -> Group of size 3 boarded (seats left 3)
 -> Group of size 3 boarded (seats left 0)

Cart departing with: [3] [3] (empty seats: 0)
 -> Queues now — groups: 2, singles: 7

SINGLE - Creating single rider. Total single riders in a queue: 8
 -> Creating group of size 3
GROUP - Group added to queue. Current size: 3
 -> Creating group of size 3
GROUP - Group added to queue. Current size: 4
SINGLE - Creating single rider. Total single riders in a queue: 9
SINGLE - Creating single rider. Total single riders in a queue: 10
 -> Group of size 2 boarded (seats left 4)
 -> Group of size 2 boarded (seats left 2)
 -> Single rider boarded (seats left 1)
 -> Single rider boarded (seats left 0)

Cart departing with: [2] [2] [1] [1] (empty seats: 0)
 -> Queues now — groups: 2, singles: 8

 -> Creating group of size 2
GROUP - Group added to queue. Current size: 3
SINGLE - Creating single rider. Total single riders in a queue: 9
 -> Creating group of size 3
GROUP - Group added to queue. Current size: 4
SINGLE - Creating single rider. Total single riders in a queue: 10
 -> Group of size 3 boarded (seats left 3)
 -> Group of size 3 boarded (seats left 0)

Cart departing with: [3] [3] (empty seats: 0)
 -> Queues now — groups: 2, singles: 10

 -> Total single riders now is: 10.
 Queue is full. Cannot add more single riders.
 -> Creating group of size 2
GROUP - Group added to queue. Current size: 3
 -> Creating group of size 3
GROUP - Group added to queue. Current size: 4
```

#### Testing

> ``logger.h``

```c
#ifndef LOGGER_H
#define LOGGER_H

#include "config.h"

extern FILE *log_file;                                   // File pointer for logging
extern char group_log[MAX_LOG_ENTRIES][MAX_LOG_LENGTH];  // Array to hold group sizes for logging
extern int group_log_count;                          // Index for the next log entry
extern char single_log[MAX_LOG_ENTRIES][MAX_LOG_LENGTH]; // Array to hold single rider counts for logging
extern int single_log_count;                         // Index for the next log entry
extern char cart_log[MAX_LOG_ENTRIES][MAX_LOG_LENGTH];   // Array to hold cart departure logs
extern int cart_log_count;                           // Index for the next cart log entry

char *timestamp();
void handle_sigint(int sig);

#endif // LOGGER_H
```

>``logger.c``

```c
#include "logger.h"

FILE *log_file;
char group_log[MAX_LOG_ENTRIES][MAX_LOG_LENGTH];
int group_log_count = 0;
char single_log[MAX_LOG_ENTRIES][MAX_LOG_LENGTH];
int single_log_count = 0;
char cart_log[MAX_LOG_ENTRIES][MAX_LOG_LENGTH];
int cart_log_count = 0;

char *timestamp()
{
    static char buffer[16];
    time_t now = time(NULL);
    int elapsed = (int)difftime(now, program_start);
    int minutes = elapsed / 60;
    int seconds = elapsed % 60;
    snprintf(buffer, sizeof(buffer), "%02d:%02d", minutes, seconds);
    return buffer;
}

void handle_sigint(int sig)
{
    log_file = fopen("queue_log.txt", "w");
    if (!log_file)
    {
        perror("Failed to open log file");
        exit(1);
    }

    int max_lines = (group_log_count > single_log_count) ? group_log_count : single_log_count;

    fprintf(log_file, "==================================================================  ===================================================================\n");
    fprintf(log_file, "                             GROUP QUEUE LOG                                                                   SINGLE RIDER LOG\n");
    fprintf(log_file, "==================================================================  ===================================================================\n");
    fprintf(log_file, "| Time  | Action                                                 |  | Time   | Action                                                 |\n");
    fprintf(log_file, "|-------|--------------------------------------------------------|  |--------|--------------------------------------------------------|\n");

    for (int i = 0; i < max_lines; i++)
    {
        char g[64] = "                                                                ";
        char s[64] = "                                                                ";

        if (i < group_log_count)
            strncpy(g, group_log[i], sizeof(g) - 1);
        if (i < single_log_count)
            strncpy(s, single_log[i], sizeof(s) - 1);

        fprintf(log_file, "%-68s  %-68s\n", g, s);
    }

    // Cart departures (printed separately)
    fprintf(log_file, "\n=====================================================================================\n");
    fprintf(log_file, "                                  CART DEPARTURES LOG\n");
    fprintf(log_file, "=====================================================================================\n");

    for (int i = 0; i < cart_log_count; i++)
    {
        fprintf(log_file, "Departure %2d: %s\n", i + 1, cart_log[i]);
    }

    fprintf(log_file, "\nLog complete. %d group events, %d single rider events, %d cart departures.\n",
            group_log_count, single_log_count, cart_log_count);

    fclose(log_file);
    printf("\nLogs saved to queue_log.txt\n");
    exit(0);
}
```

> Checking the output in logfile `queue_log.txt`

```txt
==================================================================  ===================================================================
                             GROUP QUEUE LOG                                                                   SINGLE RIDER LOG
==================================================================  ===================================================================
| Time  | Action                                                 |  | Time   | Action                                                 |
|-------|--------------------------------------------------------|  |--------|--------------------------------------------------------|
[00:00] Created group of size 3                                       [00:00] Single rider added                                          
[00:01] Created group of size 2                                       [00:02] Single rider added                                          
[00:02] Created group of size 3                                       [00:04] Single rider added                                          
[00:03] Created group of size 3                                       [00:05] Single rider boarded                                        
[00:05] Group of size 3 boarded                                       [00:06] Single rider added                                          
[00:05] Group of size 2 boarded                                       [00:08] Single rider added                                          
[00:05] Created group of size 3                                       [00:10] Single rider added                                          
[00:06] Created group of size 3                                       [00:12] Single rider added                                          
[00:10] Group of size 3 boarded                                       [00:14] Single rider added                                          
[00:10] Group of size 3 boarded                                       [00:16] Single rider added                                          
[00:10] Created group of size 2                                       [00:18] Single rider added                                          
[00:11] Created group of size 2                                       [00:20] Single rider boarded                                        
[00:15] Group of size 3 boarded                                       [00:20] Single rider boarded                                        
[00:15] Group of size 3 boarded                                       [00:20] Single rider added                                          
[00:15] Created group of size 3                                       [00:22] Single rider added                                          
[00:16] Created group of size 3                                       [00:25] Single rider added                                          
[00:20] Group of size 2 boarded                                       [00:29] Single rider queue is full                                  
[00:20] Group of size 2 boarded                                       [00:30] Single rider boarded                                        
[00:21] Created group of size 2                                       [00:31] Single rider queue is full                                  
[00:22] Created group of size 3                                       [00:31] Single rider added                                          
[00:25] Group of size 3 boarded                                       [00:33] Single rider queue is full                                  
[00:25] Group of size 3 boarded                                       [00:34] Single rider boarded                                        
[00:26] Created group of size 2                                       [00:35] Single rider queue is full                                  
[00:27] Created group of size 3                                       [00:35] Single rider added                                          
[00:30] Group of size 2 boarded                                       [00:39] Single rider boarded                                        
[00:30] Group of size 3 boarded                                       [00:39] Single rider queue is full                                  
[00:31] Created group of size 3                                       [00:39] Single rider added                                          
[00:30] Created group of size 2                                       [00:43] Single rider queue is full                                  
[00:34] Group of size 2 boarded                                       [00:44] Single rider boarded                                        
[00:34] Group of size 3 boarded                                       [00:44] Single rider boarded                                        
[00:34] Created group of size 2                                       [00:45] Single rider queue is full                                  
[00:35] Created group of size 2                                       [00:45] Single rider added                                          
[00:39] Group of size 3 boarded                                       [00:47] Single rider added                                          
[00:39] Group of size 2 boarded                                       [00:49] Single rider boarded                                        
[00:39] Created group of size 2                                       [00:49] Single rider boarded                                        
[00:40] Created group of size 2                                       [00:49] Single rider added                                          
[00:44] Group of size 2 boarded                                       [00:51] Single rider added                                          
[00:44] Group of size 2 boarded                                       [00:54] Single rider boarded                                        
[00:44] Created group of size 3                                       [00:55] Single rider queue is full                                  
[00:45] Created group of size 2                                       [00:55] Single rider added                                          
[00:49] Group of size 2 boarded                                       [00:59] Single rider queue is full                                  
[00:49] Group of size 2 boarded                                       [01:01] Single rider queue is full                                  
[00:49] Created group of size 3                                       [01:02] Single rider queue is full                                  
[00:50] Created group of size 3                                       [01:02] Single rider boarded                                        
[00:54] Group of size 3 boarded                                       [01:02] Single rider boarded                                        
[00:54] Group of size 2 boarded                                       [01:04] Single rider queue is full                                  
[00:54] Created group of size 2                                       [01:04] Single rider added                                          
[00:55] Created group of size 2                                       [01:06] Single rider added                                          
[00:59] Group of size 3 boarded                                       [01:07] Single rider boarded                                        
[00:59] Group of size 3 boarded                                       [01:08] Single rider added                                          
[00:59] Created group of size 2                                       [01:12] Single rider queue is full                                  
[01:00] Created group of size 3                                       [01:14] Single rider queue is full                                  
[01:02] Group of size 2 boarded                                       [01:16] Single rider queue is full                                  
[01:02] Group of size 2 boarded                                       [01:17] Single rider boarded                                        
[01:03] Created group of size 3                                       [01:18] Single rider queue is full                                  
[01:04] Created group of size 3                                       [01:18] Single rider added                                          
[01:07] Group of size 2 boarded                                                                                                           
[01:07] Group of size 3 boarded                                                                                                           
[01:08] Created group of size 3                                                                                                           
[01:09] Created group of size 2                                                                                                           
[01:12] Group of size 3 boarded                                                                                                           
[01:12] Group of size 3 boarded                                                                                                           
[01:13] Created group of size 2                                                                                                           
[01:14] Created group of size 2                                                                                                           
[01:17] Group of size 3 boarded                                                                                                           
[01:17] Group of size 2 boarded                                                                                                           
[01:18] Created group of size 3                                                                                                           
[01:19] Created group of size 3                                                                                                           

=====================================================================================
                                  CART DEPARTURES LOG
=====================================================================================
Departure  1: [3][2][1]
Departure  2: [3][3]
Departure  3: [3][3]
Departure  4: [2][2][1][1]
Departure  5: [3][3]
Departure  6: [2][3][1]
Departure  7: [2][3][1]
Departure  8: [3][2][1]
Departure  9: [2][2][1][1]
Departure 10: [2][2][1][1]
Departure 11: [3][2][1]
Departure 12: [3][3]
Departure 13: [2][2][1][1]
Departure 14: [2][3][1]
Departure 15: [3][3]
Departure 16: [3][2][1]

Log complete. 68 group events, 56 single rider events, 16 cart departures.
```

From the log file, we can check 10 first value of group queue and single riders

```txt
> Group queue: [3][2] [3][3] [3][3] [2][2] [3][3] [2][3] 
> Single board:   [1]    [0]    [0] [1][1]           [1]
```

which is the same with the first 5 carts departure.

### Solution - Optional part

#### Feature 1
>
> Make sure that every now and then single riders can and will join. For instance if two rows/carts after each other don’t have a single rider (because you had nice groups of an even number) make sure that the every other row/cart every other row/cart (one in two) will have one (or more) single riders, even if that means that a group of 2 or 3 which could have been seated is ’passed over’. Thus, if it seems that two row/carts after each other can be filled normally, keep one group of two (or 3) in the queue and fill the next seats with single riders.
>
> With this features we should add tracker

```c
int carts_without_singles = 0;
```

> And modify these Config

```c
// QUEUE CONFIGURATION
#define MAX_QUEUE 100           // Maximum size of the group queue
#define CART_CAPACITY 12        // Fixed seats per row
````

> And modify function `cart_loader()`

```c
void *cart_loader(void *arg)
{
    while (1)
    {
        // Wait for the next cart
        sleep(CART_INTERVAL);

        // Both queues are empty
        while ((rear == front) && (single_riders == 0))
        {
            // no groups and no singles → wait a bit
            usleep(EMPTY_INTERVAL);
        }

        int seats_left = CART_CAPACITY;
        int cart[CART_CAPACITY]; // Array to hold the groups and single riders in the cart
        int cart_count = 0;      // Counter for the number of groups and single riders in the cart
        int enforced_singles_fairness = (carts_without_singles >= 2) ? 1 : 0; // Flag to enforce fairness for single riders

        pthread_mutex_lock(&group_queue_lock); // Lock the group queue

        int checked = 0;
        int group_skipped_for_fairness = 0; // Flag to ensure only one group is skipped

        while (checked < max_group && front != rear && seats_left > 0)
        {
            sem_wait(&group_queue);             // Wait for group availability
            int group_size = group_list[front]; // Peek without removing

            if (enforced_singles_fairness && !group_skipped_for_fairness)
            {
                // Force skip one group to make room for singles
                printf(" -> Fairness rule: Skipping group of size %d to allow single rider boarding\n", group_size);
                snprintf(group_log[group_log_count++], MAX_LOG_LENGTH,
                         "[%s] Fairness: Skipped group of size %d at index %d", timestamp(), group_size, front);
                sem_post(&group_queue);         // Return the group to the queue
                group_skipped_for_fairness = 1; // Only skip one group
                checked++;
                continue;
            }

            if (seats_left >= group_size)
            {
                cart[cart_count++] = group_size;
                seats_left -= group_size;
                printf(" -> Group of size %d boarded (seats left %d)\n", group_size, seats_left);
                snprintf(group_log[group_log_count++], MAX_LOG_LENGTH,
                         "[%s] Group of size %d index at %d boarded (seats left %d)", timestamp(), group_size, front, seats_left);
                front = (front + 1) % MAX_QUEUE;
            }
            else
            {
                printf(" -> Group of size %d did not fit (seats left %d)\n", group_size, seats_left);
                sem_post(&group_queue); // Restore group to queue
                break;
            }

            checked++;
        }

        pthread_mutex_unlock(&group_queue_lock);

        int singles_boarded = 0; // Counter for single riders boarded in this cart
        // Fill leftover seats with single riders (if any)
        while (seats_left > 0)
        {
            if (sem_trywait(&single_queue) == 0)
            {
                pthread_mutex_lock(&single_queue_lock);
                single_riders--;
                pthread_mutex_unlock(&single_queue_lock);
                // Log the single rider count if space is available
                snprintf(single_log[single_log_count++], 64, "[%s] Single rider boarded", timestamp());
                cart[cart_count++] = 1;
                seats_left--;
                singles_boarded++;
                printf(" -> Single rider boarded (seats left %d)\n", seats_left);
            }
            else
            {
                break; // no more single riders available
            }
        }

        // Log the number of single riders boarded
        if (singles_boarded == 0)
            carts_without_singles++;
        else
            carts_without_singles = 0;

        // Final printout
        char summary[MAX_LOG_LENGTH] = "";
        printf("\nCart departing with:");
        for (int i = 0; i < cart_count; i++)
        {
            printf(" [%d]", cart[i]);
            char temp[8];
            snprintf(temp, sizeof(temp), "[%d]", cart[i]);
            strncat(summary, temp, sizeof(summary) - strlen(summary) - 1);
        }
        printf(" (empty seats: %d)\n", seats_left);

        printf(" -> Queues now — groups: %d, singles: %d\n\n",
               (rear - front + MAX_QUEUE) % MAX_QUEUE,
               single_riders);
        // Log the cart departure
        snprintf(cart_log[cart_log_count++], sizeof(summary), "%s", summary);
    }
}
```

> **Testing** (sample file log: `/log/f1_queue_log.txt`)
>
> Maintain `group_create()` for test case

```c
#define TEST_GROUP_FAIRNESS 8 // Number of groups to test fairness condition
int test_fairness[TEST_GROUP_FAIRNESS] = {3, 3, 3, 3, 3, 3, 3, 3}; // Array to test fairness condition
int test_index = 0; // Index for testing fairness condition

void *group_create(void *arg)
{
    while (1)
    {
        pthread_mutex_lock(&group_queue_lock); // Lock the group queue
        if ((rear + 1) % MAX_QUEUE != front)
        {
            int group_size = 0; // Initialize group size
            if(test_index < TEST_GROUP_FAIRNESS) {
                group_size = test_fairness[test_index++]; // Use predefined group sizes for testing fairness
            }
            else
                group_size = rand() % (max_group_size - 1) + 2; // Random group size between 2 and max_group_size
            // group_size = rand() % (max_group_size - 1) + 2; // Random group size between 2 and max_group_size
            // Log the group size if space is available
            if (group_log_count < MAX_LOG_ENTRIES)
                // Log the group creation with timestamp
                snprintf(group_log[group_log_count++], MAX_LOG_LENGTH, "[%s] Created group of size %d", timestamp(), group_size);
            printf(" -> Creating group of size %d\n", group_size);
            group_list[rear] = group_size; // Add group size to the queue
            rear = (rear + 1) % MAX_QUEUE; // Update rear index
            printf("GROUP - Group added to queue. Current size: %d\n", (rear - front + MAX_QUEUE) % MAX_QUEUE);
            sem_post(&group_queue); // Signal that a group has been added
        }
        pthread_mutex_unlock(&group_queue_lock); // Unlock the group queue
        sleep(GROUP_RIDER_INTERVAL);             // Wait before creating the next group
    }
}
```

> Log file

```txt
==================================================================  ===================================================================
                         GROUP QUEUE LOG                                                   SINGLE RIDER LOG
==================================================================  ===================================================================
| Time   | Action                                                |  | Time   | Action                                                 |
|--------|-------------------------------------------------------|  |--------|--------------------------------------------------------|
[00:00] Created group of size 3                                       [00:00] Single rider added                                          
[00:01] Created group of size 3                                       [00:02] Single rider added                                          
[00:02] Created group of size 3                                       [00:04] Single rider added                                          
[00:03] Created group of size 3                                       [00:06] Single rider added                                          
[00:04] Created group of size 3                                       [00:08] Single rider added                                          
[00:05] Group of size 3 index at 0 boarded (seats left 9)             [00:10] Single rider added                                          
[00:05] Group of size 3 index at 1 boarded (seats left 6)             [00:12] Single rider added                                          
[00:05] Group of size 3 index at 2 boarded (seats left 3)             [00:14] Single rider added                                          
[00:05] Group of size 3 index at 3 boarded (seats left 0)             [00:15] Single rider boarded                                        
[00:05] Created group of size 3                                       [00:16] Single rider added                                          
[00:06] Created group of size 3                                       [00:18] Single rider added                                          
[00:07] Created group of size 3                                       [00:20] Single rider added                                          
[00:08] Created group of size 3                                       [00:20] Single rider boarded                                        
[00:09] Created group of size 2                                       [00:20] Single rider boarded                                        
[00:10] Group of size 3 index at 4 boarded (seats left 9)             [00:22] Single rider added                                          
[00:10] Group of size 3 index at 5 boarded (seats left 6)             [00:24] Single rider added                                          
[00:10] Group of size 3 index at 6 boarded (seats left 3)             [00:25] Single rider boarded                                        
[00:10] Group of size 3 index at 7 boarded (seats left 0)             [00:26] Single rider added                                          
[00:10] Created group of size 3                                       [00:28] Single rider added                                          
[00:11] Created group of size 3                                       [00:30] Single rider added                                          
[00:12] Created group of size 3                                       [00:32] Single rider added                                          
[00:13] Created group of size 3                                       [00:34] Single rider added                                          
[00:14] Created group of size 2                                       [00:35] Single rider boarded                                        
[00:15] Fairness: Skipped group of size 3 at index 8                  [00:36] Single rider added                                          
[00:15] Group of size 3 index at 8 boarded (seats left 9)             [00:38] Single rider added                                          
[00:15] Group of size 2 index at 9 boarded (seats left 7)             [00:40] Single rider added                                          
[00:15] Group of size 3 index at 10 boarded (seats left 4)            [00:42] Single rider added                                          
[00:15] Group of size 3 index at 11 boarded (seats left 1)            [00:44] Single rider added                                          
[00:15] Created group of size 2                                       [00:46] Single rider added                                          
[00:16] Created group of size 3                                       [00:48] Single rider added                                          
[00:17] Created group of size 3                                                                                                           
[00:18] Created group of size 2                                                                                                           
[00:19] Created group of size 3                                                                                                           
[00:20] Group of size 3 index at 12 boarded (seats left 9)                                                                                
[00:20] Group of size 3 index at 13 boarded (seats left 6)                                                                                
[00:20] Group of size 2 index at 14 boarded (seats left 4)                                                                                
[00:20] Group of size 2 index at 15 boarded (seats left 2)                                                                                
[00:20] Created group of size 2                                                                                                           
[00:21] Created group of size 3                                                                                                           
[00:22] Created group of size 3                                                                                                           
[00:23] Created group of size 2                                                                                                           
[00:24] Created group of size 2                                                                                                           
[00:25] Group of size 3 index at 16 boarded (seats left 9)                                                                                
[00:25] Group of size 3 index at 17 boarded (seats left 6)                                                                                
[00:25] Group of size 2 index at 18 boarded (seats left 4)                                                                                
[00:25] Group of size 3 index at 19 boarded (seats left 1)                                                                                
[00:25] Created group of size 2                                                                                                           
[00:26] Created group of size 2                                                                                                           
[00:27] Created group of size 2                                                                                                           
[00:28] Created group of size 3                                                                                                           
[00:29] Created group of size 2                                                                                                           
[00:30] Group of size 2 index at 20 boarded (seats left 10)                                                                               
[00:30] Group of size 3 index at 21 boarded (seats left 7)                                                                                
[00:30] Group of size 3 index at 22 boarded (seats left 4)                                                                                
[00:30] Group of size 2 index at 23 boarded (seats left 2)                                                                                
[00:30] Group of size 2 index at 24 boarded (seats left 0)                                                                                
[00:30] Created group of size 3                                                                                                           
[00:31] Created group of size 3                                                                                                           
[00:32] Created group of size 2                                                                                                           
[00:33] Created group of size 2                                                                                                           
[00:34] Created group of size 2                                                                                                           
[00:35] Group of size 2 index at 25 boarded (seats left 10)                                                                               
[00:35] Group of size 2 index at 26 boarded (seats left 8)                                                                                
[00:35] Group of size 2 index at 27 boarded (seats left 6)                                                                                
[00:35] Group of size 3 index at 28 boarded (seats left 3)                                                                                
[00:35] Group of size 2 index at 29 boarded (seats left 1)                                                                                
[00:35] Created group of size 3                                                                                                           
[00:36] Created group of size 3                                                                                                           
[00:37] Created group of size 3                                                                                                           
[00:38] Created group of size 3                                                                                                           
[00:39] Created group of size 2                                                                                                           
[00:40] Group of size 3 index at 30 boarded (seats left 9)                                                                                
[00:40] Group of size 3 index at 31 boarded (seats left 6)                                                                                
[00:40] Group of size 2 index at 32 boarded (seats left 4)                                                                                
[00:40] Group of size 2 index at 33 boarded (seats left 2)                                                                                
[00:40] Group of size 2 index at 34 boarded (seats left 0)                                                                                
[00:40] Created group of size 2                                                                                                           
[00:41] Created group of size 2                                                                                                           
[00:42] Created group of size 3                                                                                                           
[00:43] Created group of size 3                                                                                                           
[00:44] Created group of size 3                                                                                                           
[00:45] Group of size 3 index at 35 boarded (seats left 9)                                                                                
[00:45] Group of size 3 index at 36 boarded (seats left 6)                                                                                
[00:45] Group of size 3 index at 37 boarded (seats left 3)                                                                                
[00:45] Group of size 3 index at 38 boarded (seats left 0)                                                                                
[00:45] Created group of size 2                                                                                                           
[00:46] Created group of size 3                                                                                                           
[00:47] Created group of size 2                                                                                                           
[00:48] Created group of size 3                                                                                                           

=====================================================================================
                                  CART DEPARTURES LOG
=====================================================================================
Departure  1: [3][3][3][3]
Departure  2: [3][3][3][3]
Departure  3: [3][2][3][3][1]
Departure  4: [3][3][2][2][1][1]
Departure  5: [3][3][2][3][1]
Departure  6: [2][3][3][2][2]
Departure  7: [2][2][2][3][2][1]
Departure  8: [3][3][2][2][2]
Departure  9: [3][3][3][3]

Log complete. 89 group events, 30 single rider events, 9 cart departures.

```

After checking we have

```txt
Group queue [3][3][3][3] [3][3][3][3]           [3][2][3][3]
Single riders        [0]          [0] Fairness activate  [1]
```

-> Passed

#### Feature 2

> In the real Eftelingworld a cart contains three row’s. And most people will want to sit in the front row then. This means we have an additional queue for row one (thus: single rider queue, row 1 queue and a queue for row 2 and 3 combined). Now about every 10 seconds a cart of 3 rows will leave. Change everything to accommodate this.
>
> For this feature, I split cart into 2 carts:

```c
// define globals here only once!
sem_t group_queue;
sem_t single_queue;
sem_t vip_group_queue; // Semaphore for VIP group queue

pthread_mutex_t group_queue_lock;
pthread_mutex_t single_queue_lock;
pthread_mutex_t vip_group_queue_lock; // Mutex for VIP group queue

int group_list[MAX_QUEUE];
int front = 0;
int rear = 0;
int vip_group_list[MAX_QUEUE]; // Array to hold VIP group sizes for the VIP cart
int vip_front = 0;             // Index for the front of the VIP group queue
int vip_rear = 0;              // Index for the rear of the VIP group queue

int single_riders = 0;
int max_group_size = 3;

int max_vip_group = (6 / 2) - 1;
int max_group = (12 / 2) - 1;
int carts_without_singles = 0;
```

> Maintain function ``cart_loader()``

```c
void *cart_loader(void *arg)
{
    while (1)
    {
        sleep(CART_INTERVAL);

        // Wait only if all queues are empty
        while ((vip_rear == vip_front) && (rear == front) && (single_riders == 0))
        {
            // no groups and no singles → wait a bit
            usleep(EMPTY_INTERVAL);
        }
        int singles_boarded = 0;                                              // Counter for single riders boarded in this cart
        int enforced_singles_fairness = (carts_without_singles >= 2) ? 1 : 0; // Flag to enforce fairness for single riders
        int group_skipped_for_fairness = 0;                                   // Flag to ensure only one group is skipped
        // VIP row setup
        int vip_seats_left = 6; // Seats available in the cart for VIP groups
        int vip_cart[6];        // Array to hold the groups and single riders in the cart
        int vip_cart_count = 0; // Counter for the number of groups and single riders in the cart
        int vip_checked = 0;    // Counter for VIP groups checked
        // Vip row
        pthread_mutex_lock(&vip_group_queue_lock); // Lock the VIP group queue
        while (vip_checked < max_vip_group && vip_front != vip_rear && vip_seats_left > 0)
        {
            sem_wait(&vip_group_queue);                     // Wait for group availability
            int vip_group_size = vip_group_list[vip_front]; // Peek without removing
            if (enforced_singles_fairness && !group_skipped_for_fairness)
            {
                // Force skip one group to make room for singles
                printf(" -> Fairness rule: Skipping group of size %d to allow single rider boarding\n", vip_group_size);
                snprintf(vip_group_log[vip_group_log_count++], MAX_LOG_LENGTH,
                         "[%s] VIP Fairness: Skipped group of size %d at index %d", timestamp(), vip_group_size, front);
                sem_post(&vip_group_queue);         // Return the group to the queue
                group_skipped_for_fairness = 1; // Only skip one group
                vip_checked++;
                continue;
            }
            if (vip_seats_left >= vip_group_size)
            {
                vip_cart[vip_cart_count++] = vip_group_size;
                vip_seats_left -= vip_group_size;
                printf(" -> Group of size %d boarded (seats left %d)\n", vip_group_size, vip_seats_left);
                snprintf(vip_group_log[vip_group_log_count++], 100,
                         "[%s] VIP Group of size %d index at %d boarded (seats left %d)", timestamp(), vip_group_size, vip_front, vip_seats_left);
                vip_front = (vip_front + 1) % MAX_QUEUE;
            }
            else
            {
                printf(" -> VIP Group of size %d did not fit (seats left %d)\n", vip_group_size, vip_seats_left);
                sem_post(&vip_group_queue); // Restore group to queue
                break;
            }
            vip_checked++;
        }
        pthread_mutex_unlock(&vip_group_queue_lock);
        // Fill leftover seats with single riders (if any)
        while (vip_seats_left > 0)
        {
            if (sem_trywait(&single_queue) == 0)
            {
                pthread_mutex_lock(&single_queue_lock);
                single_riders--;
                pthread_mutex_unlock(&single_queue_lock);
                // Log the single rider count if space is available
                snprintf(single_log[single_log_count++], MAX_LOG_LENGTH, "[%s] VIP Row: Single rider boarded", timestamp());
                vip_cart[vip_cart_count++] = 1;
                vip_seats_left--;
                singles_boarded++;
                printf(" -> Single rider boarded VIP row (seats left %d)\n", vip_seats_left);
            }
            else
            {
                break; // no more single riders available
            }
        }
        // Main cart setup
        pthread_mutex_lock(&group_queue_lock); // Lock the group queue
        int seats_left = 12;                   // Seats available in the cart for regular groups and single riders
        int cart[12];                          // Array to hold the groups and single riders in the cart
        int cart_count = 0;                    // Counter for the number of groups and single riders in the cart
        int checked = 0;                       // Counter for groups checked
        while (checked < max_group && front != rear && seats_left > 0)
        {
            sem_wait(&group_queue);             // Wait for group availability
            int group_size = group_list[front]; // Peek without removing
            if (enforced_singles_fairness && !group_skipped_for_fairness)
            {
                // Force skip one group to make room for singles
                printf(" -> Fairness rule: Skipping group of size %d to allow single rider boarding\n", group_size);
                snprintf(group_log[group_log_count++], MAX_LOG_LENGTH,
                         "[%s] Fairness: Skipped group of size %d at index %d", timestamp(), group_size, front);
                sem_post(&group_queue);         // Return the group to the queue
                group_skipped_for_fairness = 1; // Only skip one group
                checked++;
                continue;
            }
            if (seats_left >= group_size)
            {
                cart[cart_count++] = group_size;
                seats_left -= group_size;
                printf(" -> Group of size %d boarded (seats left %d)\n", group_size, seats_left);
                snprintf(group_log[group_log_count++], 100,
                         "[%s] Main Group of size %d index at %d boarded (seats left %d)", timestamp(), group_size, front, seats_left);
                front = (front + 1) % MAX_QUEUE;
            }
            else
            {
                printf(" -> Group of size %d did not fit (seats left %d)\n", group_size, seats_left);
                sem_post(&group_queue); // Restore group to queue
                break;
            }
            checked++;
        }
        pthread_mutex_unlock(&group_queue_lock);
        // Fill leftover seats with single riders (if any)
        while (seats_left > 0)
        {
            if (sem_trywait(&single_queue) == 0)
            {
                pthread_mutex_lock(&single_queue_lock);
                single_riders--;
                pthread_mutex_unlock(&single_queue_lock);
                // Log the single rider count if space is available
                snprintf(single_log[single_log_count++], MAX_LOG_LENGTH, "[%s] Main Row: Single rider boarded", timestamp());
                cart[cart_count++] = 1;
                seats_left--;
                singles_boarded++;
                printf(" -> Single rider boarded main row (seats left %d)\n", seats_left);
            }
            else
            {
                break; // no more single riders available
            }
        }

        // Log the number of single riders boarded
        if (singles_boarded == 0)
            carts_without_singles++;
        else
            carts_without_singles = 0;

        char vip_summary[MAX_LOG_LENGTH] = "VIP Row:";
        char r23_summary[MAX_LOG_LENGTH] = "Rows 2+3:";

        printf("\nCart departing with:\n");

        printf("Row 1 (VIP):");
        for (int i = 0; i < vip_cart_count; i++)
        {
            printf(" [%d]", vip_cart[i]);
            char temp[16];
            snprintf(temp, sizeof(temp), " [%d]", vip_cart[i]);
            strncat(vip_summary, temp, sizeof(vip_summary) - strlen(vip_summary) - 1);
        }
        printf("\n");

        printf("Rows 2+3:");
        for (int i = 0; i < cart_count; i++)
        {
            printf(" [%d]", cart[i]);
            char temp[16];
            snprintf(temp, sizeof(temp), " [%d]", cart[i]);
            strncat(r23_summary, temp, sizeof(r23_summary) - strlen(r23_summary) - 1);
        }
        printf("\n");

        printf("(empty seats: VIP=%d, R23=%d)\n", vip_seats_left, seats_left);
        printf(" -> Queues now — vip groups: %d, groups: %d, singles: %d\n\n",
               (vip_rear - vip_front + MAX_QUEUE) % MAX_QUEUE,
               (rear - front + MAX_QUEUE) % MAX_QUEUE,
               single_riders);

        // Save each row's summary on separate lines in the log
        if (cart_log_count + 1 < MAX_LOG_ENTRIES)
        {
            snprintf(cart_log[cart_log_count++], MAX_LOG_LENGTH, "%s", vip_summary);
            snprintf(cart_log[cart_log_count++], MAX_LOG_LENGTH, "%s", r23_summary);
        }
    }
}
```

> The function `cart_loader(void *arg)` simulates a roller coaster cart being loaded with riders at fixed intervals. It performs **fair, synchronized queue processing** using **mutexes and semaphores** to handle VIP groups, normal groups, and single riders. Here's a structured explanation:
>
> **Loop Behavior**
>
> ```c
> while (1) { sleep(CART_INTERVAL); ... }
> ```
>
> - Runs **forever**, representing continuous cart operation.
> - Each iteration simulates the **arrival of a cart** after a fixed interval.
>
> **Queue Check & Delay**
>
> ```c
> while ((vip_rear == vip_front) && (rear == front) && (single_riders == 0)) {
>     usleep(EMPTY_INTERVAL);
> }
> ```
>
> - If all queues are empty, it waits briefly.
> - Prevents cart from departing empty too quickly.
>
> **Fairness Policy Setup**
>
> ```c
> int enforced_singles_fairness = (carts_without_singles >= 2) ? 1 : 0;
> ```
>
> - If 2 consecutive carts had **no single riders**, force fairness in the next cart.
> - `group_skipped_for_fairness` ensures only **one group is skipped** per cart to allow singles.
>
> ---
>
> **VIP Row Loading (Row 1)**
>
> ```c
> pthread_mutex_lock(&vip_group_queue_lock);
> while (...) {
>     sem_wait(&group_queue); // Wait for VIP group
>     ...
> }
> pthread_mutex_unlock(&vip_group_queue_lock);
> ```
>
> - Loads VIP groups (max `max_vip_group` entries) into a 6-seat VIP row.
> - If a group doesn't fit, it's skipped or returned.
> - If fairness is enforced, a group may be **skipped** to allow single riders.
> - Then fills remaining seats with single riders (if any).
>
> **Main Cart Loading (Rows 2–3)**
>
> ```c
> pthread_mutex_lock(&group_queue_lock);
> while (...) {
>     sem_wait(&group_queue); // Wait for regular group
>     ...
> }
> pthread_mutex_unlock(&group_queue_lock);
> ```
>
> - Loads up to `max_group` groups into the 12-seat main cart.
> - Applies same fairness logic (can skip one group to make room for singles).
> - Then fills remaining seats with single riders.
>
> **Logging & Summary**
>
> ```c
> if (cart_log_count < MAX_LOG_ENTRIES)
>     snprintf(cart_log[cart_log_count++], MAX_LOG_LENGTH, "%s", summary);
> ```
>
> - After loading, it prints and logs:
>   - What boarded VIP row and main rows
>   - Remaining seats
>   - Current queue sizes
>   - Increments `carts_without_singles` if no single riders boarded
>
> **Thread-Safety**
>
> - Uses `pthread_mutex_lock`/`unlock` for safe access to shared queues.
> - Uses `sem_wait`, `sem_post`, and `sem_trywait` to synchronize resource availability (groups/single riders).
>
> **Summary**
>
> This function:
>
> - Emulates periodic cart dispatch
> - Prioritizes fair treatment of single riders after a few full-group carts
> - Carefully manages seats among VIPs, groups, and singles
> - Synchronizes all shared data to avoid race conditions
> - Logs all events for post-run analysis

---

> Also update the ``logger.c```

```c
#include "logger.h"

FILE *log_file;
char group_log[MAX_LOG_ENTRIES][MAX_LOG_LENGTH];
int group_log_count = 0;
char vip_group_log[MAX_LOG_ENTRIES][MAX_LOG_LENGTH];
int vip_group_log_count = 0;
char single_log[MAX_LOG_ENTRIES][MAX_LOG_LENGTH];
int single_log_count = 0;
char cart_log[MAX_LOG_ENTRIES][MAX_LOG_LENGTH];
int cart_log_count = 0;

char *timestamp()
{
    static char buffer[16];
    time_t now = time(NULL);
    int elapsed = (int)difftime(now, program_start);
    int minutes = elapsed / 60;
    int seconds = elapsed % 60;
    snprintf(buffer, sizeof(buffer), "%02d:%02d", minutes, seconds);
    return buffer;
}

void handle_sigint(int sig)
{
    log_file = fopen("queue_log.txt", "w");
    if (!log_file)
    {
        perror("Failed to open log file");
        exit(1);
    }

    fprintf(log_file, "===================================================================\n");
    fprintf(log_file, "                     VIP GROUP QUEUE LOG                           \n");
    fprintf(log_file, "===================================================================\n");
    fprintf(log_file, "| Time   | Action                                                 |\n");
    fprintf(log_file, "|--------|--------------------------------------------------------|\n");

    for (int i = 0; i < vip_group_log_count; i++)
    {
        char g[128] = "                                                                ";

        if (i < vip_group_log_count)
            strncpy(g, vip_group_log[i], sizeof(g) - 1);

        fprintf(log_file, "%-132s\n", g);
    }


    fprintf(log_file, "===================================================================\n");
    fprintf(log_file, "                         GROUP QUEUE LOG                           \n");
    fprintf(log_file, "===================================================================\n");
    fprintf(log_file, "| Time   | Action                                                 |\n");
    fprintf(log_file, "|--------|--------------------------------------------------------|\n");

    for (int i = 0; i < group_log_count; i++)
    {
        char g[128] = "                                                                ";

        if (i < group_log_count)
            strncpy(g, group_log[i], sizeof(g) - 1);

        fprintf(log_file, "%-132s\n", g);
    }

    fprintf(log_file, "===================================================================\n");
    fprintf(log_file, "                   SINGLE RIDER LOG                                \n");
    fprintf(log_file, "===================================================================\n");
    fprintf(log_file, "| Time   | Action                                                 |\n");
    fprintf(log_file, "|--------|--------------------------------------------------------|\n");

    for (int i = 0; i < single_log_count; i++)
    {
        char s[128] = "                                                                ";
        if (i < single_log_count)
            strncpy(s, single_log[i], sizeof(s) - 1);

        fprintf(log_file, "%-132s\n", s);
    }

    // Cart departures (printed separately)
    fprintf(log_file, "\n=====================================================================================\n");
    fprintf(log_file, "                                  CART DEPARTURES LOG\n");
    fprintf(log_file, "=====================================================================================\n");

    for (int i = 0; i < cart_log_count; i++)
    {
        fprintf(log_file, "Departure %2d: %s\n", i + 1, cart_log[i]);
    }

    fprintf(log_file, "\nLog complete. %d group events, %d single rider events, %d cart departures.\n",
            group_log_count, single_log_count, cart_log_count);

    fclose(log_file);
    printf("\nLogs saved to queue_log.txt\n");
    exit(0);
}
```

> **Testing** (sample file log: `/log/f12_queue_log.txt`)

```txt
===================================================================
                     VIP GROUP QUEUE LOG                           
===================================================================
| Time   | Action                                                 |
|--------|--------------------------------------------------------|
[00:00] VIP Created group of size 2                                                                                                 
[00:01] VIP Created group of size 3                                                                                                 
[00:02] VIP Created group of size 3                                                                                                 
[00:04] VIP Created group of size 3                                                                                                 
[00:07] VIP Created group of size 2                                                                                                 
[00:10] VIP Group of size 2 index at 0 boarded (seats left 4)                                                                       
[00:10] VIP Group of size 3 index at 1 boarded (seats left 1)                                                                       
[00:10] VIP Created group of size 2                                                                                                 
[00:11] VIP Created group of size 3                                                                                                 
[00:14] VIP Created group of size 3                                                                                                 
[00:15] VIP Created group of size 2                                                                                                 
[00:17] VIP Created group of size 3                                                                                                 
[00:18] VIP Created group of size 2                                                                                                 
[00:19] VIP Created group of size 2                                                                                                 
[00:20] VIP Group of size 3 index at 2 boarded (seats left 3)                                                                       
[00:20] VIP Group of size 3 index at 3 boarded (seats left 0)                                                                       
[00:20] VIP Created group of size 3                                                                                                 
[00:21] VIP Created group of size 3                                                                                                 
[00:24] VIP Created group of size 2                                                                                                 
[00:25] VIP Created group of size 2                                                                                                 
[00:26] VIP Created group of size 2                                                                                                 
[00:30] VIP Group of size 2 index at 4 boarded (seats left 4)                                                                       
[00:30] VIP Group of size 2 index at 5 boarded (seats left 2)                                                                       
[00:30] VIP Created group of size 3                                                                                                 
[00:34] VIP Created group of size 3                                                                                                 
[00:39] VIP Created group of size 2                                                                                                 
[00:40] VIP Group of size 3 index at 6 boarded (seats left 3)                                                                       
[00:40] VIP Group of size 3 index at 7 boarded (seats left 0)                                                                       
[00:40] VIP Created group of size 2                                                                                                 
[00:43] VIP Created group of size 3                                                                                                 
[00:47] VIP Created group of size 2                                                                                                 
[00:50] VIP Group of size 2 index at 8 boarded (seats left 4)                                                                       
[00:50] VIP Group of size 3 index at 9 boarded (seats left 1)                                                                       
[00:50] VIP Created group of size 2                                                                                                 
[00:52] VIP Created group of size 3                                                                                                 
[00:53] VIP Created group of size 2                                                                                                 
[00:54] VIP Created group of size 2                                                                                                 
[00:56] VIP Created group of size 2                                                                                                 
[00:58] VIP Created group of size 3                                                                                                 
===================================================================
                         GROUP QUEUE LOG                           
===================================================================
| Time   | Action                                                 |
|--------|--------------------------------------------------------|
[00:03] Created group of size 2                                                                                                     
[00:05] Created group of size 3                                                                                                     
[00:06] Created group of size 3                                                                                                     
[00:08] Created group of size 2                                                                                                     
[00:09] Created group of size 2                                                                                                     
[00:10] Main Group of size 2 index at 0 boarded (seats left 10)                                                                     
[00:10] Main Group of size 3 index at 1 boarded (seats left 7)                                                                      
[00:10] Main Group of size 3 index at 2 boarded (seats left 4)                                                                      
[00:10] Main Group of size 2 index at 3 boarded (seats left 2)                                                                      
[00:10] Main Group of size 2 index at 4 boarded (seats left 0)                                                                      
[00:12] Created group of size 2                                                                                                     
[00:13] Created group of size 3                                                                                                     
[00:16] Created group of size 2                                                                                                     
[00:20] Main Group of size 2 index at 5 boarded (seats left 10)                                                                     
[00:20] Main Group of size 3 index at 6 boarded (seats left 7)                                                                      
[00:20] Main Group of size 2 index at 7 boarded (seats left 5)                                                                      
[00:22] Created group of size 3                                                                                                     
[00:23] Created group of size 2                                                                                                     
[00:27] Created group of size 3                                                                                                     
[00:28] Created group of size 2                                                                                                     
[00:29] Created group of size 3                                                                                                     
[00:30] Main Group of size 3 index at 8 boarded (seats left 9)                                                                      
[00:30] Main Group of size 2 index at 9 boarded (seats left 7)                                                                      
[00:30] Main Group of size 3 index at 10 boarded (seats left 4)                                                                     
[00:30] Main Group of size 2 index at 11 boarded (seats left 2)                                                                     
[00:31] Created group of size 3                                                                                                     
[00:32] Created group of size 3                                                                                                     
[00:33] Created group of size 3                                                                                                     
[00:35] Created group of size 3                                                                                                     
[00:36] Created group of size 3                                                                                                     
[00:37] Created group of size 3                                                                                                     
[00:38] Created group of size 2                                                                                                     
[00:40] Main Group of size 3 index at 12 boarded (seats left 9)                                                                     
[00:40] Main Group of size 3 index at 13 boarded (seats left 6)                                                                     
[00:40] Main Group of size 3 index at 14 boarded (seats left 3)                                                                     
[00:40] Main Group of size 3 index at 15 boarded (seats left 0)                                                                     
[00:41] Created group of size 2                                                                                                     
[00:42] Created group of size 2                                                                                                     
[00:44] Created group of size 3                                                                                                     
[00:45] Created group of size 2                                                                                                     
[00:46] Created group of size 2                                                                                                     
[00:48] Created group of size 2                                                                                                     
[00:49] Created group of size 3                                                                                                     
[00:50] Main Group of size 3 index at 16 boarded (seats left 9)                                                                     
[00:50] Main Group of size 3 index at 17 boarded (seats left 6)                                                                     
[00:50] Main Group of size 3 index at 18 boarded (seats left 3)                                                                     
[00:50] Main Group of size 2 index at 19 boarded (seats left 1)                                                                     
[00:51] Created group of size 2                                                                                                     
[00:55] Created group of size 2                                                                                                     
[00:57] Created group of size 3                                                                                                     
[00:59] Created group of size 3                                                                                                     
===================================================================
                   SINGLE RIDER LOG                                
===================================================================
| Time   | Action                                                 |
|--------|--------------------------------------------------------|
[00:00] Single rider added                                                                                                          
[00:02] Single rider added                                                                                                          
[00:04] Single rider added                                                                                                          
[00:06] Single rider added                                                                                                          
[00:08] Single rider added                                                                                                          
[00:10] VIP Row: Single rider boarded                                                                                               
[00:10] Single rider added                                                                                                          
[00:12] Single rider added                                                                                                          
[00:14] Single rider added                                                                                                          
[00:16] Single rider added                                                                                                          
[00:18] Single rider added                                                                                                          
[00:20] Main Row: Single rider boarded                                                                                              
[00:20] Main Row: Single rider boarded                                                                                              
[00:20] Main Row: Single rider boarded                                                                                              
[00:20] Main Row: Single rider boarded                                                                                              
[00:20] Main Row: Single rider boarded                                                                                              
[00:20] Single rider added                                                                                                          
[00:22] Single rider added                                                                                                          
[00:24] Single rider added                                                                                                          
[00:26] Single rider added                                                                                                          
[00:28] Single rider added                                                                                                          
[00:30] VIP Row: Single rider boarded                                                                                               
[00:30] VIP Row: Single rider boarded                                                                                               
[00:30] Main Row: Single rider boarded                                                                                              
[00:30] Main Row: Single rider boarded                                                                                              
[00:30] Single rider added                                                                                                          
[00:32] Single rider added                                                                                                          
[00:34] Single rider added                                                                                                          
[00:36] Single rider added                                                                                                          
[00:38] Single rider added                                                                                                          
[00:40] Single rider added                                                                                                          
[00:42] Single rider added                                                                                                          
[00:44] Single rider added                                                                                                          
[00:46] Single rider added                                                                                                          
[00:48] Single rider added                                                                                                          
[00:50] VIP Row: Single rider boarded                                                                                               
[00:50] Main Row: Single rider boarded                                                                                              
[00:50] Single rider added                                                                                                          
[00:52] Single rider added                                                                                                          
[00:54] Single rider added                                                                                                          
[00:56] Single rider added                                                                                                          
[00:58] Single rider added                                                                                                          

=====================================================================================
                                  CART DEPARTURES LOG
=====================================================================================
Departure  1: VIP Row: [2] [3] [1]
Departure  2: Rows 2+3: [2] [3] [3] [2] [2]
Departure  3: VIP Row: [3] [3]
Departure  4: Rows 2+3: [2] [3] [2] [1] [1] [1] [1] [1]
Departure  5: VIP Row: [2] [2] [1] [1]
Departure  6: Rows 2+3: [3] [2] [3] [2] [1] [1]
Departure  7: VIP Row: [3] [3]
Departure  8: Rows 2+3: [3] [3] [3] [3]
Departure  9: VIP Row: [2] [3] [1]
Departure 10: Rows 2+3: [3] [3] [3] [2] [1]

Log complete. 51 group events, 42 single rider events, 10 cart departures.

```

-> Passed

#### Feature 3

> Implement the system also for groups of 4 and 5, thus giving each sort of group (2,3,4, or 5) a chance of around 25%. Of course all the possible ways of combining groups and single riders will increase a lot!
>
> Maintain ``group_create()`` function
>
> We just need to change this in group_create() for both VIP and normal group.

```c
int r = rand() % 4;      // Randomly choose a row preference (0 for front, 1-3 for rear rows)
int vip_group_size = (r == 0) ? 2
                     : (r == 1) ? 3
                     : (r == 2) ? 4
                                : 5; // Random group size between 2 and 5
```

```c
void *group_create(void *arg)
{
    while (1)
    {
        int r = rand() % 4;      // Randomly choose a row preference (0 for front, 1-3 for rear rows)
        int is_vip = rand() % 2; // Randomly decide if the group is VIP (50% chance)
        if (is_vip)
        {
            pthread_mutex_lock(&group_queue_lock); // Lock the group queue
            if ((vip_rear + 1) % MAX_QUEUE != vip_front)
            {
                int vip_group_size = (r == 0)   ? 2
                                     : (r == 1) ? 3
                                     : (r == 2) ? 4
                                                : 5; // Random group size between 2 and 5
                // Log the group size if space is available
                if (vip_group_log_count < MAX_LOG_ENTRIES)
                    // Log the group creation with timestamp
                    snprintf(vip_group_log[vip_group_log_count++], MAX_LOG_LENGTH, "[%s] Created group of size %d", timestamp(), vip_group_size);
                printf(" -> VIP Creating group of size %d\n", vip_group_size);
                vip_group_list[vip_rear] = vip_group_size; // Add group size to the queue
                vip_rear = (vip_rear + 1) % MAX_QUEUE;     // Update rear index
                printf("VIP     GROUP - Group added to queue. Current size: %d\n", (vip_rear - vip_front + MAX_QUEUE) % MAX_QUEUE);
                sem_post(&vip_group_queue); // Signal that a group has been added
            }
            pthread_mutex_unlock(&group_queue_lock); // Unlock the group queue
        }
        else
        {
            pthread_mutex_lock(&group_queue_lock); // Lock the group queue
            if ((rear + 1) % MAX_QUEUE != front)
            {
                int group_size = (r == 0)   ? 2
                                 : (r == 1) ? 3
                                 : (r == 2) ? 4
                                            : 5; // Random group size between 2 and 5
                // Log the group size if space is available
                if (group_log_count < MAX_LOG_ENTRIES)
                    // Log the group creation with timestamp
                    snprintf(group_log[group_log_count++], MAX_LOG_LENGTH, "[%s] Created group of size %d", timestamp(), group_size);
                printf(" -> Creating group of size %d\n", group_size);
                group_list[rear] = group_size; // Add group size to the queue
                rear = (rear + 1) % MAX_QUEUE; // Update rear index
                printf("GROUP - Group added to queue. Current size: %d\n", (rear - front + MAX_QUEUE) % MAX_QUEUE);
                sem_post(&group_queue); // Signal that a group has been added
            }
            pthread_mutex_unlock(&group_queue_lock); // Unlock the group queue
        }
        sleep(GROUP_RIDER_INTERVAL); // Wait before creating the next group
    }
}
```

> **Testing** (sample file log: `/log/f123_queue_log.txt`)

```txt
===================================================================
                     VIP GROUP QUEUE LOG                           
===================================================================
| Time   | Action                                                 |
|--------|--------------------------------------------------------|
[00:01] Created group of size 3                                                                                                     
[00:02] Created group of size 3                                                                                                     
[00:04] Created group of size 3                                                                                                     
[00:05] Created group of size 4                                                                                                     
[00:06] Created group of size 4                                                                                                     
[00:10] VIP Group of size 3 index at 0 boarded (seats left 3)                                                                       
[00:10] VIP Group of size 3 index at 1 boarded (seats left 0)                                                                       
[00:11] Created group of size 5                                                                                                     
[00:13] Created group of size 4                                                                                                     
[00:14] Created group of size 5                                                                                                     
[00:17] Created group of size 3                                                                                                     
[00:20] VIP Group of size 3 index at 2 boarded (seats left 3)                                                                       
[00:20] Created group of size 3                                                                                                     
[00:21] Created group of size 3                                                                                                     
[00:22] Created group of size 2                                                                                                     
[00:27] Created group of size 2                                                                                                     
[00:29] Created group of size 2                                                                                                     
[00:30] VIP Group of size 4 index at 3 boarded (seats left 2)                                                                       
[00:30] Created group of size 3                                                                                                     
[00:31] Created group of size 2                                                                                                     
[00:32] Created group of size 2                                                                                                     
[00:33] Created group of size 4                                                                                                     
[00:34] Created group of size 3                                                                                                     
[00:35] Created group of size 2                                                                                                     
[00:36] Created group of size 4                                                                                                     
[00:37] Created group of size 4                                                                                                     
[00:40] VIP Group of size 4 index at 4 boarded (seats left 2)                                                                       
[00:43] Created group of size 5                                                                                                     
[00:44] Created group of size 4                                                                                                     
[00:49] Created group of size 4                                                                                                     
[00:50] VIP Group of size 5 index at 5 boarded (seats left 1)                                                                       
[00:52] Created group of size 5                                                                                                     
[00:57] Created group of size 4                                                                                                     
[00:58] Created group of size 3                                                                                                     
[00:59] Created group of size 2                                                                                                     
[01:00] VIP Group of size 4 index at 6 boarded (seats left 2)                                                                       
[01:00] Created group of size 2                                                                                                     
[01:01] Created group of size 5                                                                                                     
[01:02] Created group of size 3                                                                                                     
[01:03] Created group of size 3                                                                                                     
[01:04] Created group of size 3                                                                                                     
[01:06] Created group of size 3                                                                                                     
[01:07] Created group of size 4                                                                                                     
[01:08] Created group of size 4                                                                                                     
[01:10] VIP Group of size 5 index at 7 boarded (seats left 1)                                                                       
[01:10] Created group of size 2                                                                                                     
[01:11] Created group of size 2                                                                                                     
[01:12] Created group of size 5                                                                                                     
[01:14] Created group of size 2                                                                                                     
[01:15] Created group of size 2                                                                                                     
[01:16] Created group of size 2                                                                                                     
[01:17] Created group of size 4                                                                                                     
[01:18] Created group of size 4                                                                                                     
[01:19] Created group of size 3                                                                                                     
[01:20] VIP Group of size 3 index at 8 boarded (seats left 3)                                                                       
[01:20] VIP Group of size 3 index at 9 boarded (seats left 0)                                                                       
[01:27] Created group of size 5                                                                                                     
[01:28] Created group of size 5                                                                                                     
[01:30] VIP Group of size 3 index at 10 boarded (seats left 3)                                                                      
[01:30] VIP Group of size 2 index at 11 boarded (seats left 1)                                                                      
[01:30] Created group of size 2                                                                                                     
===================================================================
                         GROUP QUEUE LOG                           
===================================================================
| Time   | Action                                                 |
|--------|--------------------------------------------------------|
[00:00] Created group of size 5                                                                                                     
[00:03] Created group of size 4                                                                                                     
[00:07] Created group of size 5                                                                                                     
[00:08] Created group of size 2                                                                                                     
[00:09] Created group of size 2                                                                                                     
[00:10] Main Group of size 5 index at 0 boarded (seats left 7)                                                                      
[00:10] Main Group of size 4 index at 1 boarded (seats left 3)                                                                      
[00:10] Created group of size 5                                                                                                     
[00:12] Created group of size 4                                                                                                     
[00:15] Created group of size 3                                                                                                     
[00:16] Created group of size 4                                                                                                     
[00:18] Created group of size 3                                                                                                     
[00:19] Created group of size 5                                                                                                     
[00:20] Main Group of size 5 index at 2 boarded (seats left 7)                                                                      
[00:20] Main Group of size 2 index at 3 boarded (seats left 5)                                                                      
[00:20] Main Group of size 2 index at 4 boarded (seats left 3)                                                                      
[00:23] Created group of size 4                                                                                                     
[00:24] Created group of size 5                                                                                                     
[00:25] Created group of size 3                                                                                                     
[00:26] Created group of size 5                                                                                                     
[00:28] Created group of size 4                                                                                                     
[00:30] Main Group of size 5 index at 5 boarded (seats left 7)                                                                      
[00:30] Main Group of size 4 index at 6 boarded (seats left 3)                                                                      
[00:30] Main Group of size 3 index at 7 boarded (seats left 0)                                                                      
[00:38] Created group of size 4                                                                                                     
[00:39] Created group of size 5                                                                                                     
[00:40] Main Group of size 4 index at 8 boarded (seats left 8)                                                                      
[00:40] Main Group of size 3 index at 9 boarded (seats left 5)                                                                      
[00:40] Main Group of size 5 index at 10 boarded (seats left 0)                                                                     
[00:40] Created group of size 5                                                                                                     
[00:41] Created group of size 2                                                                                                     
[00:42] Created group of size 2                                                                                                     
[00:45] Created group of size 2                                                                                                     
[00:46] Created group of size 2                                                                                                     
[00:47] Created group of size 5                                                                                                     
[00:48] Created group of size 4                                                                                                     
[00:50] Main Group of size 4 index at 11 boarded (seats left 8)                                                                     
[00:50] Main Group of size 5 index at 12 boarded (seats left 3)                                                                     
[00:50] Main Group of size 3 index at 13 boarded (seats left 0)                                                                     
[00:50] Created group of size 5                                                                                                     
[00:51] Created group of size 4                                                                                                     
[00:53] Created group of size 3                                                                                                     
[00:54] Created group of size 3                                                                                                     
[00:55] Created group of size 2                                                                                                     
[00:56] Created group of size 3                                                                                                     
[01:00] Main Group of size 5 index at 14 boarded (seats left 7)                                                                     
[01:00] Main Group of size 4 index at 15 boarded (seats left 3)                                                                     
[01:05] Created group of size 5                                                                                                     
[01:09] Created group of size 5                                                                                                     
[01:10] Main Group of size 4 index at 16 boarded (seats left 8)                                                                     
[01:10] Main Group of size 5 index at 17 boarded (seats left 3)                                                                     
[01:13] Created group of size 4                                                                                                     
[01:20] Main Group of size 5 index at 18 boarded (seats left 7)                                                                     
[01:20] Main Group of size 2 index at 19 boarded (seats left 5)                                                                     
[01:20] Main Group of size 2 index at 20 boarded (seats left 3)                                                                     
[01:20] Main Group of size 2 index at 21 boarded (seats left 1)                                                                     
[01:20] Created group of size 5                                                                                                     
[01:21] Created group of size 2                                                                                                     
[01:22] Created group of size 3                                                                                                     
[01:23] Created group of size 3                                                                                                     
[01:24] Created group of size 4                                                                                                     
[01:25] Created group of size 2                                                                                                     
[01:26] Created group of size 5                                                                                                     
[01:29] Created group of size 5                                                                                                     
[01:30] Main Group of size 2 index at 22 boarded (seats left 10)                                                                    
[01:30] Main Group of size 5 index at 23 boarded (seats left 5)                                                                     
[01:30] Main Group of size 4 index at 24 boarded (seats left 1)                                                                     
[01:31] Created group of size 3                                                                                                     
===================================================================
                   SINGLE RIDER LOG                                
===================================================================
| Time   | Action                                                 |
|--------|--------------------------------------------------------|
[00:00] Single rider added                                                                                                          
[00:02] Single rider added                                                                                                          
[00:04] Single rider added                                                                                                          
[00:06] Single rider added                                                                                                          
[00:08] Single rider added                                                                                                          
[00:10] Main Row: Single rider boarded                                                                                              
[00:10] Main Row: Single rider boarded                                                                                              
[00:10] Main Row: Single rider boarded                                                                                              
[00:10] Single rider added                                                                                                          
[00:12] Single rider added                                                                                                          
[00:14] Single rider added                                                                                                          
[00:16] Single rider added                                                                                                          
[00:18] Single rider added                                                                                                          
[00:20] VIP Row: Single rider boarded                                                                                               
[00:20] VIP Row: Single rider boarded                                                                                               
[00:20] VIP Row: Single rider boarded                                                                                               
[00:20] Main Row: Single rider boarded                                                                                              
[00:20] Main Row: Single rider boarded                                                                                              
[00:20] Main Row: Single rider boarded                                                                                              
[00:20] Single rider added                                                                                                          
[00:22] Single rider added                                                                                                          
[00:24] Single rider added                                                                                                          
[00:26] Single rider added                                                                                                          
[00:28] Single rider added                                                                                                          
[00:30] VIP Row: Single rider boarded                                                                                               
[00:30] VIP Row: Single rider boarded                                                                                               
[00:30] Single rider added                                                                                                          
[00:32] Single rider added                                                                                                          
[00:34] Single rider added                                                                                                          
[00:36] Single rider added                                                                                                          
[00:38] Single rider added                                                                                                          
[00:40] VIP Row: Single rider boarded                                                                                               
[00:40] VIP Row: Single rider boarded                                                                                               
[00:40] Single rider added                                                                                                          
[00:42] Single rider added                                                                                                          
[00:44] Single rider added                                                                                                          
[00:46] Single rider added                                                                                                          
[00:48] Single rider added                                                                                                          
[00:50] VIP Row: Single rider boarded                                                                                               
[00:50] Single rider added                                                                                                          
[00:52] Single rider added                                                                                                          
[00:54] Single rider added                                                                                                          
[00:56] Single rider added                                                                                                          
[00:58] Single rider added                                                                                                          
[01:00] VIP Row: Single rider boarded                                                                                               
[01:00] VIP Row: Single rider boarded                                                                                               
[01:00] Main Row: Single rider boarded                                                                                              
[01:00] Main Row: Single rider boarded                                                                                              
[01:00] Main Row: Single rider boarded                                                                                              
[01:00] Single rider added                                                                                                          
[01:02] Single rider added                                                                                                          
[01:04] Single rider added                                                                                                          
[01:06] Single rider added                                                                                                          
[01:08] Single rider added                                                                                                          
[01:10] VIP Row: Single rider boarded                                                                                               
[01:10] Main Row: Single rider boarded                                                                                              
[01:10] Main Row: Single rider boarded                                                                                              
[01:10] Main Row: Single rider boarded                                                                                              
[01:10] Single rider added                                                                                                          
[01:12] Single rider added                                                                                                          
[01:14] Single rider added                                                                                                          
[01:16] Single rider added                                                                                                          
[01:18] Single rider added                                                                                                          
[01:20] Main Row: Single rider boarded                                                                                              
[01:20] Single rider added                                                                                                          
[01:22] Single rider added                                                                                                          
[01:24] Single rider added                                                                                                          
[01:26] Single rider added                                                                                                          
[01:28] Single rider added                                                                                                          
[01:30] VIP Row: Single rider boarded                                                                                               
[01:30] Main Row: Single rider boarded                                                                                              
[01:30] Single rider added                                                                                                          

=====================================================================================
                                  CART DEPARTURES LOG
=====================================================================================
Departure  1: VIP Row: [3] [3]
Departure  2: Rows 2+3: [5] [4] [1] [1] [1]
Departure  3: VIP Row: [3] [1] [1] [1]
Departure  4: Rows 2+3: [5] [2] [2] [1] [1] [1]
Departure  5: VIP Row: [4] [1] [1]
Departure  6: Rows 2+3: [5] [4] [3]
Departure  7: VIP Row: [4] [1] [1]
Departure  8: Rows 2+3: [4] [3] [5]
Departure  9: VIP Row: [5] [1]
Departure 10: Rows 2+3: [4] [5] [3]
Departure 11: VIP Row: [4] [1] [1]
Departure 12: Rows 2+3: [5] [4] [1] [1] [1]
Departure 13: VIP Row: [5] [1]
Departure 14: Rows 2+3: [4] [5] [1] [1] [1]
Departure 15: VIP Row: [3] [3]
Departure 16: Rows 2+3: [5] [2] [2] [2] [1]
Departure 17: VIP Row: [3] [2] [1]
Departure 18: Rows 2+3: [2] [5] [4] [1]

Log complete. 68 group events, 72 single rider events, 18 cart departures.

```

-> Passed
