#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include "hello_dev.h"

dev_t dev_num;                 // Device number
int major;                     // Major number for the character device
static struct cdev hello_cdev; // Character device structure
struct class *hello_class;     // Class for the character device
struct device *hello_device;   // Device structure

static char buffer[BUFFER_SIZE]; // Buffer to hold data
static size_t buffer_size = 0;   // Current size of the buffer

ssize_t hello_read(struct file *file_ptr, char __user *user_buffer, size_t count, loff_t *pos)
{
  size_t to_read;

  printk(KERN_INFO "[hello_dev] hello_read: count=%zu, pos=%lld\n", count, *pos);

  if (*pos >= buffer_size)
  {
    printk(KERN_INFO "[hello_dev] Read beyond end of buffer\n");
    return 0;
  }

  to_read = min(count, buffer_size - *pos);

  if (copy_to_user(user_buffer, buffer + *pos, to_read))
  {
    printk(KERN_WARNING "[hello_dev] copy_to_user failed\n");
    return -EFAULT;
  }

  *pos += to_read;
  printk(KERN_INFO "[hello_dev] Read %zu bytes\n", to_read);
  return to_read;
}

ssize_t hello_write(struct file *file_ptr, const char __user *user_buffer, size_t count, loff_t *pos)
{
  size_t to_write = count;
  if (to_write > BUFFER_SIZE)
    to_write = BUFFER_SIZE;

  printk(KERN_INFO "[hello_dev] hello_write: count=%zu\n", count);

  memset(buffer, 0, BUFFER_SIZE); // Clear the buffer before writing

  if (copy_from_user(buffer, user_buffer, to_write))
  {
    printk(KERN_WARNING "[hello_dev] copy_from_user failed\n");
    return -EFAULT;
  }

  buffer_size = to_write;
  *pos = 0;

  printk(KERN_INFO "[hello_dev] Wrote %zu bytes: %.50s\n", to_write, buffer);
  return to_write;
}

loff_t hello_llseek(struct file *file, loff_t offset, int whence)
{
  loff_t new_pos;

  switch (whence)
  {
  case SEEK_SET:
    new_pos = offset;
    break;
  case SEEK_CUR:
    new_pos = file->f_pos + offset;
    break;
  case SEEK_END:
    new_pos = buffer_size + offset;
    break;
  default:
    return -EINVAL;
  }

  if (new_pos < 0 || new_pos > BUFFER_SIZE)
  {
    printk(KERN_WARNING "[hello_dev] Invalid seek position: %lld\n", new_pos);
    return -EINVAL;
  }

  file->f_pos = new_pos;
  printk(KERN_INFO "[hello_dev] Seeked to %lld\n", new_pos);
  return new_pos;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .read = hello_read,
    .write = hello_write,
    .llseek = hello_llseek,
};

static int __init hello_init(void) {
    int ret;

    ret = alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME);
    if (ret) {
        printk(KERN_ERR "[hello_dev] Failed to allocate device number\n");
        return ret;
    }

    major = MAJOR(dev_num);
    printk(KERN_INFO "[hello_dev] Major number: %d\n", major);

    cdev_init(&hello_cdev, &fops);
    hello_cdev.owner = THIS_MODULE;

    ret = cdev_add(&hello_cdev, dev_num, 1);
    if (ret) {
        printk(KERN_ERR "[hello_dev] Failed to add cdev\n");
        goto fail_cdev;
    }

    hello_class = class_create(CLASS_NAME);
    if (IS_ERR(hello_class)) {
        printk(KERN_ERR "[hello_dev] Failed to create class\n");
        ret = PTR_ERR(hello_class);
        goto fail_class;
    }

    hello_device = device_create(hello_class, NULL, dev_num, NULL, DEVICE_NAME);
    if (IS_ERR(hello_device)) {
        printk(KERN_ERR "[hello_dev] Failed to create device\n");
        ret = PTR_ERR(hello_device);
        goto fail_device;
    }

    printk(KERN_INFO "[hello_dev] Driver loaded and device created\n");
    return 0;

fail_device:
    class_destroy(hello_class);
fail_class:
    cdev_del(&hello_cdev);
fail_cdev:
    unregister_chrdev_region(dev_num, 1);
    return ret;
}


static void __exit hello_exit(void)
{
  device_destroy(hello_class, dev_num);
  class_destroy(hello_class);
  cdev_del(&hello_cdev);
  unregister_chrdev_region(dev_num, 1);
  printk(KERN_INFO "[hello_dev] Module unloaded and device removed\n");
}

module_init(hello_init);
module_exit(hello_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("DungPV <dungpv.294@gmail.com>");
MODULE_DESCRIPTION("Modernized hello_dev with printk debug and major tracking");
