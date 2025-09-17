// simple_driver.c
#include "simple_driver.h"
#include <linux/uaccess.h>
#include <linux/kernel.h> // For printk()

char device_buffer[DEVICE_BUFFER_SIZE];  // Global buffer
size_t device_buffer_size = 0;           // Tracks amount of valid data


ssize_t device_file_write(struct file *file_ptr, const char __user *user_buffer, size_t count, loff_t *pos)
{
    size_t to_write = count;

    if (to_write > DEVICE_BUFFER_SIZE)
        to_write = DEVICE_BUFFER_SIZE;

    memset(device_buffer, 0, DEVICE_BUFFER_SIZE);  // clear buffer
    *pos = 0;

    if (copy_from_user(device_buffer, user_buffer, to_write)) {
        printk(KERN_WARNING "copy_from_user failed\n");
        return -EFAULT;
    }

    device_buffer_size = to_write;
    *pos = 0;  

    printk(KERN_INFO "Wrote %zu bytes\n", to_write);
    printk(KERN_INFO "Buffer preview: %.50s\n", device_buffer);
    return to_write;
}



ssize_t device_file_read(struct file *file_ptr, char __user *user_buffer, size_t count, loff_t *pos)
{
    size_t to_read;

    printk(KERN_INFO "device_file_read2() called with count=%zu, pos=%lld\n", count, *pos);
    printk(KERN_INFO "device_buffer_size = %zu\n", device_buffer_size);

    if (*pos >= device_buffer_size) {
        printk(KERN_INFO "Read offset beyond data: %lld (nothing to read)\n", *pos);
        return 0;
    }

    to_read = count;
    if (*pos + to_read > device_buffer_size)
        to_read = device_buffer_size - *pos;

    // Debug the portion of buffer that will be read
    printk(KERN_INFO "Reading %zu bytes from buffer at pos=%lld: %.20s\n",
           to_read, *pos, device_buffer + *pos);

    if (copy_to_user(user_buffer, device_buffer + *pos, to_read)) {
        printk(KERN_WARNING "copy_to_user failed\n");
        return -EFAULT;
    }

    *pos += to_read;

    printk(KERN_INFO "Read %zu bytes from offset %lld\n", to_read, *pos);
    return to_read;
}
