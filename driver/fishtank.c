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

static int targetTemperature = 2500;//2500 = 25.00 C
static int targetAmoniaPercent = 2;
static int targetPH = 70;
static int targetNitratePPM = 20;
static int targetOxygenPercent = 80;
static int fishCount = 5;


static struct proc_dir_entry *proc_entry;

static DEFINE_MUTEX(tank_lock);

static ssize_t fish_dev_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
    r_info("reading fishtank", count, *ppos);
    return 0;
}

static ssize_t fish_dev_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    pr_info("writing fish tanks", count);
    return 0;
}
static int fish_dev_open(struct inode *inode, struct file *file)
{
    pr_info("opening fish tank device\n");
    return 0;
}
static int fish_dev_release(struct inode *inode, struct file *file)
{
    pr_info("releasing fish tank device\n");
    return 0;
}

static const struct file_operations fish_ops = {
    .owner = THIS_MODULE,
    .read  = fish_dev_read,
    .write = fish_dev_write,
    .open =  fish_dev_open,
    .release = fish_dev_release,
};



static struct miscdevice fish_dev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name  = "fishtank",
    .fops  = &fish_ops,
    .mode  = 0666,
};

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

//Initializes the module
static int __init fishtank_init(void)
{
    int devRes = misc_register(&fish_dev);

    proc_entry = proc_create(PROC_NAME, 0666, NULL, &fishtank_proc_ops);
    if(!proc_entry) {
        pr_err("Failed to create /proc/%s\n", PROC_NAME);
        return -ENOMEM;
    }
    pr_info("Fishtank proc file created\n");
    return 0;
}
//Finiziles the module
static void __exit fishtank_exit(void)
{
    pr_info("Fishtank proc file removed\n");
    proc_remove(proc_entry);
    misc_deregister(&fish_dev);
}

MODULE_LICENSE("GPL");
module_init(fishtank_init);
module_exit(fishtank_exit);