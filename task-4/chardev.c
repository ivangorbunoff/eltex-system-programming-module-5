#include <linux/device.h>
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#define DEVICE_NAME "chardev"
#define MESSAGE_CAPACITY 80
#define XOR_KEY 0x01

static int major_number;
static struct class* device_class;

static unsigned char message[MESSAGE_CAPACITY];
static size_t message_len;
static DEFINE_MUTEX(message_lock);

static ssize_t device_read(struct file* file, char __user* buffer, size_t count, loff_t* offset) {
    ssize_t bytes_read;

    mutex_lock(&message_lock);
    bytes_read = simple_read_from_buffer(buffer, count, offset, message, message_len);
    mutex_unlock(&message_lock);

    return bytes_read;
}

static ssize_t device_write(struct file* file, const char __user* buffer, size_t count, loff_t* offset) {
    unsigned char new_message[MESSAGE_CAPACITY];

    if (count > sizeof(new_message)) {
        return -ENOSPC;
    }

    if (copy_from_user(new_message, buffer, count)) {
        return -EFAULT;
    }

    for (size_t byte_index = 0; byte_index < count; byte_index++) {
        if (new_message[byte_index] != '\n') {
            new_message[byte_index] ^= XOR_KEY;
        }
    }

    mutex_lock(&message_lock);
    memcpy(message, new_message, count);
    message_len = count;
    mutex_unlock(&message_lock);
    return count;
}

static const struct file_operations device_operations = {
    .owner = THIS_MODULE,
    .open = nonseekable_open,
    .read = device_read,
    .write = device_write,
};

static int __init chardev_init(void) {
    struct device* created_device;

    major_number = register_chrdev(0, DEVICE_NAME, &device_operations);

    if (major_number < 0) {
        pr_err("chardev: device registration failed (%d)\n", major_number);
        return major_number;
    }

    device_class = class_create(DEVICE_NAME);

    if (IS_ERR(device_class)) {
        pr_err("chardev: class creation failed (%ld)\n", PTR_ERR(device_class));
        unregister_chrdev(major_number, DEVICE_NAME);
        return PTR_ERR(device_class);
    }

    created_device = device_create(device_class, NULL, MKDEV(major_number, 0), NULL, DEVICE_NAME);

    if (IS_ERR(created_device)) {
        pr_err("chardev: device creation failed (%ld)\n", PTR_ERR(created_device));
        class_destroy(device_class);
        unregister_chrdev(major_number, DEVICE_NAME);
        return PTR_ERR(created_device);
    }

    return 0;
}

static void __exit chardev_exit(void) {
    device_destroy(device_class, MKDEV(major_number, 0));
    class_destroy(device_class);
    unregister_chrdev(major_number, DEVICE_NAME);
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ivan Gorbunov");
MODULE_DESCRIPTION("XOR byte transformation through a character device");
module_init(chardev_init);
module_exit(chardev_exit);
