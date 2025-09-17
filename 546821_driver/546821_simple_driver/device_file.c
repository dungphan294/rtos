#include "device_file.h"
#include "simple_driver.h"
#include <linux/fs.h>      /* file stuff */
#include <linux/kernel.h>  /* printk() */
#include <linux/errno.h>   /* error codes */
#include <linux/module.h>  /* THIS_MODULE */
#include <linux/cdev.h>    /* char device stuff */
#include <linux/uaccess.h> /* copy_to_user() */
#include <linux/device.h>  // for class_create, device_create

static const char g_s_Hello_World_string[] = "Hello world from Phan's kernel mode!\n\0";
static const ssize_t g_s_Hello_World_size = sizeof(g_s_Hello_World_string);

static struct class *phan_class = NULL;
static struct device *phan_device = NULL;
static dev_t dev_num;
static struct cdev c_dev;

/*===============================================================================================*/
static struct file_operations simple_driver_fops =
    {
        .owner = THIS_MODULE,
        .read = device_file_read, // Use the read function from simple_driver.h
        .write = device_file_write,
};

static const char device_name[] = "phan-driver";

/*===============================================================================================*/
int register_device(void)
{
    int result; // to store return values

    printk(KERN_INFO "phan-driver: register_device() is called.\n");

    // Allocate major/minor numbers
    result = alloc_chrdev_region(&dev_num, 0, 1, device_name); // Allocate a device number dynamically
    if (result < 0)
    { // Check if allocation was successful
        printk(KERN_ERR "phan-driver: failed to allocate device number\n");
        return result;
    }

    // Initialize character device
    cdev_init(&c_dev, &simple_driver_fops); // Initialize cdev structure with file operations
    c_dev.owner = THIS_MODULE;              // Set the owner of the cdev to this module

    result = cdev_add(&c_dev, dev_num, 1); // Add the character device to the system
    if (result < 0)                        // Check if adding the cdev was successful
    {
        unregister_chrdev_region(dev_num, 1); // If not, unregister the device number
        printk(KERN_ERR "phan-driver: failed to add cdev\n");
        return result;
    }

    // Create device class
    phan_class = class_create("phan_class"); // Create a class for the device
    if (IS_ERR(phan_class))                  // Check if class creation was successful
    {
        cdev_del(&c_dev);                     // If not, delete the cdev and unregister the device number
        unregister_chrdev_region(dev_num, 1); // Unregister the device number
        printk(KERN_ERR "phan-driver: failed to create class\n");
        return PTR_ERR(phan_class);
    }

    // Create device node /dev/phan-driver
    phan_device = device_create(phan_class, NULL, dev_num, NULL, device_name); // Create a device node in /dev
    if (IS_ERR(phan_device))                                                   // Check if device creation was successful
    {
        class_destroy(phan_class);            // If not, destroy the class, delete the cdev, and unregister the device number
        cdev_del(&c_dev);                     // Delete the character device
        unregister_chrdev_region(dev_num, 1); // Unregister the device number
        printk(KERN_ERR "phan-driver: failed to create device\n");
        return PTR_ERR(phan_device);
    }

    printk(KERN_INFO "phan-driver: device node /dev/%s created automatically\n", device_name);
    return 0;
}

void unregister_device(void)
{
    printk(KERN_INFO "phan-driver: unregister_device() is called\n");

    device_destroy(phan_class, dev_num);
    class_destroy(phan_class);
    cdev_del(&c_dev);
    unregister_chrdev_region(dev_num, 1);
}