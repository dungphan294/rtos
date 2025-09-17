#ifndef HELLO_DRIVER_H
#define HELLO_DRIVER_H

#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/kdev_t.h>
#include <linux/fs.h>
#include <linux/err.h>
#include <linux/device.h>

#define BUFFER_SIZE 100 // Size of the device buffer

extern dev_t device;     // Device number
extern int major;        // Major number for the device
extern char text[];      // Buffer for the device
extern size_t text_size; // Size of the device buffer

/// @brief Read function for the character device.
/// This function is called when a read operation is performed on the device.
/// @param file_ptr Pointer to the file structure representing the open file
/// @param user_buffer Pointer to the user buffer where data will be read
/// @param count Length of the data to read
/// @param pos Current offset in the file
/// @return Returns the number of bytes read from the device, or 0 if the end of file is reached, or a negative error code on failure.
ssize_t my_read(struct file *file_ptr, char __user *user_buffer, size_t count, loff_t *pos);

/// @brief Write function for the character device.
/// This function is called when a write operation is performed on the device.
/// @param file_ptr  Pointer to the file structure representing the open file
/// @param user_buffer Pointer to the user buffer containing data to write
/// @param count Length of the data to write
/// @param pos Current offset in the file
/// @return  Returns the number of bytes written to the device, or a negative error code on failure.
ssize_t my_write(struct file *file_ptr, const char __user *user_buffer, size_t count, loff_t *pos);

#endif // HELLO_DRIVER_H
