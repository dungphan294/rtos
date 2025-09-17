#ifndef BUZZER_H
#define BUZZER_H

#include <linux/fs.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/gpio/consumer.h>

#define DEVICE_NAME "buzzer"
#define CLASS_NAME "buzzer_class"
#define BUZZER_GPIO 25
#define GPIO_OFFSET 512

extern dev_t buzzer_dev_num;
extern int major;
extern struct class *buzzer_class;
extern struct device *buzzer_device;
extern struct gpio_desc *buzzer_gpio;

/// @brief Generate a tone at the given frequency for a given duration.
/// This function uses the GPIO to toggle the buzzer on and off to create a sound.
/// @param freq_hz Frequency of the tone in Hertz.
/// @param duration_ms Duration for which the tone should be played in milliseconds.
/// @note The function calculates the period of the tone and toggles the GPIO pin accordingly.
/// It uses udelay to create precise timing for the buzzer.
/// If the frequency is less than or equal to zero, the function does nothing.
void play_tone(int freq_hz, int duration_ms);

/// @brief Play a scale of musical notes using the buzzer.
/// This function plays a sequence of notes from C6 to C7 and back down to C6.
/// Each note is played for a specified duration, and there is a short pause between notes.
/// The scale consists of the notes C, D, E, F, G, A, B, and C in both ascending and descending order.
/// @note The function uses the play_tone function to generate each note.
/// The duration for each note is set to 200 milliseconds, and a 100 milliseconds pause is added between notes.
/// The scale is defined as an array of note structures, each containing a frequency and duration.
/// The notes are played in a loop, allowing the buzzer to sound the complete scale.
void play_scale(void);

/// @brief Write function for the buzzer character device.
/// This function is called when a write operation is performed on the buzzer device.
/// It interprets the input from the user to control the buzzer.
/// The input can be '1' to turn the buzzer on, '0' to turn it off, or 's' to play a scale.
/// @param file Pointer to the file structure representing the open file.
/// @param buf Pointer to the user buffer containing data to write.
/// @param len Length of the data to write.
/// @param offset Current offset in the file.
/// @return Returns the number of bytes written to the device, or a negative error code on failure.
/// @note The function checks the input value and performs the corresponding action:
/// - If the input is '1', it turns the buzzer on.
/// - If the input is '0', it turns the buzzer off.
/// - If the input is 's', it plays a scale.
/// - If the input is invalid, it returns an error code.
ssize_t buzzer_write(struct file *file, const char __user *buf, size_t len, loff_t *offset);

#endif // BUZZER_H
