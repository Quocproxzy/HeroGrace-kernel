// SPDX-License-Identifier: GPL-2.0
/*
 * Pressure stall information (PSI) procfs interface compatibility shim for 3.18
 */

#include <linux/seq_file.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/module.h>
#include <linux/poll.h>

static bool psi_enable = !IS_ENABLED(CONFIG_PSI_DEFAULT_DISABLED);

static int __init setup_psi(char *str)
{
	return kstrtobool(str, &psi_enable) == 0;
}
__setup("psi=", setup_psi);

static int psi_io_show(struct seq_file *m, void *v)
{
	seq_puts(m, "some avg10=0.00 avg60=0.00 avg300=0.00 total=0\n");
	seq_puts(m, "full avg10=0.00 avg60=0.00 avg300=0.00 total=0\n");
	return 0;
}

static int psi_memory_show(struct seq_file *m, void *v)
{
	seq_puts(m, "some avg10=0.00 avg60=0.00 avg300=0.00 total=0\n");
	seq_puts(m, "full avg10=0.00 avg60=0.00 avg300=0.00 total=0\n");
	return 0;
}

static int psi_cpu_show(struct seq_file *m, void *v)
{
	seq_puts(m, "some avg10=0.00 avg60=0.00 avg300=0.00 total=0\n");
	return 0;
}

static int psi_io_open(struct inode *inode, struct file *file)
{
	return single_open(file, psi_io_show, NULL);
}

static int psi_memory_open(struct inode *inode, struct file *file)
{
	return single_open(file, psi_memory_show, NULL);
}

static int psi_cpu_open(struct inode *inode, struct file *file)
{
	return single_open(file, psi_cpu_show, NULL);
}

static ssize_t psi_write(struct file *file, const char __user *user_buf,
			 size_t nbytes, loff_t *ppos)
{
	return nbytes;
}

static unsigned int psi_fop_poll(struct file *file, poll_table *wait)
{
	return 0;
}

static const struct file_operations psi_io_fops = {
	.open		= psi_io_open,
	.read		= seq_read,
	.llseek		= seq_lseek,
	.write		= psi_write,
	.poll		= psi_fop_poll,
	.release	= single_release,
};

static const struct file_operations psi_memory_fops = {
	.open		= psi_memory_open,
	.read		= seq_read,
	.llseek		= seq_lseek,
	.write		= psi_write,
	.poll		= psi_fop_poll,
	.release	= single_release,
};

static const struct file_operations psi_cpu_fops = {
	.open		= psi_cpu_open,
	.read		= seq_read,
	.llseek		= seq_lseek,
	.write		= psi_write,
	.poll		= psi_fop_poll,
	.release	= single_release,
};

static int __init psi_proc_init(void)
{
	if (!psi_enable)
		return 0;

	proc_mkdir("pressure", NULL);
	proc_create("pressure/io", 0666, NULL, &psi_io_fops);
	proc_create("pressure/memory", 0666, NULL, &psi_memory_fops);
	proc_create("pressure/cpu", 0666, NULL, &psi_cpu_fops);

	return 0;
}
module_init(psi_proc_init);
