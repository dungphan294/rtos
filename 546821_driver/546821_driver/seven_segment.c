#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/gpio/consumer.h>
#include "seven_segment.h"

dev_t device_num;
int major;
struct class *sevenseg_class;
struct device *sevenseg_device;
static struct cdev sevenseg_cdev;
struct gpio_desc *segments[8];

int pins[8] = {0, 1, 2, 3, 5, 6, 7, 8}; // a, b, c, d, e, f, g, dp

const int digits[10][8] = {
    {0, 0, 0, 0, 0, 0, 1, 1}, // 0
    {1, 0, 0, 1, 1, 1, 1, 0}, // 1
    {0, 0, 1, 0, 0, 1, 0, 1}, // 2
    {0, 0, 0, 0, 1, 1, 0, 0}, // 3
    {1, 0, 0, 1, 1, 0, 0, 1}, // 4
    {0, 1, 0, 0, 1, 0, 0, 0}, // 5
    {0, 1, 0, 0, 0, 0, 0, 1}, // 6
    {0, 0, 0, 1, 1, 1, 1, 0}, // 7
    {0, 0, 0, 0, 0, 0, 0, 1}, // 8
    {0, 0, 0, 1, 1, 0, 0, 0}  // 9
};

void show_digit(int num) {
    if (num < 0 || num > 9) {
        printk(KERN_WARNING "[seven_segment] Invalid digit: %d\n", num);
        return;
    }

    printk(KERN_INFO "[seven_segment] Displaying digit: %d\n", num);
    for (int i = 0; i < 8; i++) {
        if (!segments[i]) {
            printk(KERN_ERR "[seven_segment] GPIO descriptor for segment %d is NULL\n", i);
            return;
        }
        gpiod_set_value(segments[i], digits[num][i]);
    }
}

ssize_t sevenseg_write(struct file *file, const char __user *buf, size_t count, loff_t *pos) {
    char kbuf[BUFFER_SIZE] = {0};

    if (count >= BUFFER_SIZE) {
        printk(KERN_ERR "[seven_segment] Input too large: max %d bytes\n", BUFFER_SIZE - 1);
        return -EINVAL;
    }

    if (copy_from_user(kbuf, buf, count)) {
        printk(KERN_ERR "[seven_segment] Failed to copy from user\n");
        return -EFAULT;
    }

    int digit = kbuf[0] - '0';
    printk(KERN_INFO "[seven_segment] Received input: '%c' -> digit %d\n", kbuf[0], digit);
    show_digit(digit);
    return count;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .write = sevenseg_write,
};

static int __init sevenseg_init(void) {
    int ret;

    ret = alloc_chrdev_region(&device_num, 0, 1, DEVICE_NAME);
    if (ret) {
        printk(KERN_ERR "[seven_segment] Failed to allocate device number\n");
        return ret;
    }

    major = MAJOR(device_num);
    printk(KERN_INFO "[seven_segment] Major number: %d\n", major);

    cdev_init(&sevenseg_cdev, &fops);
    sevenseg_cdev.owner = THIS_MODULE;

    ret = cdev_add(&sevenseg_cdev, device_num, 1);
    if (ret) {
        printk(KERN_ERR "[seven_segment] Failed to add cdev\n");
        goto fail_cdev;
    }

    sevenseg_class = class_create(CLASS_NAME);
    if (IS_ERR(sevenseg_class)) {
        printk(KERN_ERR "[seven_segment] Failed to create class\n");
        ret = PTR_ERR(sevenseg_class);
        goto fail_class;
    }

    sevenseg_device = device_create(sevenseg_class, NULL, device_num, NULL, DEVICE_NAME);
    if (IS_ERR(sevenseg_device)) {
        printk(KERN_ERR "[seven_segment] Failed to create device\n");
        ret = PTR_ERR(sevenseg_device);
        goto fail_device;
    }

    for (int i = 0; i < 8; i++) {
        segments[i] = gpio_to_desc(pins[i] + SEG_OFFSET);
        if (!segments[i] || gpiod_direction_output(segments[i], 0)) {
            printk(KERN_ERR "[seven_segment] Failed to initialize segment GPIO %d\n", i);
            ret = -ENODEV;
            goto fail_gpio;
        }
    }

    printk(KERN_INFO "[seven_segment] Driver loaded. Write digits 0–9 to /dev/seven_segment\n");
    return 0;

fail_gpio:
    device_destroy(sevenseg_class, device_num);
fail_device:
    class_destroy(sevenseg_class);
fail_class:
    cdev_del(&sevenseg_cdev);
fail_cdev:
    unregister_chrdev_region(device_num, 1);
    return ret;
}

static void __exit sevenseg_exit(void) {
    device_destroy(sevenseg_class, device_num);
    class_destroy(sevenseg_class);
    cdev_del(&sevenseg_cdev);
    unregister_chrdev_region(device_num, 1);
    printk(KERN_INFO "[seven_segment] Driver unloaded\n");
}

module_init(sevenseg_init);
module_exit(sevenseg_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ted");
MODULE_DESCRIPTION("7-segment driver with goto cleanup pattern");
