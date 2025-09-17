#include "seven_segment.h"

#define SEG_OFFSET 512
#define BUFFER_SIZE 128

static struct class *sevenseg_class; // Class for the 7-segment device
dev_t device_num;                    // Device number
struct device *sevenseg_device;             // Device structure
struct cdev sevenseg_cdev;                  // Character device structure
struct gpio_desc *segments[8];              // Array to hold GPIO descriptors for each segment

// Segment GPIO pins (can be updated to match your wiring)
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
    {0, 0, 0, 1, 1, 0, 0, 0}, // 9
};

void show_digit(int num)
{
    if (num < 0 || num > 9)
        return;
    printk(KERN_INFO "Displaying digit: %d\n", num);
    for (int i = 0; i < 8; i++)
    {
        if (!segments[i])
        {
            printk(KERN_ERR "Segment GPIO %d not initialized\n", i);
            return;
        }
        gpiod_set_value(segments[i], digits[num][i]);
    }
}

ssize_t dev_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    char kbuf[BUFFER_SIZE] = {0}; // Kernel buffer to hold the data from user space
    if (count >= BUFFER_SIZE)
    {
        printk(KERN_ERR "Input too large, max %d bytes\n", BUFFER_SIZE - 1);
        return -EINVAL; // Ensure we don't overflow the buffer. -EINVAL - Invalid argument
    }

    if (copy_from_user(kbuf, buf, count))
    {
        printk(KERN_ERR "Failed to copy data from user space\n");
        return -EFAULT; // Copy data from user space. -EFAULT - Bad address
    }
    int digit = kbuf[0] - '0'; // Convert character to integer
    show_digit(digit);
    return count;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .write = dev_write,
};

static int __init sevenseg_init(void)
{
    int ret; // Return value for error checking

    ret = alloc_chrdev_region(&device_num, 0, 1, "seven_segment");
    if (ret)
    {
        printk(KERN_ALERT "Failed to register character device\n");
        return ret;
    }

    cdev_init(&sevenseg_cdev, &fops);
    cdev_add(&sevenseg_cdev, device_num, 1);

    sevenseg_class = class_create("seven_segment_class");
    if (IS_ERR(sevenseg_class))
        goto fail_class;

    sevenseg_device = device_create(sevenseg_class, NULL, device_num, NULL, "seven_segment");
    if (IS_ERR(sevenseg_device))
        goto fail_device;

    for (int i = 0; i < 8; i++)
    {
        segments[i] = gpio_to_desc(pins[i] + SEG_OFFSET);
        if (!segments[i] || gpiod_direction_output(segments[i], 0))
        {
            printk(KERN_ERR "Failed to setup segment GPIO %d\n", i);
            return -ENODEV;
        }
    }

    printk(KERN_INFO "7-segment driver loaded. Write a digit (0-9) to /dev/seven_segment\n");
    return 0;

fail_device:
    class_destroy(sevenseg_class); // Clean up class if device creation failed
fail_class:
    unregister_chrdev_region(device_num, 1); // Unregister the character device region
    return -1;
}

static void __exit sevenseg_exit(void)
{
    device_destroy(sevenseg_class, device_num); // Destroy the device
    class_destroy(sevenseg_class);              // Destroy the class
    cdev_del(&sevenseg_cdev);                   // Delete the character device
    unregister_chrdev_region(device_num, 1);    // Unregister the character device region
    printk(KERN_INFO "7-segment driver unloaded\n");
}

module_init(sevenseg_init);
module_exit(sevenseg_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ted (DungPV)");
MODULE_DESCRIPTION("7-segment GPIO driver using descriptor API");
