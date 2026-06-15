// Simple character device driver - closed-loop validation
// Supports: open, release, read, write, ioctl

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/slab.h>

#define DEVICE_NAME  "simple_dev"
#define CLASS_NAME   "simple_class"
#define BUF_SIZE     1024

// ioctl commands
#define SIMPLE_IOC_MAGIC  's'
#define SIMPLE_IOC_CLEAR  _IO(SIMPLE_IOC_MAGIC, 0)
#define SIMPLE_IOC_GETLEN _IOR(SIMPLE_IOC_MAGIC, 1, int)

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Dragon");
MODULE_DESCRIPTION("Simple char device for closed-loop validation");
MODULE_VERSION("1.0");

static int    major_num;
static struct class  *dev_class;
static struct device *dev_node;
static struct cdev    simple_cdev;

static char   *kbuf;
static size_t  data_len;
static DEFINE_MUTEX(dev_mutex);

static int sdev_open(struct inode *inode, struct file *file)
{
    pr_info("simple_dev: opened by pid=%d\n", current->pid);
    return 0;
}

static int sdev_release(struct inode *inode, struct file *file)
{
    pr_info("simple_dev: closed by pid=%d\n", current->pid);
    return 0;
}

static ssize_t sdev_read(struct file *file, char __user *ubuf,
                         size_t count, loff_t *ppos)
{
    ssize_t ret;

    mutex_lock(&dev_mutex);

    if (*ppos >= data_len) {
        ret = 0;
        goto out;
    }

    count = min(count, data_len - (size_t)*ppos);
    if (copy_to_user(ubuf, kbuf + *ppos, count)) {
        ret = -EFAULT;
        goto out;
    }

    *ppos += count;
    ret = count;
    pr_info("simple_dev: read %zu bytes\n", count);

out:
    mutex_unlock(&dev_mutex);
    return ret;
}

static ssize_t sdev_write(struct file *file, const char __user *ubuf,
                          size_t count, loff_t *ppos)
{
    ssize_t ret;

    if (count > BUF_SIZE)
        count = BUF_SIZE;

    mutex_lock(&dev_mutex);

    if (copy_from_user(kbuf, ubuf, count)) {
        ret = -EFAULT;
        goto out;
    }

    data_len = count;
    *ppos = count;
    ret = count;
    pr_info("simple_dev: wrote %zu bytes\n", count);

out:
    mutex_unlock(&dev_mutex);
    return ret;
}

static long sdev_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    int len;

    switch (cmd) {
    case SIMPLE_IOC_CLEAR:
        mutex_lock(&dev_mutex);
        memset(kbuf, 0, BUF_SIZE);
        data_len = 0;
        mutex_unlock(&dev_mutex);
        pr_info("simple_dev: buffer cleared\n");
        return 0;

    case SIMPLE_IOC_GETLEN:
        len = (int)data_len;
        if (copy_to_user((int __user *)arg, &len, sizeof(len)))
            return -EFAULT;
        return 0;

    default:
        return -ENOTTY;
    }
}

static const struct file_operations simple_fops = {
    .owner          = THIS_MODULE,
    .open           = sdev_open,
    .release        = sdev_release,
    .read           = sdev_read,
    .write          = sdev_write,
    .unlocked_ioctl = sdev_ioctl,
    .llseek         = default_llseek,
};

static int __init simple_init(void)
{
    dev_t devno;
    int ret;

    kbuf = kzalloc(BUF_SIZE, GFP_KERNEL);
    if (!kbuf)
        return -ENOMEM;

    ret = alloc_chrdev_region(&devno, 0, 1, DEVICE_NAME);
    if (ret < 0) {
        pr_err("simple_dev: alloc_chrdev_region failed: %d\n", ret);
        goto err_alloc;
    }
    major_num = MAJOR(devno);

    cdev_init(&simple_cdev, &simple_fops);
    simple_cdev.owner = THIS_MODULE;
    ret = cdev_add(&simple_cdev, devno, 1);
    if (ret < 0) {
        pr_err("simple_dev: cdev_add failed: %d\n", ret);
        goto err_cdev;
    }

    dev_class = class_create(THIS_MODULE, CLASS_NAME);
    if (IS_ERR(dev_class)) {
        ret = PTR_ERR(dev_class);
        pr_err("simple_dev: class_create failed: %d\n", ret);
        goto err_class;
    }

    dev_node = device_create(dev_class, NULL, devno, NULL, DEVICE_NAME);
    if (IS_ERR(dev_node)) {
        ret = PTR_ERR(dev_node);
        pr_err("simple_dev: device_create failed: %d\n", ret);
        goto err_device;
    }

    pr_info("simple_dev: loaded, major=%d, /dev/%s ready\n",
            major_num, DEVICE_NAME);
    return 0;

err_device:
    class_destroy(dev_class);
err_class:
    cdev_del(&simple_cdev);
err_cdev:
    unregister_chrdev_region(devno, 1);
err_alloc:
    kfree(kbuf);
    return ret;
}

static void __exit simple_exit(void)
{
    dev_t devno = MKDEV(major_num, 0);

    device_destroy(dev_class, devno);
    class_destroy(dev_class);
    cdev_del(&simple_cdev);
    unregister_chrdev_region(devno, 1);
    kfree(kbuf);

    pr_info("simple_dev: unloaded\n");
}

module_init(simple_init);
module_exit(simple_exit);
