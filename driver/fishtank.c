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
#include "fishtank.h"
#include <linux/random.h>

#define PROC_NAME "fishtank"
static atomic_t stat_opens   = ATOMIC_INIT(0);
static atomic_t stat_reads   = ATOMIC_INIT(0);
static atomic_t stat_writes  = ATOMIC_INIT(0);
static atomic_t stat_ioctls  = ATOMIC_INIT(0);
static atomic_t stat_errors  = ATOMIC_INIT(0);
static atomic_t stat_added   = ATOMIC_INIT(0);
static atomic_t stat_removed = ATOMIC_INIT(0);



static struct delayed_work tick_work;
static FishTankState tankState = {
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
    atomic_inc(&stat_reads);
    pr_info("read fish, %zu bytes at offset %lld\n", count, *ppos);
    int size = sizeof(FishTankState);
    FishTankState copyState;
    if(count < size) 
    {
        atomic_inc(&stat_errors);
        return -EINVAL;
    }

    mutex_lock(&tank_lock);
    copyState = tankState;
    mutex_unlock(&tank_lock);

    return simple_read_from_buffer(buf, count, ppos, &copyState, size);
}

static ssize_t fish_dev_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    atomic_inc(&stat_writes);
    pr_info("write fish, %zu bytes\n", count);
    FishTankState newState;
    int size = sizeof(FishTankState);
    if (count != size){
        atomic_inc(&stat_errors);
        return -EINVAL;
    }
    if (copy_from_user(&newState, buf, size)){
        atomic_inc(&stat_errors);
        return -EFAULT;
    }
    
    //Validates the data
    if(newState.data.currentPH < 0 || newState.data.currentPH > 140 ||
       newState.data.currentAmoniaPercent < 0 || newState.data.currentAmoniaPercent > 100 ||
       newState.data.currentNitratePPM < 0 || newState.data.currentNitratePPM > 500 ||
       newState.data.currentOxygenPercent < 0 || newState.data.currentOxygenPercent > 100 ||
       newState.data.currentTemperature < 0 || newState.data.currentTemperature > 5000){
        atomic_inc(&stat_errors);
        return -EINVAL;
    }
    //Data that user provided, so that the tank can update itself as time goes by
    mutex_lock(&tank_lock);
    tankState.settings.targetTemperature = newState.data.currentTemperature;
    tankState.settings.targetAmoniaPercent = newState.data.currentAmoniaPercent;
    tankState.settings.targetPH = newState.data.currentPH;
    tankState.settings.targetNitratePPM = newState.data.currentNitratePPM;
    tankState.settings.targetOxygenPercent = newState.data.currentOxygenPercent;
    tankState.data.currentFishCount = newState.data.currentFishCount;
    mutex_unlock(&tank_lock);
    return size;
}
static int fish_dev_open(struct inode *inode, struct file *file)
{
    pr_info("opening fish tank device\n");
    atomic_inc(&stat_opens);
    return 0;
}
static int fish_dev_release(struct inode *inode, struct file *file)
{
    pr_info("releasing fish tank device\n");
    return 0;
}

static long fish_dev_ioctl(struct file *file, unsigned int cmd, unsigned long arg) 
{
    FishTankData data;
    int size = sizeof(FishTankState);
    atomic_inc(&stat_ioctls);
    switch(cmd)
    {
        case FISH_GET_STATE:
            mutex_lock(&tank_lock);
            if (copy_to_user((FishTankState __user *)arg, &tankState, size)) {
                mutex_unlock(&tank_lock);
                atomic_inc(&stat_errors);
                return -EFAULT;
            }
            mutex_unlock(&tank_lock);
            return 0;
        case FISH_SET_TARGET:
            if (copy_from_user(&data, (void __user *)arg, sizeof(data))){
                atomic_inc(&stat_errors);
                return -EFAULT;
            }
            if(data.currentPH < 0 || data.currentPH > 140 ||
            data.currentAmoniaPercent < 0 || data.currentAmoniaPercent > 100 ||
            data.currentNitratePPM < 0 || data.currentNitratePPM > 500 ||
            data.currentOxygenPercent < 0 || data.currentOxygenPercent > 100 ||
            data.currentTemperature < 0 || data.currentTemperature > 5000){
                atomic_inc(&stat_errors);
                return -EINVAL;
            }
            mutex_lock(&tank_lock);
            tankState.settings.targetTemperature = data.currentTemperature;
            tankState.settings.targetAmoniaPercent = data.currentAmoniaPercent;
            tankState.settings.targetPH = data.currentPH;
            tankState.settings.targetNitratePPM = data.currentNitratePPM;
            tankState.settings.targetOxygenPercent = data.currentOxygenPercent;
            mutex_unlock(&tank_lock);
            return 0;
        case FISH_ADD:
            mutex_lock(&tank_lock);
            tankState.data.currentFishCount++;
            atomic_inc(&stat_added);
            mutex_unlock(&tank_lock);
            return 0;
        case FISH_REMOVE:
            mutex_lock(&tank_lock);
            if (tankState.data.currentFishCount > 0) {
                tankState.data.currentFishCount--;
                atomic_inc(&stat_removed);
            }
            mutex_unlock(&tank_lock);
            return 0;
        default:
            atomic_inc(&stat_errors);
            return -ENOTTY;
    }
}

