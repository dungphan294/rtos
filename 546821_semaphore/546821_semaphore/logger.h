#ifndef LOGGER_H
#define LOGGER_H

#include "config.h"

extern FILE *log_file;                                      // File pointer for logging
extern char group_log[MAX_LOG_ENTRIES][MAX_LOG_LENGTH];     // Array to hold group sizes for logging
extern int group_log_count;                                 // Index for the next log entry
extern char vip_group_log[MAX_LOG_ENTRIES][MAX_LOG_LENGTH]; // Array to hold vip group sizes for logging
extern int vip_group_log_count;                             // Index for the next log entry
extern char single_log[MAX_LOG_ENTRIES][MAX_LOG_LENGTH];    // Array to hold single rider counts for logging
extern int single_log_count;                                // Index for the next log entry
extern char cart_log[MAX_LOG_ENTRIES][MAX_LOG_LENGTH];      // Array to hold cart departure logs
extern int cart_log_count;                                  // Index for the next cart log entry

char *timestamp();
void handle_sigint(int sig);

#endif // LOGGER_H