#ifndef SIMPLE_DRIVER_H
#define SIMPLE_DRIVER_H

#include <linux/fs.h>

#define DEVICE_BUFFER_SIZE 1024

extern char device_buffer[];
extern size_t device_buffer_size;

ssize_t device_file_read(struct file *file_ptr, char __user *user_buffer, size_t count, loff_t *pos);
ssize_t device_file_write(struct file *file_ptr, const char __user *user_buffer, size_t count, loff_t *pos);

#endif // SIMPLE_DRIVER_H
