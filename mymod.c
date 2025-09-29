#include <linux/module.h>//
#include <linux/kernel.h>//
//#include <linux/init.h>
#include <linux/syscalls.h>//
//#include <linux/fs.h>
//#include <linux/string.h>
//#include <linux/slab.h>
#include <linux/delay.h>//
//#include <linux/uaccess.h>

MODULE_LICENSE("GPL");

// Module parameters
static int sysnr = -1;
module_param(sysnr, int, 0);
static char* msg = "Default message:";
module_param(msg, charp, 0);

// Pointer to the sys_call_table (hardcoded example address - change for your kernel!)
static unsigned long** sys_call_table; // Example address

// Original syscall pointers
asmlinkage long (*orig_close)(unsigned int fd);
asmlinkage long (*orig_dup)(unsigned int fildes);
asmlinkage long (*orig_mkdir)(const char __user* pathname, umode_t mode);
asmlinkage long (*orig_chdir)(const char __user* pathname);

// Aquiring System call table as seen in class
static unsigned long** acquire_sys_call_table(void)
{
    unsigned long int offset = PAGE_OFFSET;
    unsigned long** sct;

    while (offset < ULLONG_MAX) {
        sct = (unsigned long**)offset;

        if (sct[__NR_close] == (unsigned long*)sys_close)
            return sct;

        offset += sizeof(void*);
    }

    return NULL;
}
// New close
asmlinkage long new_close(unsigned int fd) {
    printk(KERN_INFO "%s FD=%u\n", msg, fd);
    return orig_close(fd);
}
// New Duplicate
asmlinkage long new_dup(unsigned int fildes) {
    printk(KERN_INFO "%s FD=%u\n", msg, fildes);
    return orig_dup(fildes);
}
// New MkDir
asmlinkage long new_mkdir(const char __user* pathname, umode_t mode) {
    char kpath[16] = { 0 };
    int i;
    //copy user input to kpath using get_user.
    for (i = 0; i < 16; i++)
    {
        get_user(kpath[i], pathname + i);
    }
    kpath[16] = '\0';

    printk(KERN_INFO "%s path=%s\n", msg, kpath);
    return orig_mkdir(pathname, mode);
}
// New ChDir
asmlinkage long new_chdir(const char __user* pathname) {
    char kpath[16] = { 0 };
    int i;
    //copy user input to kpath using get_user.
    for (i = 0; i < 16; i++)
    {
        get_user(kpath[i], pathname + i);
    }
    kpath[16] = '\0';

    printk(KERN_INFO "%s path=%s\n", msg, kpath);
    return orig_chdir(pathname);
}

// Make sys_call_table writable
static void allow_write(unsigned long addr) {
    write_cr0(read_cr0() & (~0x10000));
}

static void disallow_write(unsigned long addr) {
    write_cr0(read_cr0() | 0x10000);
}

int init_module(void) {
    if (!(sysnr == __NR_close || sysnr == __NR_dup || sysnr == __NR_mkdir || sysnr == __NR_chdir)) {
        printk(KERN_ERR "Invalid syscall number!\n");
        return -EINVAL;
    }
    sys_call_table = acquire_sys_call_table();
    printk(KERN_INFO "Loading mymod. sysnr=%d msg=%s\n", sysnr, msg);

    allow_write((unsigned long)sys_call_table);

    switch (sysnr) {
    case __NR_close:
        orig_close = (void*)sys_call_table[__NR_close];
        sys_call_table[__NR_close] = (unsigned long*)new_close;
        break;
    case __NR_dup:
        orig_dup = (void*)sys_call_table[__NR_dup];
        sys_call_table[__NR_dup] = (unsigned long*)new_dup;
        break;
    case __NR_mkdir:
        orig_mkdir = (void*)sys_call_table[__NR_mkdir];
        sys_call_table[__NR_mkdir] = (unsigned long*)new_mkdir;
        break;
    case __NR_chdir:
        orig_chdir = (void*)sys_call_table[__NR_chdir];
        sys_call_table[__NR_chdir] = (unsigned long*)new_chdir;
        break;
    }

    disallow_write((unsigned long)sys_call_table);
    printk(KERN_INFO "Module installed!\n");
    return 0;
}

void cleanup_module(void) {
    allow_write((unsigned long)sys_call_table);

    switch (sysnr) {
    case __NR_close:
        sys_call_table[__NR_close] = (unsigned long*)orig_close;
        break;
    case __NR_dup:
        sys_call_table[__NR_dup] = (unsigned long*)orig_dup;
        break;
    case __NR_mkdir:
        sys_call_table[__NR_mkdir] = (unsigned long*)orig_mkdir;
        break;
    case __NR_chdir:
        sys_call_table[__NR_chdir] = (unsigned long*)orig_chdir;
        break;
    }

    disallow_write((unsigned long)sys_call_table);

    printk(KERN_INFO "Restored original syscall. Waiting 3 seconds...\n");
    ssleep(3);
    printk(KERN_INFO "mymod unloaded.\n");
}
