#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/gpio/consumer.h>
#include <linux/delay.h>
#include "buzzer.h"
#include "notes.h"

dev_t buzzer_dev_num;
int major;
struct class *buzzer_class;
struct device *buzzer_device;
struct gpio_desc *buzzer_gpio;
static struct cdev buzzer_cdev;

struct note {
    int frequency_hz;
    int duration_ms;
};

void play_tone(int freq_hz, int duration_ms) {
    if (freq_hz <= 0)
        return;

    int period_us = 1000000 / freq_hz;
    int half_period = period_us / 2;
    int cycles = (duration_ms * 1000) / period_us;

    for (int i = 0; i < cycles; ++i) {
        gpiod_set_value(buzzer_gpio, 1);
        udelay(half_period);
        gpiod_set_value(buzzer_gpio, 0);
        udelay(half_period);
    }
}

void play_scale(void) {
    struct note scale[] = {
        {NOTE_C6, 200}, {NOTE_D6, 200}, {NOTE_E6, 200}, {NOTE_F6, 200},
        {NOTE_G6, 200}, {NOTE_A6, 200}, {NOTE_B6, 200}, {NOTE_C7, 200},
        {NOTE_B6, 200}, {NOTE_A6, 200}, {NOTE_G6, 200}, {NOTE_F6, 200},
        {NOTE_E6, 200}, {NOTE_D6, 200}, {NOTE_C6, 200}
    };

    for (int i = 0; i < ARRAY_SIZE(scale); ++i) {
        play_tone(scale[i].frequency_hz, scale[i].duration_ms);
        msleep(100); // brief pause
    }
}

ssize_t buzzer_write(struct file *file, const char __user *buf, size_t len, loff_t *offset) {
    char value;

    if (len < 1 || copy_from_user(&value, buf, 1)) {
        printk(KERN_WARNING "[buzzer] Failed to copy input from user\n");
        return -EFAULT;
    }

    switch (value) {
    case '1':
        gpiod_set_value(buzzer_gpio, 1);
        printk(KERN_INFO "[buzzer] ON\n");
        break;
    case '0':
        gpiod_set_value(buzzer_gpio, 0);
        printk(KERN_INFO "[buzzer] OFF\n");
        break;
    case 's':
        printk(KERN_INFO "[buzzer] Playing scale...\n");
        play_scale();
        break;
    default:
        printk(KERN_WARNING "[buzzer] Invalid input: '%c'\n", value);
        return -EINVAL;
    }

    return len;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .write = buzzer_write,
};

static int __init buzzer_init(void) {
    int ret;

    ret = alloc_chrdev_region(&buzzer_dev_num, 0, 1, DEVICE_NAME);
    if (ret) {
        printk(KERN_ERR "[buzzer] Failed to allocate device number\n");
        return ret;
    }

    major = MAJOR(buzzer_dev_num);
    printk(KERN_INFO "[buzzer] Registered with major number: %d\n", major);

    cdev_init(&buzzer_cdev, &fops);
    buzzer_cdev.owner = THIS_MODULE;

    ret = cdev_add(&buzzer_cdev, buzzer_dev_num, 1);
    if (ret) {
        printk(KERN_ERR "[buzzer] Failed to add cdev\n");
        goto fail_cdev;
    }

    buzzer_class = class_create(CLASS_NAME);
    if (IS_ERR(buzzer_class)) {
        printk(KERN_ERR "[buzzer] Failed to create class\n");
        ret = PTR_ERR(buzzer_class);
        goto fail_class;
    }

    buzzer_device = device_create(buzzer_class, NULL, buzzer_dev_num, NULL, DEVICE_NAME);
    if (IS_ERR(buzzer_device)) {
        printk(KERN_ERR "[buzzer] Failed to create device\n");
        ret = PTR_ERR(buzzer_device);
        goto fail_device;
    }

    buzzer_gpio = gpio_to_desc(BUZZER_GPIO + GPIO_OFFSET);
    if (!buzzer_gpio || gpiod_direction_output(buzzer_gpio, 0) < 0) {
        printk(KERN_ERR "[buzzer] Failed to configure GPIO descriptor\n");
        ret = -ENODEV;
        goto fail_gpio;
    }

    printk(KERN_INFO "[buzzer] Driver loaded successfully. Use /dev/buzzer\n");
    return 0;

fail_gpio:
    device_destroy(buzzer_class, buzzer_dev_num);
fail_device:
    class_destroy(buzzer_class);
fail_class:
    cdev_del(&buzzer_cdev);
fail_cdev:
    unregister_chrdev_region(buzzer_dev_num, 1);
    return ret;
}

static void __exit buzzer_exit(void) {
    gpiod_set_value(buzzer_gpio, 0); // Turn off buzzer if active
    device_destroy(buzzer_class, buzzer_dev_num);
    class_destroy(buzzer_class);
    cdev_del(&buzzer_cdev);
    unregister_chrdev_region(buzzer_dev_num, 1);
    printk(KERN_INFO "[buzzer] Driver unloaded\n");
}

module_init(buzzer_init);
module_exit(buzzer_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ted");
MODULE_DESCRIPTION("GPIO buzzer driver with tone generation (software PWM)");
