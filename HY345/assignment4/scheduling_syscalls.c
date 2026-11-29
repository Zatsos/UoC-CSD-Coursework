#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/uaccess.h>  // For access_ok, copy_to_user, and copy_from_user
#include <linux/timekeeping.h>  // For ktime_get_ts64

// Define the d_params structure locally
struct d_params {
    long deadline_1;
    long deadline_2;
    long computation_time;
};

// Implementation of sys_set_scheduling_params
asmlinkage long sys_set_scheduling_params(long deadline_1, long deadline_2, long computation_time) {
    struct task_struct *current_task = current;

    // Validate input arguments
    if (deadline_1 >= deadline_2 || computation_time <= 0)
        return -EINVAL;

    if ((computation_time / 1000) > (deadline_2 - deadline_1))
        return -EINVAL;

    // Update the task_struct fields
    current_task->deadline_1 = deadline_1;
    current_task->deadline_2 = deadline_2;
    current_task->computation_time = computation_time;

    // Store the monotonic start time in seconds
    current_task->start_boottime = ktime_get_boottime_seconds();

    // Log information to the kernel log
    printk(KERN_INFO "George Zacharakis-4876: set_scheduling_params called by PID %d\n", current_task->pid);
    return 0;
}

// Implementation of sys_get_scheduling_params
asmlinkage long sys_get_scheduling_params(struct d_params __user *params) {
    struct task_struct *current_task = current;

    // Check for null pointer
    if (!params)
        return -EINVAL;

    // Verify that the user-space memory is writable
    if (!access_ok(VERIFY_WRITE, params, sizeof(struct d_params)))
        return -EFAULT;

    // Copy data from kernel space to user space
    if (copy_to_user(&params->deadline_1, &current_task->deadline_1, sizeof(long)) ||
        copy_to_user(&params->deadline_2, &current_task->deadline_2, sizeof(long)) ||
        copy_to_user(&params->computation_time, &current_task->computation_time, sizeof(long)))
        return -EFAULT;

    // Log information to the kernel log
    printk(KERN_INFO "George Zacharakis-4876: get_scheduling_params called by PID %d\n", current_task->pid);
    return 0;
}

// Implementation of sys_get_scheduling_score
asmlinkage long sys_get_scheduling_score(void) {
    struct task_struct *current_task = current;
    long D3, score;

    // Get the current monotonic time in seconds
    D3 = current_kernel_time();
    // Calculate the score based on deadlines
    if (D3 < current_task->deadline_1)
        score = 100;
    else if (D3 > current_task->deadline_2)
        score = 0;
    else
        score = ((current_task->deadline_2 - D3) * 100) /
                (current_task->deadline_2 - current_task->deadline_1);

    // Log information to the kernel log
    printk(KERN_INFO "George Zacharakis-4876: get_scheduling_score called by PID %d, Score: %ld\n", current_task->pid, score);
    return score;
}
