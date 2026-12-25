#include <linux/module.h>
#include <linux/fs.h>
#include <linux/kd.h>
#include <linux/timer.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>

#define FLASH_DELAY (HZ / 5)
#define RESTORE_LEDS 0xFF
#define MAX_MASK 7

static struct file* console_file;
static struct timer_list flash_timer;
static struct kobject* leds_kobj;
static unsigned int mask;
static unsigned int current_state_mask = RESTORE_LEDS;

static void flash_leds(struct timer_list* timer) {
    current_state_mask = (current_state_mask == mask) ? RESTORE_LEDS : mask;
    vfs_ioctl(console_file, KDSETLED, current_state_mask);
    timer->expires = jiffies + FLASH_DELAY;
    add_timer(timer);
}

static ssize_t read_mask(struct kobject* kobj, struct kobj_attribute* attr, char* buf) {
    return sysfs_emit(buf, "%u\n", mask);
}

static ssize_t write_mask(struct kobject* kobj, struct kobj_attribute* attr, const char* buf, size_t count) {
    unsigned int new_mask;

    if (kstrtouint(buf, 10, &new_mask) || new_mask > MAX_MASK) {
        return -EINVAL;
    }

    mask = new_mask;
    return count;
}

static struct kobj_attribute mask_attr = __ATTR(mask, 0644, read_mask, write_mask);

static int __init kbleds_init(void) {
    int sysfs_status;

    console_file = filp_open("/dev/tty0", O_RDONLY | O_NOCTTY, 0);

    if (IS_ERR(console_file)) {
        pr_err("kbleds: cannot open /dev/tty0 (%ld)\n", PTR_ERR(console_file));
        return PTR_ERR(console_file);
    }

    leds_kobj = kobject_create_and_add("kbleds", kernel_kobj);

    if (!leds_kobj) {
        pr_err("kbleds: cannot create sysfs directory\n");
        filp_close(console_file, NULL);
        return -ENOMEM;
    }

    sysfs_status = sysfs_create_file(leds_kobj, &mask_attr.attr);

    if (sysfs_status < 0) {
        pr_err("kbleds: cannot create mask file (%d)\n", sysfs_status);
        kobject_put(leds_kobj);
        filp_close(console_file, NULL);
        return sysfs_status;
    }

    timer_setup(&flash_timer, flash_leds, 0);
    flash_timer.expires = jiffies + FLASH_DELAY;
    add_timer(&flash_timer);
    return 0;
}

static void __exit kbleds_exit(void) {
    sysfs_remove_file(leds_kobj, &mask_attr.attr);
    kobject_put(leds_kobj);
    timer_shutdown_sync(&flash_timer);
    if (vfs_ioctl(console_file, KDSETLED, RESTORE_LEDS) < 0) {
        pr_err("kbleds: failed to restore LEDs\n");
    }
    filp_close(console_file, NULL);
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ivan Gorbunov");
MODULE_DESCRIPTION("Blink keyboard LEDs via sysfs and KDSETLED");
module_init(kbleds_init);
module_exit(kbleds_exit);
