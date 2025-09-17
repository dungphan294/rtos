#include "config.h"
#include "logger.h"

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

int max_vip_group = (VIP_CART_CAPACITY / 2) - 1;
int max_group = (CART_CAPACITY / 2) - 1;
int carts_without_singles = 0;

time_t program_start;
// Function to create groups of riders
// This function runs in a separate thread and creates groups of riders at regular intervals.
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
                    snprintf(vip_group_log[vip_group_log_count++], MAX_LOG_LENGTH, "[%s] VIP Created group of size %d", timestamp(), vip_group_size);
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
