#ifndef SEVEN_SEGMENT_H
#define SEVEN_SEGMENT_H

#include <linux/fs.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/gpio/consumer.h>

#define DEVICE_NAME "seven_segment"
#define CLASS_NAME "seven_segment_class"
#define BUFFER_SIZE 128
#define SEG_OFFSET 512

extern dev_t device_num;
extern int major;
extern struct class *sevenseg_class;
extern struct device *sevenseg_device;
extern struct gpio_desc *segments[8];

/// @brief Write function for the seven-segment display character device.
/// This function is called when a write operation is performed on the device.
/// @param file Pointer to the file structure representing the open file.
/// @param buf Pointer to the user buffer containing data to write. 
/// @param count Length of the data to write.
/// @param pos Current offset in the file.
/// @return Returns the number of bytes written to the device, or a negative error code on failure.
/// @note The function expects a single character representing a digit (0-9).
ssize_t sevenseg_write(struct file *file, const char __user *buf, size_t count, loff_t *pos);
void show_digit(int num);

#endif // SEVEN_SEGMENT_H
