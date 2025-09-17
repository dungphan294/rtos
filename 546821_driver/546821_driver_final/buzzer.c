#include "buzzer.h"

static struct class *buzzer_class;
struct device *buzzer_device;
struct gpio_desc *buzzer_gpio;
int major;
struct note
{
    int frequency_hz;
    int duration_ms;
};

// Generate a tone at the given frequency for a given duration
void play_tone(int freq_hz, int duration_ms)
{
    if (freq_hz <= 0)
        return;

    int period_us = 1000000 / freq_hz;
    int half_period = period_us / 2;
    int cycles = (duration_ms * 1000) / period_us;

    for (int i = 0; i < cycles; ++i)
    {
        gpiod_set_value(buzzer_gpio, 1);
        udelay(half_period);
        gpiod_set_value(buzzer_gpio, 0);
        udelay(half_period);
    }
}

// C D E F G A B C ↑ ↓ B A G F E D C
void play_scale(void)
{
    struct note scale[] = {
        {NOTE_C6, 200}, {NOTE_D6, 200}, {NOTE_E6, 200}, {NOTE_F6, 200}, {NOTE_G6, 200}, {NOTE_A6, 200}, {NOTE_B6, 200}, {NOTE_C7, 200}, {NOTE_B6, 200}, {NOTE_A6, 200}, {NOTE_G6, 200}, {NOTE_F6, 200}, {NOTE_E6, 200}, {NOTE_D6, 200}, {NOTE_C6, 200}};

    for (int i = 0; i < ARRAY_SIZE(scale); ++i)
    {
        play_tone(scale[i].frequency_hz, scale[i].duration_ms);
        msleep(100); // short pause between notes
    }
}

static ssize_t buzzer_write(struct file *file, const char __user *buf, size_t len, loff_t *offset)
{
    char value;

    if (len < 1 || copy_from_user(&value, buf, 1))
        return -EFAULT;

    switch (value)
    {
    case '1':
        gpiod_set_value(buzzer_gpio, 1);
        printk(KERN_INFO "buzzer: ON\n");
        break;
    case '0':
        gpiod_set_value(buzzer_gpio, 0);
        printk(KERN_INFO "buzzer: OFF\n");
        break;
    case 's':
        play_scale();
        printk(KERN_INFO "buzzer: Played scale\n");
        break;
    default:
        pr_warn("buzzer: Invalid value '%c'\n", value);
        return -EINVAL;
    }

    return len;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .write = buzzer_write,
};

static int __init buzzer_init(void)
{
    major = register_chrdev(0, DEVICE_NAME, &fops);
    if (major < 0)
    {
        printk(KERN_ERR "buzzer: Failed to register character device\n");
        return major;
    }

    buzzer_class = class_create(CLASS_NAME);
    if (IS_ERR(buzzer_class))
    {
        unregister_chrdev(major, DEVICE_NAME);
        printk(KERN_ERR "buzzer: Failed to create device class\n");
        return PTR_ERR(buzzer_class);
    }

    buzzer_device = device_create(buzzer_class, NULL, MKDEV(major, 0), NULL, DEVICE_NAME);
    if (IS_ERR(buzzer_device))
    {
        class_destroy(buzzer_class);
        unregister_chrdev(major, DEVICE_NAME);
        printk(KERN_ERR "buzzer: Failed to create device\n");
        return PTR_ERR(buzzer_device);
    }

    buzzer_gpio = gpio_to_desc(BUZZER_GPIO + GPIO_OFFSET);
    if (!buzzer_gpio)
    {
        device_destroy(buzzer_class, MKDEV(major, 0));
        class_destroy(buzzer_class);
        unregister_chrdev(major, DEVICE_NAME);
        printk(KERN_ERR "buzzer: Failed to get GPIO descriptor\n");
        return -ENODEV;
    }

    if (gpiod_direction_output(buzzer_gpio, 0) < 0)
    {
        device_destroy(buzzer_class, MKDEV(major, 0));
        class_destroy(buzzer_class);
        unregister_chrdev(major, DEVICE_NAME);
        printk(KERN_ERR "buzzer: Failed to set GPIO direction\n");
        return -EIO;
    }

    printk(KERN_INFO "buzzer: Module loaded successfully. Major: %d\n", major);
    return 0;
}

static void __exit buzzer_exit(void)
{
    gpiod_set_value(buzzer_gpio, 0);
    device_destroy(buzzer_class, MKDEV(major, 0));
    class_destroy(buzzer_class);
    unregister_chrdev(major, DEVICE_NAME);
    printk(KERN_INFO "buzzer: Module unloaded\n");
}

module_init(buzzer_init);
module_exit(buzzer_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ted");
MODULE_DESCRIPTION("GPIO buzzer driver with tone generation (software PWM)");
