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

static int targetTemperature = 250;
static int targetAmoniaPercent = 2;
static int targetPH = 70;
static int targetNitratePPM = 20;
static int targetOxygenPercent = 80;
static int fishCount = 5;


static struct proc_dir_entry *proc_entry;

static DEFINE_MUTEX(tank_lock);

static int fishtank_show(struct seq_file *m, void *v)
{
    seq_printf(m, "Fish tank status:\n");
    mutex_lock(&tank_lock);
    seq_printf(m, "Temperature: %d.%02d\n", targetTemperature / 100, targetTemperature % 100);
    seq_printf(m, "Amonia: %d%%\n", targetAmoniaPercent);
    seq_printf(m, "pH: %d\n", targetPH);
    seq_printf(m, "Nitrate: %d ppm\n", targetNitratePPM);
    seq_printf(m, "Oxygen: %d%%\n", targetOxygenPercent);
    seq_printf(m, "Fish: %d\n", fishCount);
    mutex_unlock(&tank_lock);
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
    proc_entry = proc_create(PROC_NAME, 0666, NULL, &fishtank_proc_ops);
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