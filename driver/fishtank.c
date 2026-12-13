#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/string.h>
#include <linux/workqueue.h>
#include <linux/jiffies.h>
#include <linux/random.h>
#include <linux/wait.h>
#include <linux/ioctl.h>

#define PROC_NAME "fishtank"

static float targetTemperature = 25.0;
static float targetAmoniaPercent = 0.02;
static float targetPH = 7.0;
static float targetNitratePPM = 20.0;
static float targetOxygenPercent = 80.0;
static int fishCount = 5;

static struct proc_dir_entry *proc_entry;

static int fishtank_show(struct seq_file *m, void *v)
{
    seq_printf(m, "Hello, Fishtank!\n");
    return 0;
}

static int fishtank_proc_open(struct inode *inode, struct file *file)
{
    pr_info("Fishtank proc file opened\n");
    return single_open(file, fishtank_show, NULL);
}

static ssize_t fishtank_proc_write(struct file *file, const char __user *buffer, size_t count, loff_t *pos)
{
    pr_info("Fishtank proc file written to\n");
    return 0;
}



static const struct proc_ops fishtank_proc_ops = {
    .proc_open    = fishtank_proc_open,
    .proc_read    = seq_read,
    .proc_write   = fishtank_proc_write,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

static int __init hello_init(void)
{
    proc_entry = proc_create(PROC_NAME, 0444, NULL, &fishtank_proc_ops);
    if(!proc_entry) {
        pr_err("Failed to create /proc/%s\n", PROC_NAME);
        return -ENOMEM;
    }
    pr_info("Fishtank proc file created\n");
    return 0;
}

static void __exit hello_exit(void)
{
    pr_info("Fishtank proc file removed\n");
    proc_remove(proc_entry);
}

module_init(hello_init);
module_exit(hello_exit);
MODULE_LICENSE("GPL");