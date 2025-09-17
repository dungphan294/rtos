#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/gpio/consumer.h>

#define SEG_OFFSET 512
#define BUFFER_SIZE 128

extern struct device *sevenseg_device;
extern struct cdev sevenseg_cdev;

extern struct gpio_desc *segments[8];

// Segment GPIO pins (can be updated to match your wiring)
extern int pins[8];


void show_digit(int num);

ssize_t dev_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos);