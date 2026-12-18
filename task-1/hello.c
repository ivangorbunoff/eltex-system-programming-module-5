#include <linux/module.h>
#include <linux/init.h>
#include <linux/printk.h>

MODULE_LICENSE("Gorbunov Public License");
MODULE_AUTHOR("Ivan Gorbunov");
MODULE_DESCRIPTION("Prints a greeting on module load and a farewell on unload");

static int __init hello_init(void) {
    pr_info("Hello, World!\n");
    return 0;
}

static void __exit hello_exit(void) {
    pr_info("Goodbye, World!\n");
}

module_init(hello_init);
module_exit(hello_exit);
