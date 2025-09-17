#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/gpio/consumer.h>
#include <linux/device.h>
#include <linux/delay.h>
#include "notes.h" // Make sure this defines NOTE_C3, etc. as frequencies

#define BUZZER_GPIO 25
#define GPIO_OFFSET 512
#define DEVICE_NAME "buzzer"
#define CLASS_NAME "buzzer_class"

extern struct device *buzzer_device;
extern struct gpio_desc *buzzer_gpio;
extern int major;

// Generate a tone at the given frequency for a given duration
void play_tone(int freq_hz, int duration_ms);

// C D E F G A B C ↑ ↓ B A G F E D C
void play_scale(void);

static ssize_t buzzer_write(struct file *file, const char __user *buf, size_t len, loff_t *offset);

