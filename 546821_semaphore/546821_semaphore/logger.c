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