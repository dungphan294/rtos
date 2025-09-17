#ifndef HELLO_DRIVER_H
#define HELLO_DRIVER_H

#include <linux/fs.h>

#define DEVICE_NAME "hello_dev"
#define CLASS_NAME "hello_class"
#define BUFFER_SIZE 100

extern dev_t dev_num;
extern int major;
extern struct class *hello_class;
extern struct device *hello_device;

/// @brief Read function for the character device.
/// This function is called when a read operation is performed on the device.
/// @param file_ptr Pointer to the file structure representing the open file
/// @param user_buffer Pointer to the user buffer where data will be read
/// @param count Length of the data to read
/// @param pos Current offset in the file
/// @return Returns the number of bytes read from the device, or 0 if the end of file is reached, or a negative error code on failure.
ssize_t hello_read(struct file *file, char __user *user_buf, size_t count, loff_t *pos);

/// @brief Write function for the character device.
/// This function is called when a write operation is performed on the device.
/// @param file_ptr  Pointer to the file structure representing the open file
/// @param user_buffer Pointer to the user buffer containing data to write
/// @param count Length of the data to write
/// @param pos Current offset in the file
/// @return  Returns the number of bytes written to the device, or a negative error code on failure.
ssize_t hello_write(struct file *file, const char __user *user_buf, size_t count, loff_t *pos);

/// @brief Seek function for the character device.
/// This function is called to change the current file offset.
/// @param file Pointer to the file structure representing the open file
/// @param offset Offset to seek to
/// @param whence How to interpret the offset (SEEK_SET, SEEK_CUR, SEEK END)
/// @return Returns the new file offset on success, or a negative error code on failure.
loff_t hello_llseek(struct file *file, loff_t offset, int whence);

#endif // HELLO_DEV_H
