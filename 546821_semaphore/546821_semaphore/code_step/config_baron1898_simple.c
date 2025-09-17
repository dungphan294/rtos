#include "config.h"
#include "logger.h"

// define globals here only once!
sem_t group_queue;
sem_t single_queue;

pthread_mutex_t group_queue_lock;
pthread_mutex_t single_queue_lock;

int group_list[MAX_QUEUE];
int front = 0;
int rear = 0;
int single_riders = 0;
int max_group_size = 3;
int max_group = (CART_CAPACITY / 2) - 1;

time_t program_start;
// Function to create groups of riders
// This function runs in a separate thread and creates groups of riders at regular intervals.
void *group_create(void *arg)
{
    while (1)
    {
        pthread_mutex_lock(&group_queue_lock); // Lock the group queue
        if ((rear + 1) % MAX_QUEUE != front)
        {
            int group_size = rand() % (max_group_size - 1) + 2; // Random group size between 2 and max_group_size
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

// Function to create single riders
// This function runs in a separate thread and creates single riders at regular intervals.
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
            // Log the single rider count if space is available
            snprintf(single_log[single_log_count++], MAX_LOG_LENGTH, "[%s] Single rider queue is full", timestamp());
            continue; // Skip to the next iteration
        }
        else
        {
            single_riders++;         // Increment the count of single riders
            sem_post(&single_queue); // Signal that a single rider has been added
            // Log the single rider count if space is available
            snprintf(single_log[single_log_count++], MAX_LOG_LENGTH, "[%s] Single rider added", timestamp());
        }
        printf("SINGLE - Creating single rider. Total single riders in a queue: %d\n", single_riders);
        pthread_mutex_unlock(&single_queue_lock);
        sleep(SINGLE_RIDER_INTERVAL); // Wait before creating the next single rider
    }
}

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
