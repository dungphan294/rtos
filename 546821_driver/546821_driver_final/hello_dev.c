#include "hello_dev.h"

static struct class *hello_class; // Class for the device
dev_t device;                     // Device number

int major; // Major number for the device
char text[BUFFER_SIZE];
size_t text_size = 0; // Size of the device buffer

ssize_t my_read(struct file *file_ptr, char __user *user_buffer, size_t count, loff_t *pos)
{
  size_t to_read;

  printk(KERN_INFO "my_read() called with count=%zu, pos=%lld\n", count, *pos);
  printk(KERN_INFO "text_size = %zu\n", text_size);

  if (*pos >= text_size)
  {
    printk(KERN_INFO "Read offset beyond data: %lld (nothing to read)\n", *pos);
    return 0;
  }

  to_read = count;
  if (*pos + to_read > text_size)
    to_read = text_size - *pos;

  if (copy_to_user(user_buffer, text + *pos, to_read))
  {
    printk(KERN_WARNING "copy_to_user failed\n");
    return -EFAULT;
  }

  *pos += to_read;
  printk(KERN_INFO "Read %zu bytes from offset %lld\n", to_read, *pos);
  return to_read;
}

ssize_t my_write(struct file *file_ptr, const char __user *user_buffer, size_t count, loff_t *pos)
{
  size_t to_write = count;

  if (to_write > BUFFER_SIZE)
    to_write = BUFFER_SIZE;

  memset(text, 0, BUFFER_SIZE);
  *pos = 0;

  if (copy_from_user(text, user_buffer, to_write))
  {
    printk(KERN_WARNING "copy_from_user failed\n");
    return -EFAULT;
  }

  text_size = to_write;
  *pos = 0;

  printk(KERN_INFO "Wrote %zu bytes\n", to_write);
  printk(KERN_INFO "Buffer preview: %.50s\n", text);
  return to_write;
}

static loff_t my_llseek(struct file *file, loff_t offset, int whence)
{
  loff_t new_pos = 0;

  switch (whence)
  {
  case SEEK_SET:
    new_pos = offset;
    break;
  case SEEK_CUR:
    new_pos = file->f_pos + offset;
    break;
  case SEEK_END:
    new_pos = text_size + offset;
    break;
  default:
    return -EINVAL;
  }

  if (new_pos < 0 || new_pos > BUFFER_SIZE)
    return -EINVAL;

  file->f_pos = new_pos;
  return new_pos;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .read = my_read,
    .write = my_write,
    .llseek = my_llseek,
};

static int __init my_init(void)
{
  major = register_chrdev(0, "hello_dev", &fops);
  if (major < 0)
  {
    printk(KERN_ALERT "Failed to register character device\n");
    return major;
  }

  device = MKDEV(major, 0); // Needed for device_create

  hello_class = class_create("hello_class");

  if (IS_ERR(hello_class))
  {
    printk(KERN_ALERT "Failed to create struct class.\n");
    unregister_chrdev(major, "hello_dev");
    return PTR_ERR(hello_class);
  }

  if (IS_ERR(device_create(hello_class, NULL, device, NULL, "hello_dev")))
  {
    printk(KERN_ALERT "Failed to create the device\n");
    class_destroy(hello_class);
    unregister_chrdev(major, "hello_dev");
    return -1;
  }
  printk(KERN_INFO "Read and write module installed successfully. Major number: %d\n", major);
  return 0;
}

static void __exit my_exit(void)
{
  device_destroy(hello_class, device);
  class_destroy(hello_class);
  unregister_chrdev(major, "hello_dev"); // Correct cleanup
  unregister_chrdev_region(device, 1);   // Unregister the character device region
  printk(KERN_INFO "Goodbye, Kernel! Unregistered device Read and write with major number: %d\n", major);
}

module_init(my_init);
module_exit(my_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("DungPV <dungpv.294@gmail.com>");
MODULE_DESCRIPTION("A simple read and write kernel module");