static const struct file_operations fish_ops = {
    .owner = THIS_MODULE,
    .read  = fish_dev_read,
    .write = fish_dev_write,
    .open =  fish_dev_open,
    .release = fish_dev_release,
    .unlocked_ioctl = fish_dev_ioctl,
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
    seq_printf(m, "CurrentTemperature: %d.%02d\n | Target: %d.%02d\n", tankState.data.currentTemperature / 100, tankState.data.currentTemperature % 100, tankState.settings.targetTemperature / 100, tankState.settings.targetTemperature % 100);
    seq_printf(m, "Current Amonia: %d%%\n | Target: %d%%\n", tankState.data.currentAmoniaPercent, tankState.settings.targetAmoniaPercent);
    seq_printf(m, "Current pH: %d\n | Target: %d\n", tankState.data.currentPH, tankState.settings.targetPH);
    seq_printf(m, "Current Nitrate: %d ppm\n | Target: %d ppm\n", tankState.data.currentNitratePPM, tankState.settings.targetNitratePPM);
    seq_printf(m, "Current Oxygen: %d%%\n | Target: %d%%\n", tankState.data.currentOxygenPercent, tankState.settings.targetOxygenPercent);
    seq_printf(m, "Current Fish Count: %d\n", tankState.data.currentFishCount);
    seq_printf(m, "\nUsage statistics:\n");
    seq_printf(m, "Opens: %d\n", atomic_read(&stat_opens));
    seq_printf(m, "Reads: %d\n", atomic_read(&stat_reads));
    seq_printf(m, "Writes: %d\n", atomic_read(&stat_writes));
    seq_printf(m, "Ioctls: %d\n", atomic_read(&stat_ioctls));
    seq_printf(m, "Errors: %d\n", atomic_read(&stat_errors));
    seq_printf(m, "Fish added: %d\n", atomic_read(&stat_added));
    seq_printf(m, "Fish removed: %d\n", atomic_read(&stat_removed));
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
    return fish_dev_write(file, buffer, count, pos);
}


static const struct proc_ops fishtank_proc_ops = {
    .proc_open    = fishtank_proc_open,
    .proc_read    = seq_read,
    .proc_write   = fishtank_proc_write,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

static void randomize_stats(void)
{
    int targetTemp = (int)get_random_u32_inclusive(15, 35);
    int targetAmonia = 0;
    int targetPH = (int)get_random_u32_inclusive(60, 80);
    int targetNitrate = 0;
    int targetOxygen = (int)get_random_u32_inclusive(70, 100);

    int currentTemp = (int)get_random_u32_inclusive(15, 35);
    int currentAmonia = (int)get_random_u32_inclusive(0, 30);
    int currentPH = (int)get_random_u32_inclusive(60, 80);
    int currentNitrate = (int)get_random_u32_inclusive(0, 50);
    int currentOxygen = (int)get_random_u32_inclusive(70, 100);
    int currentFish = (int)get_random_u32_inclusive(0, 5);

    mutex_lock(&tank_lock);
    tankState.settings.targetTemperature = targetTemp * 100;
    tankState.settings.targetAmoniaPercent = targetAmonia;
    tankState.settings.targetPH = targetPH;
    tankState.settings.targetNitratePPM = targetNitrate;
    tankState.settings.targetOxygenPercent = targetOxygen;
    tankState.data.currentTemperature = currentTemp * 100;
    tankState.data.currentAmoniaPercent = currentAmonia;
    tankState.data.currentPH = currentPH;
    tankState.data.currentNitratePPM = currentNitrate;
    tankState.data.currentOxygenPercent = currentOxygen;
    tankState.data.currentFishCount = currentFish;
    mutex_unlock(&tank_lock);

}

static void steer_to_desired_range(int* current_value, int target, int step, int variation, int max, int min)
{
    int value = *current_value;
    if(value > target + variation){
        value -= step;
    } else if(value < target - variation){
        value += step;
    }
    if(value > max && max != -1){
        value = max;
    } else if(value < min && min != -1){
        value = min;
    }
    *current_value = value;
}

static void process_fish(void)
{
    if(tankState.data.currentFishCount <= 0) return;
    tankState.data.currentAmoniaPercent += tankState.data.currentFishCount * (int)get_random_u32_inclusive(1, 2);
    tankState.data.currentOxygenPercent -= tankState.data.currentFishCount * (int)get_random_u32_inclusive(1, 2);
}

static void fishtank_tick(struct work_struct *work)
{
    mutex_lock(&tank_lock);

    process_fish();

    steer_to_desired_range(&tankState.data.currentTemperature,   tankState.settings.targetTemperature,   20, 20, 5000, 0);
    steer_to_desired_range(&tankState.data.currentNitratePPM,    tankState.settings.targetNitratePPM,     3,  0,  500, 0);
    steer_to_desired_range(&tankState.data.currentPH,            tankState.settings.targetPH,             1,  0,  140, 0);
    steer_to_desired_range(&tankState.data.currentAmoniaPercent, tankState.settings.targetAmoniaPercent,  5,  0,  100, 0);
    steer_to_desired_range(&tankState.data.currentOxygenPercent, tankState.settings.targetOxygenPercent,  2,  0,  100, 0);

    mutex_unlock(&tank_lock);

    schedule_delayed_work(&tick_work, msecs_to_jiffies(1000));
}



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
    randomize_stats();
    INIT_DELAYED_WORK(&tick_work, fishtank_tick);
    schedule_delayed_work(&tick_work, msecs_to_jiffies(1000));
    return 0;
}
//Finiziles the module
static void __exit fishtank_exit(void)
{
    pr_info("Fishtank proc file removed\n");
    cancel_delayed_work_sync(&tick_work);
    proc_remove(proc_entry);
    misc_deregister(&fish_dev);
}

MODULE_LICENSE("GPL");
module_init(fishtank_init);
module_exit(fishtank_exit);