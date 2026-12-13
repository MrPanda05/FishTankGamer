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
#include <linux/types.h>

#define PROC_NAME "fishtank"


typedef struct {
    int currentTemperature;
    int currentAmoniaPercent;
    int currentPH;
    int currentNitratePPM;
    int currentOxygenPercent;
    int currentFishCount;
} FishTankData;

typedef struct {
    int targetTemperature;
    int targetAmoniaPercent;
    int targetPH;
    int targetNitratePPM;
    int targetOxygenPercent;
} FishTankSettings;

typedef struct {
    int write; //if 0, data will be filled with what tank read, will also get current settings, if 1, data will be written into settinmgs and tank will be updated
    FishTankData data;
    FishTankSettings settings;
} FishTankState;

static FishTankState tankState = {
    .write = 0,
    .data = {
        .currentTemperature = 2500,
        .currentAmoniaPercent = 2,
        .currentPH = 70,
        .currentNitratePPM = 20,
        .currentOxygenPercent = 80,
        .currentFishCount = 5
    },
    .settings = {
        .targetTemperature = 2500,
        .targetAmoniaPercent = 2,
        .targetPH = 70,
        .targetNitratePPM = 20,
        .targetOxygenPercent = 80
    }
};

static struct proc_dir_entry *proc_entry;

static DEFINE_MUTEX(tank_lock);

static ssize_t fish_dev_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
    pr_info("read fish, %zu bytes at offset %lld\n", count, *ppos);
    int size = sizeof(FishTankState);
    FishTankState copyState;
    if(count < size) return -EINVAL;

    mutex_lock(&tank_lock);
    copyState = tankState;
    mutex_unlock(&tank_lock);

    if (copy_to_user(buf, &copyState, size))
        return -EFAULT;
    return size;
}

static ssize_t fish_dev_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    pr_info("write fish, %zu bytes\n", count);
    FishTankState newState;
    int size = sizeof(FishTankState);
    if (count != size)
        return -EINVAL;
    if (copy_from_user(&newState, buf, size))
        return -EFAULT;
    
    if(newState.write) {
        //Data that user provided, so that the tank can update itself as time goes by
        mutex_lock(&tank_lock);
        tankState.settings.targetTemperature = newState.data.currentTemperature;
        tankState.settings.targetAmoniaPercent = newState.data.currentAmoniaPercent;
        tankState.settings.targetPH = newState.data.currentPH;
        tankState.settings.targetNitratePPM = newState.data.currentNitratePPM;
        tankState.settings.targetOxygenPercent = newState.data.currentOxygenPercent;
        mutex_unlock(&tank_lock);
    } else {
        //Read from tank and fill newState.data with current settings
        mutex_lock(&tank_lock);
        //tankState.data = newState.data;
        mutex_unlock(&tank_lock);
    }
    tankState = newState;
    return size;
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
    seq_printf(m, "Temperature: %d.%02d\n", tankState.settings.targetTemperature / 100, tankState.settings.targetTemperature % 100);
    seq_printf(m, "Amonia: %d%%\n", tankState.settings.targetAmoniaPercent);
    seq_printf(m, "pH: %d\n", tankState.settings.targetPH);
    seq_printf(m, "Nitrate: %d ppm\n", tankState.settings.targetNitratePPM);
    seq_printf(m, "Oxygen: %d%%\n", tankState.settings.targetOxygenPercent);
    seq_printf(m, "Fish: %d\n", tankState.data.currentFishCount);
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
    if(devRes) {
        pr_err("Failed to register fishtank device\n");
        return devRes;
    }

    proc_entry = proc_create(PROC_NAME, 0666, NULL, &fishtank_proc_ops);
    if(!proc_entry) {
        pr_err("Failed to create /proc/%s\n", PROC_NAME);
        misc_deregister(&fish_dev);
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