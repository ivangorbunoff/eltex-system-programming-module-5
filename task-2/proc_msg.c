#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/mm.h>
#include <linux/slab.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>

#define PROC_NAME "eltex_msg"
#define PROC_MODE 0644

static char* message;
static size_t message_len;
static struct proc_dir_entry* proc_entry;
static DEFINE_MUTEX(message_mutex);

static ssize_t read_proc(struct file* file, char __user* buffer, size_t count, loff_t* offset) {
    size_t copied;

    if (*offset < 0) {
        return -EINVAL;
    }

    mutex_lock(&message_mutex);

    if (count == 0 || *offset >= (loff_t)message_len) {
        mutex_unlock(&message_mutex);
        return 0;
    }

    count = min(count, message_len - (size_t)*offset);
    copied = count - copy_to_user(buffer, message + *offset, count);

    mutex_unlock(&message_mutex);

    if (copied == 0) {
        pr_err("proc_msg: failed to copy message to user space\n");
        return -EFAULT;
    }

    *offset += copied;
    return copied;
}

static ssize_t write_proc(struct file* file, const char __user* buffer, size_t count, loff_t* offset) {
    if (count > PAGE_SIZE) {
        pr_err("proc_msg: message too large\n");
        return -ENOSPC;
    }

    mutex_lock(&message_mutex);
    
    if (copy_from_user(message, buffer, count)) {
        message_len = 0;
        mutex_unlock(&message_mutex);
        pr_err("proc_msg: failed to copy message from user space\n");
        return -EFAULT;
    }

    message_len = count;
    mutex_unlock(&message_mutex);
    return count;
}

static const struct proc_ops message_ops = {
    .proc_open = nonseekable_open,
    .proc_read = read_proc,
    .proc_write = write_proc,
};

static int __init proc_msg_init(void) {
    message = kmalloc(PAGE_SIZE, GFP_KERNEL);

    if (!message) {
        pr_err("proc_msg: failed to allocate message buffer\n");
        return -ENOMEM;
    }

    proc_entry = proc_create(PROC_NAME, PROC_MODE, NULL, &message_ops);

    if (!proc_entry) {
        pr_err("proc_msg: failed to create /proc/%s\n", PROC_NAME);
        kfree(message);
        return -ENOMEM;
    }

    return 0;
}

static void __exit proc_msg_exit(void) {
    proc_remove(proc_entry);
    kfree(message);
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ivan Gorbunov");
MODULE_DESCRIPTION("Message exchange through procfs");
module_init(proc_msg_init);
module_exit(proc_msg_exit);
