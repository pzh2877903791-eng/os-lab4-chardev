#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/string.h>
#include <linux/device.h>
#include <linux/version.h>

#define DEVICE_NAME "mychardev"
#define CLASS_NAME  "mychardev_class"
#define BUFFER_SIZE 1024

static dev_t dev_num;
static struct cdev my_cdev;
static struct class *my_class;
static struct device *my_device;

static char device_buffer[BUFFER_SIZE];
static size_t buffer_len = 0;

static int mychardev_open(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "mychardev: device opened\n");
    return 0;
}

static int mychardev_release(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "mychardev: device closed\n");
    return 0;
}

static ssize_t mychardev_write(struct file *file,
                               const char __user *user_buffer,
                               size_t count,
                               loff_t *offset)
{
    size_t copy_len;

    copy_len = min(count, (size_t)(BUFFER_SIZE - 1));

    memset(device_buffer, 0, BUFFER_SIZE);

    if (copy_from_user(device_buffer, user_buffer, copy_len)) {
        printk(KERN_ERR "mychardev: failed to copy data from user\n");
        return -EFAULT;
    }

    device_buffer[copy_len] = '\0';
    buffer_len = copy_len;

    printk(KERN_INFO "mychardev: received %zu bytes from user: %s\n",
           buffer_len, device_buffer);

    return copy_len;
}

static ssize_t mychardev_read(struct file *file,
                              char __user *user_buffer,
                              size_t count,
                              loff_t *offset)
{
    size_t copy_len;

    if (*offset >= buffer_len) {
        return 0;
    }

    copy_len = min(count, buffer_len - (size_t)(*offset));

    if (copy_to_user(user_buffer, device_buffer + *offset, copy_len)) {
        printk(KERN_ERR "mychardev: failed to copy data to user\n");
        return -EFAULT;
    }

    *offset += copy_len;

    printk(KERN_INFO "mychardev: sent %zu bytes to user\n", copy_len);

    return copy_len;
}

static struct file_operations my_fops = {
    .owner = THIS_MODULE,
    .open = mychardev_open,
    .read = mychardev_read,
    .write = mychardev_write,
    .release = mychardev_release,
};

static int __init mychardev_init(void)
{
    int ret;

    printk(KERN_INFO "mychardev: module loading\n");

    ret = alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME);
    if (ret < 0) {
        printk(KERN_ERR "mychardev: failed to allocate device number\n");
        return ret;
    }

    cdev_init(&my_cdev, &my_fops);
    my_cdev.owner = THIS_MODULE;

    ret = cdev_add(&my_cdev, dev_num, 1);
    if (ret < 0) {
        printk(KERN_ERR "mychardev: failed to add cdev\n");
        unregister_chrdev_region(dev_num, 1);
        return ret;
    }

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
    my_class = class_create(CLASS_NAME);
#else
    my_class = class_create(THIS_MODULE, CLASS_NAME);
#endif

    if (IS_ERR(my_class)) {
        printk(KERN_ERR "mychardev: failed to create class\n");
        cdev_del(&my_cdev);
        unregister_chrdev_region(dev_num, 1);
        return PTR_ERR(my_class);
    }

    my_device = device_create(my_class, NULL, dev_num, NULL, DEVICE_NAME);
    if (IS_ERR(my_device)) {
        printk(KERN_ERR "mychardev: failed to create device\n");
        class_destroy(my_class);
        cdev_del(&my_cdev);
        unregister_chrdev_region(dev_num, 1);
        return PTR_ERR(my_device);
    }

    printk(KERN_INFO "mychardev: registered successfully, major=%d, minor=%d\n",
           MAJOR(dev_num), MINOR(dev_num));
    printk(KERN_INFO "mychardev: device node /dev/%s created\n", DEVICE_NAME);

    return 0;
}

static void __exit mychardev_exit(void)
{
    device_destroy(my_class, dev_num);
    class_destroy(my_class);
    cdev_del(&my_cdev);
    unregister_chrdev_region(dev_num, 1);

    printk(KERN_INFO "mychardev: module unloaded\n");
}

module_init(mychardev_init);
module_exit(mychardev_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Pan Zhanhong");
MODULE_DESCRIPTION("A simple Linux character device driver with device node");
