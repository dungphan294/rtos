#include <linux/init.h>
#include <linux/module.h>

static int major;       // Major number for the device
#define BUFFER_SIZE 100 // Size of the device buffer
static char text[BUFFER_SIZE];
size_t text_size = 0; // Size of the device buffer

/// @brief Read function for the character device.
/// This function is called when a read operation is performed on the device.
/// It prints a message to the kernel log and returns 0 to indicate the end of file
/// @param filp Pointer to the file structure representing the open file
/// @param user_buf Pointer to the user buffer where data will be read
/// @param len  Length of the data to read
/// @param offset  Current offset in the file
/// @return   Returns 0 to indicate the end of file, or a negative error code on failure.
static ssize_t my_read(struct file *filp, char __user *user_buf, size_t len, loff_t *offset)
{
  int not_copied, delta_len, to_copy = (len + *offset) < sizeof(text) ? len : (sizeof(text) - *offset);
  printk(KERN_INFO "hello_dev - Read operation called, we want to read %ld bytes, but actually only copying %d bytes. The offset is %lld\n", len, to_copy, *offset);

  if (*offset >= sizeof(text))
  {
    return 0; // End of file, nothing to read
  }

  not_copied = copy_to_user(user_buf, &text[*offset], to_copy);
  delta_len = to_copy - not_copied; // Calculate the number of bytes actually copied
  if (not_copied < 0)
  {
    pr_warn("hello_dev - Could only copy %d bytes to user space\n", delta_len);
  }
  *offset += delta_len; // Update the offset to reflect the number of bytes read
  return delta_len;     // Return the number of bytes copied to user space
}

/// @brief Write function for the character device.
/// This function is called when a write operation is performed on the device.
/// @param filp  Pointer to the file structure representing the open file
/// @param user_buf Pointer to the user buffer containing data to write
/// @param len Length of the data to write
/// @param offset  Current offset in the file
/// @return  Returns the number of bytes written to the device, or a negative error code on failure.
static ssize_t my_write(struct file *filp, const char __user *user_buf, size_t len, loff_t *offset)
{
  int not_copied, delta_len, to_copy = ((len + *offset) < sizeof(text)) ? len : (sizeof(text) - *offset);
  printk(KERN_INFO "hello_dev - Write operation called, we want to write %ld bytes, but actually only copying %d bytes. The offset is %lld\n", len, to_copy, *offset);

  if (*offset >= sizeof(text))
  {
    return 0; // End of file, nothing to read
  }

  not_copied = copy_from_user(&text[*offset], user_buf, to_copy);
  delta_len = to_copy - not_copied; // Calculate the number of bytes actually copied
  if (not_copied < 0)
  {
    pr_warn("hello_dev - Could only copy %d bytes to user space\n", delta_len);
  }
  *offset += delta_len; // Update the offset to reflect the number of bytes written
  printk(KERN_INFO "hello_dev - Wrote %d bytes to the device\n", delta_len);
  // Ensure the text buffer is null-terminated
  if (*offset < sizeof(text))
  {
    text[*offset] = '\0'; // Null-terminate the string
  }
  return delta_len; // Return the number of bytes copied to user space
}

static struct file_operations fops = {
    .read = my_read,   // Assign the read function
    .write = my_write, // Assign the write function
};

static int __init my_init(void)
{
  major = register_chrdev(0, "hello_dev", &fops); // Register the character device
  if (major < 0)
  {
    printk(KERN_ALERT "Failed to register character device\n");
    return major;
  }
  printk(KERN_INFO "Hello, Kernel! Major number: %d\n", major);
  return 0;
}

static void __exit my_exit(void)
{
  unregister_chrdev(major, "hello_dev"); // Unregister the character device
  printk(KERN_INFO "Goodbye, Kernel! Unregistered device with major number: %d\n", major);
}

module_init(my_init);
module_exit(my_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("DungPV <dungpv.294@gmail.com>");
MODULE_DESCRIPTION("A simple Hello World kernel module");