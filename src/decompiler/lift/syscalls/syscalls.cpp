#include "decompiler/lift/syscalls/syscalls.h"
#include "analysis/syscalls/linux/linux.h"
#include "base/strings/strings.h"

const decompiler::syscall_row decompiler::syscalls64 [ ] = {

	{ 0, { L"sys_read", 3 } }, { 1, { L"sys_write", 3 } }, { 2, { L"sys_open", 3 } }, { 3, { L"sys_close", 1 } },
	{ 4, { L"sys_stat", 2 } }, { 5, { L"sys_fstat", 2 } }, { 6, { L"sys_lstat", 2 } }, { 7, { L"sys_poll", 3 } },
	{ 8, { L"sys_lseek", 3 } }, { 9, { L"sys_mmap", 6 } }, { 10, { L"sys_mprotect", 3 } }, { 11, { L"sys_munmap", 2 } },
	{ 12, { L"sys_brk", 1 } }, { 13, { L"sys_rt_sigaction", 4 } }, { 14, { L"sys_rt_sigprocmask", 4 } }, { 15, { L"sys_rt_sigreturn", 0 } },
	{ 16, { L"sys_ioctl", 3 } }, { 17, { L"sys_pread64", 4 } }, { 18, { L"sys_pwrite64", 4 } }, { 19, { L"sys_readv", 3 } },
	{ 20, { L"sys_writev", 3 } }, { 21, { L"sys_access", 2 } }, { 22, { L"sys_pipe", 1 } }, { 23, { L"sys_select", 5 } },
	{ 24, { L"sys_sched_yield", 0 } }, { 25, { L"sys_mremap", 5 } }, { 26, { L"sys_msync", 3 } }, { 27, { L"sys_mincore", 3 } },
	{ 28, { L"sys_madvise", 3 } }, { 29, { L"sys_shmget", 3 } }, { 30, { L"sys_shmat", 3 } }, { 31, { L"sys_shmctl", 3 } },
	{ 32, { L"sys_dup", 1 } }, { 33, { L"sys_dup2", 2 } }, { 34, { L"sys_pause", 0 } }, { 35, { L"sys_nanosleep", 2 } },
	{ 36, { L"sys_getitimer", 2 } }, { 37, { L"sys_alarm", 1 } }, { 38, { L"sys_setitimer", 3 } }, { 39, { L"sys_getpid", 0 } },
	{ 40, { L"sys_sendfile", 4 } }, { 41, { L"sys_socket", 3 } }, { 42, { L"sys_connect", 3 } }, { 43, { L"sys_accept", 3 } },
	{ 44, { L"sys_sendto", 6 } }, { 45, { L"sys_recvfrom", 6 } }, { 46, { L"sys_sendmsg", 3 } }, { 47, { L"sys_recvmsg", 3 } },
	{ 48, { L"sys_shutdown", 2 } }, { 49, { L"sys_bind", 3 } }, { 50, { L"sys_listen", 2 } }, { 51, { L"sys_getsockname", 3 } },
	{ 52, { L"sys_getpeername", 3 } }, { 53, { L"sys_socketpair", 4 } }, { 54, { L"sys_setsockopt", 5 } }, { 55, { L"sys_getsockopt", 5 } },
	{ 56, { L"sys_clone", 5 } }, { 57, { L"sys_fork", 0 } }, { 58, { L"sys_vfork", 0 } }, { 59, { L"sys_execve", 3 } },
	{ 60, { L"sys_exit", 1 } }, { 61, { L"sys_wait4", 4 } }, { 62, { L"sys_kill", 2 } }, { 63, { L"sys_uname", 1 } },
	{ 64, { L"sys_semget", 3 } }, { 65, { L"sys_semop", 3 } }, { 66, { L"sys_semctl", 4 } }, { 67, { L"sys_shmdt", 1 } },
	{ 68, { L"sys_msgget", 2 } }, { 69, { L"sys_msgsnd", 4 } }, { 70, { L"sys_msgrcv", 5 } }, { 71, { L"sys_msgctl", 3 } },
	{ 72, { L"sys_fcntl", 3 } }, { 73, { L"sys_flock", 2 } }, { 74, { L"sys_fsync", 1 } }, { 75, { L"sys_fdatasync", 1 } },
	{ 76, { L"sys_truncate", 2 } }, { 77, { L"sys_ftruncate", 2 } }, { 78, { L"sys_getdents", 3 } }, { 79, { L"sys_getcwd", 2 } },
	{ 80, { L"sys_chdir", 1 } }, { 81, { L"sys_fchdir", 1 } }, { 82, { L"sys_rename", 2 } }, { 83, { L"sys_mkdir", 2 } },
	{ 84, { L"sys_rmdir", 1 } }, { 85, { L"sys_creat", 2 } }, { 86, { L"sys_link", 2 } }, { 87, { L"sys_unlink", 1 } },
	{ 88, { L"sys_symlink", 2 } }, { 89, { L"sys_readlink", 3 } }, { 90, { L"sys_chmod", 2 } }, { 91, { L"sys_fchmod", 2 } },
	{ 92, { L"sys_chown", 3 } }, { 93, { L"sys_fchown", 3 } }, { 94, { L"sys_lchown", 3 } }, { 95, { L"sys_umask", 1 } },
	{ 96, { L"sys_gettimeofday", 2 } }, { 97, { L"sys_getrlimit", 2 } }, { 98, { L"sys_getrusage", 2 } }, { 99, { L"sys_sysinfo", 1 } },
	{ 100, { L"sys_times", 1 } }, { 101, { L"sys_ptrace", 4 } }, { 102, { L"sys_getuid", 0 } }, { 103, { L"sys_syslog", 3 } },
	{ 104, { L"sys_getgid", 0 } }, { 105, { L"sys_setuid", 1 } }, { 106, { L"sys_setgid", 1 } }, { 107, { L"sys_geteuid", 0 } },
	{ 108, { L"sys_getegid", 0 } }, { 109, { L"sys_setpgid", 2 } }, { 110, { L"sys_getppid", 0 } }, { 111, { L"sys_getpgrp", 0 } },
	{ 112, { L"sys_setsid", 0 } }, { 113, { L"sys_setreuid", 2 } }, { 114, { L"sys_setregid", 2 } }, { 115, { L"sys_getgroups", 2 } },
	{ 116, { L"sys_setgroups", 2 } }, { 117, { L"sys_setresuid", 3 } }, { 118, { L"sys_getresuid", 3 } }, { 119, { L"sys_setresgid", 3 } },
	{ 120, { L"sys_getresgid", 3 } }, { 121, { L"sys_getpgid", 1 } }, { 122, { L"sys_setfsuid", 1 } }, { 123, { L"sys_setfsgid", 1 } },
	{ 124, { L"sys_getsid", 1 } }, { 125, { L"sys_capget", 2 } }, { 126, { L"sys_capset", 2 } }, { 127, { L"sys_rt_sigpending", 2 } },
	{ 128, { L"sys_rt_sigtimedwait", 4 } }, { 129, { L"sys_rt_sigqueueinfo", 3 } }, { 130, { L"sys_rt_sigsuspend", 2 } }, { 131, { L"sys_sigaltstack", 2 } },
	{ 132, { L"sys_utime", 2 } }, { 133, { L"sys_mknod", 3 } }, { 134, { L"sys_uselib", 1 } }, { 135, { L"sys_personality", 1 } },
	{ 136, { L"sys_ustat", 2 } }, { 137, { L"sys_statfs", 2 } }, { 138, { L"sys_fstatfs", 2 } }, { 139, { L"sys_sysfs", 3 } },
	{ 140, { L"sys_getpriority", 2 } }, { 141, { L"sys_setpriority", 3 } }, { 142, { L"sys_sched_setparam", 2 } }, { 143, { L"sys_sched_getparam", 2 } },
	{ 144, { L"sys_sched_setscheduler", 3 } }, { 145, { L"sys_sched_getscheduler", 1 } }, { 146, { L"sys_sched_get_priority_max", 1 } }, { 147, { L"sys_sched_get_priority_min", 1 } },
	{ 148, { L"sys_sched_rr_get_interval", 2 } }, { 149, { L"sys_mlock", 2 } }, { 150, { L"sys_munlock", 2 } }, { 151, { L"sys_mlockall", 1 } },
	{ 152, { L"sys_munlockall", 0 } }, { 153, { L"sys_vhangup", 0 } }, { 154, { L"sys_modify_ldt", 3 } }, { 155, { L"sys_pivot_root", 2 } },
	{ 156, { L"sys__sysctl", 1 } }, { 157, { L"sys_prctl", 5 } }, { 158, { L"sys_arch_prctl", 2 } }, { 159, { L"sys_adjtimex", 1 } },
	{ 160, { L"sys_setrlimit", 2 } }, { 161, { L"sys_chroot", 1 } }, { 162, { L"sys_sync", 0 } }, { 163, { L"sys_acct", 1 } },
	{ 164, { L"sys_settimeofday", 2 } }, { 165, { L"sys_mount", 5 } }, { 166, { L"sys_umount2", 2 } }, { 167, { L"sys_swapon", 2 } },
	{ 168, { L"sys_swapoff", 1 } }, { 169, { L"sys_reboot", 4 } }, { 170, { L"sys_sethostname", 2 } }, { 171, { L"sys_setdomainname", 2 } },
	{ 172, { L"sys_iopl", 1 } }, { 173, { L"sys_ioperm", 3 } }, { 174, { L"sys_create_module", 2 } }, { 175, { L"sys_init_module", 3 } },
	{ 176, { L"sys_delete_module", 2 } }, { 177, { L"sys_get_kernel_syms", 1 } }, { 178, { L"sys_query_module", 5 } }, { 179, { L"sys_quotactl", 4 } },
	{ 180, { L"sys_nfsservctl", 3 } }, { 181, { L"sys_getpmsg", 5 } }, { 182, { L"sys_putpmsg", 5 } }, { 183, { L"sys_afs_syscall", 5 } },
	{ 184, { L"sys_tuxcall", 3 } }, { 185, { L"sys_security", 3 } }, { 186, { L"sys_gettid", 0 } }, { 187, { L"sys_readahead", 3 } },
	{ 188, { L"sys_setxattr", 5 } }, { 189, { L"sys_lsetxattr", 5 } }, { 190, { L"sys_fsetxattr", 5 } }, { 191, { L"sys_getxattr", 4 } },
	{ 192, { L"sys_lgetxattr", 4 } }, { 193, { L"sys_fgetxattr", 4 } }, { 194, { L"sys_listxattr", 3 } }, { 195, { L"sys_llistxattr", 3 } },
	{ 196, { L"sys_flistxattr", 3 } }, { 197, { L"sys_removexattr", 2 } }, { 198, { L"sys_lremovexattr", 2 } }, { 199, { L"sys_fremovexattr", 2 } },
	{ 200, { L"sys_tkill", 2 } }, { 201, { L"sys_time", 1 } }, { 202, { L"sys_futex", 6 } }, { 203, { L"sys_sched_setaffinity", 3 } },
	{ 204, { L"sys_sched_getaffinity", 3 } }, { 205, { L"sys_set_thread_area", 1 } }, { 206, { L"sys_io_setup", 2 } }, { 207, { L"sys_io_destroy", 1 } },
	{ 208, { L"sys_io_getevents", 5 } }, { 209, { L"sys_io_submit", 3 } }, { 210, { L"sys_io_cancel", 3 } }, { 211, { L"sys_get_thread_area", 1 } },
	{ 212, { L"sys_lookup_dcookie", 3 } }, { 213, { L"sys_epoll_create", 1 } }, { 214, { L"sys_epoll_ctl_old", 4 } }, { 215, { L"sys_epoll_wait_old", 4 } },
	{ 216, { L"sys_remap_file_pages", 5 } }, { 217, { L"sys_getdents64", 3 } }, { 218, { L"sys_set_tid_address", 1 } }, { 219, { L"sys_restart_syscall", 0 } },
	{ 220, { L"sys_semtimedop", 4 } }, { 221, { L"sys_fadvise64", 4 } }, { 222, { L"sys_timer_create", 3 } }, { 223, { L"sys_timer_settime", 4 } },
	{ 224, { L"sys_timer_gettime", 2 } }, { 225, { L"sys_timer_getoverrun", 1 } }, { 226, { L"sys_timer_delete", 1 } }, { 227, { L"sys_clock_settime", 2 } },
	{ 228, { L"sys_clock_gettime", 2 } }, { 229, { L"sys_clock_getres", 2 } }, { 230, { L"sys_clock_nanosleep", 4 } }, { 231, { L"sys_exit_group", 1 } },
	{ 232, { L"sys_epoll_wait", 4 } }, { 233, { L"sys_epoll_ctl", 4 } }, { 234, { L"sys_tgkill", 3 } }, { 235, { L"sys_utimes", 2 } },
	{ 236, { L"sys_vserver", 5 } }, { 237, { L"sys_mbind", 6 } }, { 238, { L"sys_set_mempolicy", 3 } }, { 239, { L"sys_get_mempolicy", 5 } },
	{ 240, { L"sys_mq_open", 4 } }, { 241, { L"sys_mq_unlink", 1 } }, { 242, { L"sys_mq_timedsend", 5 } }, { 243, { L"sys_mq_timedreceive", 5 } },
	{ 244, { L"sys_mq_notify", 2 } }, { 245, { L"sys_mq_getsetattr", 3 } }, { 246, { L"sys_kexec_load", 4 } }, { 247, { L"sys_waitid", 5 } },
	{ 248, { L"sys_add_key", 5 } }, { 249, { L"sys_request_key", 4 } }, { 250, { L"sys_keyctl", 5 } }, { 251, { L"sys_ioprio_set", 3 } },
	{ 252, { L"sys_ioprio_get", 2 } }, { 253, { L"sys_inotify_init", 0 } }, { 254, { L"sys_inotify_add_watch", 3 } }, { 255, { L"sys_inotify_rm_watch", 2 } },
	{ 256, { L"sys_migrate_pages", 4 } }, { 257, { L"sys_openat", 4 } }, { 258, { L"sys_mkdirat", 3 } }, { 259, { L"sys_mknodat", 4 } },
	{ 260, { L"sys_fchownat", 5 } }, { 261, { L"sys_futimesat", 3 } }, { 262, { L"sys_newfstatat", 4 } }, { 263, { L"sys_unlinkat", 3 } },
	{ 264, { L"sys_renameat", 4 } }, { 265, { L"sys_linkat", 5 } }, { 266, { L"sys_symlinkat", 3 } }, { 267, { L"sys_readlinkat", 4 } },
	{ 268, { L"sys_fchmodat", 3 } }, { 269, { L"sys_faccessat", 3 } }, { 270, { L"sys_pselect6", 6 } }, { 271, { L"sys_ppoll", 5 } },
	{ 272, { L"sys_unshare", 1 } }, { 273, { L"sys_set_robust_list", 2 } }, { 274, { L"sys_get_robust_list", 3 } }, { 275, { L"sys_splice", 6 } },
	{ 276, { L"sys_tee", 4 } }, { 277, { L"sys_sync_file_range", 4 } }, { 278, { L"sys_vmsplice", 4 } }, { 279, { L"sys_move_pages", 6 } },
	{ 280, { L"sys_utimensat", 4 } }, { 281, { L"sys_epoll_pwait", 6 } }, { 282, { L"sys_signalfd", 3 } }, { 283, { L"sys_timerfd_create", 2 } },
	{ 284, { L"sys_eventfd", 1 } }, { 285, { L"sys_fallocate", 4 } }, { 286, { L"sys_timerfd_settime", 4 } }, { 287, { L"sys_timerfd_gettime", 2 } },
	{ 288, { L"sys_accept4", 4 } }, { 289, { L"sys_signalfd4", 4 } }, { 290, { L"sys_eventfd2", 2 } }, { 291, { L"sys_epoll_create1", 1 } },
	{ 292, { L"sys_dup3", 3 } }, { 293, { L"sys_pipe2", 2 } }, { 294, { L"sys_inotify_init1", 1 } }, { 295, { L"sys_preadv", 5 } },
	{ 296, { L"sys_pwritev", 5 } }, { 297, { L"sys_rt_tgsigqueueinfo", 4 } }, { 298, { L"sys_perf_event_open", 5 } }, { 299, { L"sys_recvmmsg", 5 } },
	{ 300, { L"sys_fanotify_init", 2 } }, { 301, { L"sys_fanotify_mark", 5 } }, { 302, { L"sys_prlimit64", 4 } }, { 303, { L"sys_name_to_handle_at", 5 } },
	{ 304, { L"sys_open_by_handle_at", 3 } }, { 305, { L"sys_clock_adjtime", 2 } }, { 306, { L"sys_syncfs", 1 } }, { 307, { L"sys_sendmmsg", 4 } },
	{ 308, { L"sys_setns", 2 } }, { 309, { L"sys_getcpu", 3 } }, { 310, { L"sys_process_vm_readv", 6 } }, { 311, { L"sys_process_vm_writev", 6 } },
	{ 312, { L"sys_kcmp", 5 } }, { 313, { L"sys_finit_module", 3 } }, { 314, { L"sys_sched_setattr", 3 } }, { 315, { L"sys_sched_getattr", 4 } },
	{ 316, { L"sys_renameat2", 5 } }, { 317, { L"sys_seccomp", 3 } }, { 318, { L"sys_getrandom", 3 } }, { 319, { L"sys_memfd_create", 2 } },
	{ 320, { L"sys_kexec_file_load", 5 } }, { 321, { L"sys_bpf", 3 } }, { 322, { L"sys_execveat", 5 } }, { 323, { L"sys_userfaultfd", 1 } },
	{ 324, { L"sys_membarrier", 3 } }, { 325, { L"sys_mlock2", 3 } }, { 326, { L"sys_copy_file_range", 6 } }, { 327, { L"sys_preadv2", 6 } },
	{ 328, { L"sys_pwritev2", 6 } }, { 329, { L"sys_pkey_mprotect", 4 } }, { 330, { L"sys_pkey_alloc", 2 } }, { 331, { L"sys_pkey_free", 1 } },
	{ 332, { L"sys_statx", 5 } }, { 333, { L"sys_io_pgetevents", 6 } }, { 334, { L"sys_rseq", 4 } },
	{ 424, { L"sys_pidfd_send_signal", 4 } }, { 425, { L"sys_io_uring_setup", 2 } }, { 426, { L"sys_io_uring_enter", 6 } }, { 427, { L"sys_io_uring_register", 4 } },
	{ 428, { L"sys_open_tree", 3 } }, { 429, { L"sys_move_mount", 5 } }, { 430, { L"sys_fsopen", 2 } }, { 431, { L"sys_fsconfig", 5 } },
	{ 432, { L"sys_fsmount", 3 } }, { 433, { L"sys_fspick", 3 } }, { 434, { L"sys_pidfd_open", 2 } }, { 435, { L"sys_clone3", 2 } },
	{ 436, { L"sys_close_range", 3 } }, { 437, { L"sys_openat2", 4 } }, { 438, { L"sys_pidfd_getfd", 3 } }, { 439, { L"sys_faccessat2", 4 } },
	{ 440, { L"sys_process_madvise", 5 } }, { 441, { L"sys_epoll_pwait2", 6 } }, { 442, { L"sys_mount_setattr", 5 } }, { 443, { L"sys_quotactl_fd", 4 } },
	{ 444, { L"sys_landlock_create_ruleset", 3 } }, { 445, { L"sys_landlock_add_rule", 4 } }, { 446, { L"sys_landlock_restrict_self", 2 } }, { 447, { L"sys_memfd_secret", 1 } },
	{ 448, { L"sys_process_mrelease", 2 } }, { 449, { L"sys_futex_waitv", 5 } }, { 450, { L"sys_set_mempolicy_home_node", 4 } }, { 451, { L"sys_cachestat", 4 } },
	{ 452, { L"sys_fchmodat2", 4 } }, { 453, { L"sys_map_shadow_stack", 3 } }, { 454, { L"sys_futex_wake", 4 } }, { 455, { L"sys_futex_wait", 6 } },
	{ 456, { L"sys_futex_requeue", 4 } }, { 457, { L"sys_statmount", 4 } }, { 458, { L"sys_listmount", 4 } }, { 459, { L"sys_lsm_get_self_attr", 4 } },
	{ 460, { L"sys_lsm_set_self_attr", 4 } }, { 461, { L"sys_lsm_list_modules", 3 } }, { 462, { L"sys_mseal", 3 } },

};

const int32_t decompiler::syscalls64_count = static_cast < int32_t > ( sizeof ( syscalls64 ) / sizeof ( syscalls64 [ 0 ] ) );

const decompiler::syscall_row decompiler::syscalls32 [ ] = {

	{ 0, { L"sys_restart_syscall", 0 } }, { 1, { L"sys_exit", 1 } }, { 2, { L"sys_fork", 0 } }, { 3, { L"sys_read", 3 } },
	{ 4, { L"sys_write", 3 } }, { 5, { L"sys_open", 3 } }, { 6, { L"sys_close", 1 } }, { 7, { L"sys_waitpid", 3 } },
	{ 8, { L"sys_creat", 2 } }, { 9, { L"sys_link", 2 } }, { 10, { L"sys_unlink", 1 } }, { 11, { L"sys_execve", 3 } },
	{ 12, { L"sys_chdir", 1 } }, { 13, { L"sys_time", 1 } }, { 14, { L"sys_mknod", 3 } }, { 15, { L"sys_chmod", 2 } },
	{ 16, { L"sys_lchown", 3 } }, { 18, { L"sys_oldstat", 2 } }, { 19, { L"sys_lseek", 3 } }, { 20, { L"sys_getpid", 0 } },
	{ 21, { L"sys_mount", 5 } }, { 22, { L"sys_umount", 1 } }, { 23, { L"sys_setuid", 1 } }, { 24, { L"sys_getuid", 0 } },
	{ 25, { L"sys_stime", 1 } }, { 26, { L"sys_ptrace", 4 } }, { 27, { L"sys_alarm", 1 } }, { 28, { L"sys_oldfstat", 2 } },
	{ 29, { L"sys_pause", 0 } }, { 30, { L"sys_utime", 2 } }, { 33, { L"sys_access", 2 } }, { 34, { L"sys_nice", 1 } },
	{ 36, { L"sys_sync", 0 } }, { 37, { L"sys_kill", 2 } }, { 38, { L"sys_rename", 2 } }, { 39, { L"sys_mkdir", 2 } },
	{ 40, { L"sys_rmdir", 1 } }, { 41, { L"sys_dup", 1 } }, { 42, { L"sys_pipe", 1 } }, { 43, { L"sys_times", 1 } },
	{ 45, { L"sys_brk", 1 } }, { 46, { L"sys_setgid", 1 } }, { 47, { L"sys_getgid", 0 } }, { 48, { L"sys_signal", 2 } },
	{ 49, { L"sys_geteuid", 0 } }, { 50, { L"sys_getegid", 0 } }, { 51, { L"sys_acct", 1 } }, { 52, { L"sys_umount2", 2 } },
	{ 54, { L"sys_ioctl", 3 } }, { 55, { L"sys_fcntl", 3 } }, { 57, { L"sys_setpgid", 2 } }, { 59, { L"sys_oldolduname", 1 } },
	{ 60, { L"sys_umask", 1 } }, { 61, { L"sys_chroot", 1 } }, { 62, { L"sys_ustat", 2 } }, { 63, { L"sys_dup2", 2 } },
	{ 64, { L"sys_getppid", 0 } }, { 65, { L"sys_getpgrp", 0 } }, { 66, { L"sys_setsid", 0 } }, { 67, { L"sys_sigaction", 3 } },
	{ 68, { L"sys_sgetmask", 0 } }, { 69, { L"sys_ssetmask", 1 } }, { 70, { L"sys_setreuid", 2 } }, { 71, { L"sys_setregid", 2 } },
	{ 72, { L"sys_sigsuspend", 3 } }, { 73, { L"sys_sigpending", 1 } }, { 74, { L"sys_sethostname", 2 } }, { 75, { L"sys_setrlimit", 2 } },
	{ 76, { L"sys_getrlimit", 2 } }, { 77, { L"sys_getrusage", 2 } }, { 78, { L"sys_gettimeofday", 2 } }, { 79, { L"sys_settimeofday", 2 } },
	{ 80, { L"sys_getgroups", 2 } }, { 81, { L"sys_setgroups", 2 } }, { 82, { L"sys_select", 1 } }, { 83, { L"sys_symlink", 2 } },
	{ 84, { L"sys_oldlstat", 2 } }, { 85, { L"sys_readlink", 3 } }, { 86, { L"sys_uselib", 1 } }, { 87, { L"sys_swapon", 2 } },
	{ 88, { L"sys_reboot", 4 } }, { 89, { L"sys_readdir", 3 } }, { 90, { L"sys_mmap", 1 } }, { 91, { L"sys_munmap", 2 } },
	{ 92, { L"sys_truncate", 2 } }, { 93, { L"sys_ftruncate", 2 } }, { 94, { L"sys_fchmod", 2 } }, { 95, { L"sys_fchown", 3 } },
	{ 96, { L"sys_getpriority", 2 } }, { 97, { L"sys_setpriority", 3 } }, { 99, { L"sys_statfs", 2 } }, { 100, { L"sys_fstatfs", 2 } },
	{ 101, { L"sys_ioperm", 3 } }, { 102, { L"sys_socketcall", 2 } }, { 103, { L"sys_syslog", 3 } }, { 104, { L"sys_setitimer", 3 } },
	{ 105, { L"sys_getitimer", 2 } }, { 106, { L"sys_stat", 2 } }, { 107, { L"sys_lstat", 2 } }, { 108, { L"sys_fstat", 2 } },
	{ 109, { L"sys_olduname", 1 } }, { 110, { L"sys_iopl", 1 } }, { 111, { L"sys_vhangup", 0 } }, { 113, { L"sys_vm86old", 1 } },
	{ 114, { L"sys_wait4", 4 } }, { 115, { L"sys_swapoff", 1 } }, { 116, { L"sys_sysinfo", 1 } }, { 117, { L"sys_ipc", 6 } },
	{ 118, { L"sys_fsync", 1 } }, { 119, { L"sys_sigreturn", 0 } }, { 120, { L"sys_clone", 5 } }, { 121, { L"sys_setdomainname", 2 } },
	{ 122, { L"sys_uname", 1 } }, { 123, { L"sys_modify_ldt", 3 } }, { 124, { L"sys_adjtimex", 1 } }, { 125, { L"sys_mprotect", 3 } },
	{ 126, { L"sys_sigprocmask", 3 } }, { 128, { L"sys_init_module", 3 } }, { 129, { L"sys_delete_module", 2 } }, { 131, { L"sys_quotactl", 4 } },
	{ 132, { L"sys_getpgid", 1 } }, { 133, { L"sys_fchdir", 1 } }, { 134, { L"sys_bdflush", 2 } }, { 135, { L"sys_sysfs", 3 } },
	{ 136, { L"sys_personality", 1 } }, { 138, { L"sys_setfsuid", 1 } }, { 139, { L"sys_setfsgid", 1 } }, { 140, { L"sys__llseek", 5 } },
	{ 141, { L"sys_getdents", 3 } }, { 142, { L"sys__newselect", 5 } }, { 143, { L"sys_flock", 2 } }, { 144, { L"sys_msync", 3 } },
	{ 145, { L"sys_readv", 3 } }, { 146, { L"sys_writev", 3 } }, { 147, { L"sys_getsid", 1 } }, { 148, { L"sys_fdatasync", 1 } },
	{ 149, { L"sys__sysctl", 1 } }, { 150, { L"sys_mlock", 2 } }, { 151, { L"sys_munlock", 2 } }, { 152, { L"sys_mlockall", 1 } },
	{ 153, { L"sys_munlockall", 0 } }, { 154, { L"sys_sched_setparam", 2 } }, { 155, { L"sys_sched_getparam", 2 } }, { 156, { L"sys_sched_setscheduler", 3 } },
	{ 157, { L"sys_sched_getscheduler", 1 } }, { 158, { L"sys_sched_yield", 0 } }, { 159, { L"sys_sched_get_priority_max", 1 } }, { 160, { L"sys_sched_get_priority_min", 1 } },
	{ 161, { L"sys_sched_rr_get_interval", 2 } }, { 162, { L"sys_nanosleep", 2 } }, { 163, { L"sys_mremap", 5 } }, { 164, { L"sys_setresuid", 3 } },
	{ 165, { L"sys_getresuid", 3 } }, { 166, { L"sys_vm86", 2 } }, { 168, { L"sys_poll", 3 } }, { 170, { L"sys_setresgid", 3 } },
	{ 171, { L"sys_getresgid", 3 } }, { 172, { L"sys_prctl", 5 } }, { 173, { L"sys_rt_sigreturn", 0 } }, { 174, { L"sys_rt_sigaction", 4 } },
	{ 175, { L"sys_rt_sigprocmask", 4 } }, { 176, { L"sys_rt_sigpending", 2 } }, { 177, { L"sys_rt_sigtimedwait", 4 } }, { 178, { L"sys_rt_sigqueueinfo", 3 } },
	{ 179, { L"sys_rt_sigsuspend", 2 } }, { 180, { L"sys_pread64", 5 } }, { 181, { L"sys_pwrite64", 5 } }, { 182, { L"sys_chown", 3 } },
	{ 183, { L"sys_getcwd", 2 } }, { 184, { L"sys_capget", 2 } }, { 185, { L"sys_capset", 2 } }, { 186, { L"sys_sigaltstack", 2 } },
	{ 187, { L"sys_sendfile", 4 } }, { 190, { L"sys_vfork", 0 } }, { 191, { L"sys_ugetrlimit", 2 } }, { 192, { L"sys_mmap2", 6 } },
	{ 193, { L"sys_truncate64", 3 } }, { 194, { L"sys_ftruncate64", 3 } }, { 195, { L"sys_stat64", 2 } }, { 196, { L"sys_lstat64", 2 } },
	{ 197, { L"sys_fstat64", 2 } }, { 198, { L"sys_lchown32", 3 } }, { 199, { L"sys_getuid32", 0 } }, { 200, { L"sys_getgid32", 0 } },
	{ 201, { L"sys_geteuid32", 0 } }, { 202, { L"sys_getegid32", 0 } }, { 203, { L"sys_setreuid32", 2 } }, { 204, { L"sys_setregid32", 2 } },
	{ 205, { L"sys_getgroups32", 2 } }, { 206, { L"sys_setgroups32", 2 } }, { 207, { L"sys_fchown32", 3 } }, { 208, { L"sys_setresuid32", 3 } },
	{ 209, { L"sys_getresuid32", 3 } }, { 210, { L"sys_setresgid32", 3 } }, { 211, { L"sys_getresgid32", 3 } }, { 212, { L"sys_chown32", 3 } },
	{ 213, { L"sys_setuid32", 1 } }, { 214, { L"sys_setgid32", 1 } }, { 215, { L"sys_setfsuid32", 1 } }, { 216, { L"sys_setfsgid32", 1 } },
	{ 217, { L"sys_pivot_root", 2 } }, { 218, { L"sys_mincore", 3 } }, { 219, { L"sys_madvise", 3 } }, { 220, { L"sys_getdents64", 3 } },
	{ 221, { L"sys_fcntl64", 3 } }, { 224, { L"sys_gettid", 0 } }, { 225, { L"sys_readahead", 4 } }, { 226, { L"sys_setxattr", 5 } },
	{ 227, { L"sys_lsetxattr", 5 } }, { 228, { L"sys_fsetxattr", 5 } }, { 229, { L"sys_getxattr", 4 } }, { 230, { L"sys_lgetxattr", 4 } },
	{ 231, { L"sys_fgetxattr", 4 } }, { 232, { L"sys_listxattr", 3 } }, { 233, { L"sys_llistxattr", 3 } }, { 234, { L"sys_flistxattr", 3 } },
	{ 235, { L"sys_removexattr", 2 } }, { 236, { L"sys_lremovexattr", 2 } }, { 237, { L"sys_fremovexattr", 2 } }, { 238, { L"sys_tkill", 2 } },
	{ 239, { L"sys_sendfile64", 4 } }, { 240, { L"sys_futex", 6 } }, { 241, { L"sys_sched_setaffinity", 3 } }, { 242, { L"sys_sched_getaffinity", 3 } },
	{ 243, { L"sys_set_thread_area", 1 } }, { 244, { L"sys_get_thread_area", 1 } }, { 245, { L"sys_io_setup", 2 } }, { 246, { L"sys_io_destroy", 1 } },
	{ 247, { L"sys_io_getevents", 5 } }, { 248, { L"sys_io_submit", 3 } }, { 249, { L"sys_io_cancel", 3 } }, { 250, { L"sys_fadvise64", 5 } },
	{ 252, { L"sys_exit_group", 1 } }, { 253, { L"sys_lookup_dcookie", 4 } }, { 254, { L"sys_epoll_create", 1 } }, { 255, { L"sys_epoll_ctl", 4 } },
	{ 256, { L"sys_epoll_wait", 4 } }, { 257, { L"sys_remap_file_pages", 5 } }, { 258, { L"sys_set_tid_address", 1 } }, { 259, { L"sys_timer_create", 3 } },
	{ 260, { L"sys_timer_settime", 4 } }, { 261, { L"sys_timer_gettime", 2 } }, { 262, { L"sys_timer_getoverrun", 1 } }, { 263, { L"sys_timer_delete", 1 } },
	{ 264, { L"sys_clock_settime", 2 } }, { 265, { L"sys_clock_gettime", 2 } }, { 266, { L"sys_clock_getres", 2 } }, { 267, { L"sys_clock_nanosleep", 4 } },
	{ 268, { L"sys_statfs64", 3 } }, { 269, { L"sys_fstatfs64", 3 } }, { 270, { L"sys_tgkill", 3 } }, { 271, { L"sys_utimes", 2 } },
	{ 272, { L"sys_fadvise64_64", 6 } }, { 274, { L"sys_mbind", 6 } }, { 275, { L"sys_get_mempolicy", 5 } }, { 276, { L"sys_set_mempolicy", 3 } },
	{ 277, { L"sys_mq_open", 4 } }, { 278, { L"sys_mq_unlink", 1 } }, { 279, { L"sys_mq_timedsend", 5 } }, { 280, { L"sys_mq_timedreceive", 5 } },
	{ 281, { L"sys_mq_notify", 2 } }, { 282, { L"sys_mq_getsetattr", 3 } }, { 283, { L"sys_kexec_load", 4 } }, { 284, { L"sys_waitid", 5 } },
	{ 286, { L"sys_add_key", 5 } }, { 287, { L"sys_request_key", 4 } }, { 288, { L"sys_keyctl", 5 } }, { 289, { L"sys_ioprio_set", 3 } },
	{ 290, { L"sys_ioprio_get", 2 } }, { 291, { L"sys_inotify_init", 0 } }, { 292, { L"sys_inotify_add_watch", 3 } }, { 293, { L"sys_inotify_rm_watch", 2 } },
	{ 294, { L"sys_migrate_pages", 4 } }, { 295, { L"sys_openat", 4 } }, { 296, { L"sys_mkdirat", 3 } }, { 297, { L"sys_mknodat", 4 } },
	{ 298, { L"sys_fchownat", 5 } }, { 299, { L"sys_futimesat", 3 } }, { 300, { L"sys_fstatat64", 4 } }, { 301, { L"sys_unlinkat", 3 } },
	{ 302, { L"sys_renameat", 4 } }, { 303, { L"sys_linkat", 5 } }, { 304, { L"sys_symlinkat", 3 } }, { 305, { L"sys_readlinkat", 4 } },
	{ 306, { L"sys_fchmodat", 3 } }, { 307, { L"sys_faccessat", 3 } }, { 308, { L"sys_pselect6", 6 } }, { 309, { L"sys_ppoll", 5 } },
	{ 310, { L"sys_unshare", 1 } }, { 311, { L"sys_set_robust_list", 2 } }, { 312, { L"sys_get_robust_list", 3 } }, { 313, { L"sys_splice", 6 } },
	{ 314, { L"sys_sync_file_range", 6 } }, { 315, { L"sys_tee", 4 } }, { 316, { L"sys_vmsplice", 4 } }, { 317, { L"sys_move_pages", 6 } },
	{ 318, { L"sys_getcpu", 3 } }, { 319, { L"sys_epoll_pwait", 6 } }, { 320, { L"sys_utimensat", 4 } }, { 321, { L"sys_signalfd", 3 } },
	{ 322, { L"sys_timerfd_create", 2 } }, { 323, { L"sys_eventfd", 1 } }, { 324, { L"sys_fallocate", 6 } }, { 325, { L"sys_timerfd_settime", 4 } },
	{ 326, { L"sys_timerfd_gettime", 2 } }, { 327, { L"sys_signalfd4", 4 } }, { 328, { L"sys_eventfd2", 2 } }, { 329, { L"sys_epoll_create1", 1 } },
	{ 330, { L"sys_dup3", 3 } }, { 331, { L"sys_pipe2", 2 } }, { 332, { L"sys_inotify_init1", 1 } }, { 333, { L"sys_preadv", 5 } },
	{ 334, { L"sys_pwritev", 5 } }, { 335, { L"sys_rt_tgsigqueueinfo", 4 } }, { 336, { L"sys_perf_event_open", 5 } }, { 337, { L"sys_recvmmsg", 5 } },
	{ 338, { L"sys_fanotify_init", 2 } }, { 339, { L"sys_fanotify_mark", 6 } }, { 340, { L"sys_prlimit64", 4 } }, { 341, { L"sys_name_to_handle_at", 5 } },
	{ 342, { L"sys_open_by_handle_at", 3 } }, { 343, { L"sys_clock_adjtime", 2 } }, { 344, { L"sys_syncfs", 1 } }, { 345, { L"sys_sendmmsg", 4 } },
	{ 346, { L"sys_setns", 2 } }, { 347, { L"sys_process_vm_readv", 6 } }, { 348, { L"sys_process_vm_writev", 6 } }, { 349, { L"sys_kcmp", 5 } },
	{ 350, { L"sys_finit_module", 3 } }, { 351, { L"sys_sched_setattr", 3 } }, { 352, { L"sys_sched_getattr", 4 } }, { 353, { L"sys_renameat2", 5 } },
	{ 354, { L"sys_seccomp", 3 } }, { 355, { L"sys_getrandom", 3 } }, { 356, { L"sys_memfd_create", 2 } }, { 357, { L"sys_bpf", 3 } },
	{ 358, { L"sys_execveat", 5 } }, { 359, { L"sys_socket", 3 } }, { 360, { L"sys_socketpair", 4 } }, { 361, { L"sys_bind", 3 } },
	{ 362, { L"sys_connect", 3 } }, { 363, { L"sys_listen", 2 } }, { 364, { L"sys_accept4", 4 } }, { 365, { L"sys_getsockopt", 5 } },
	{ 366, { L"sys_setsockopt", 5 } }, { 367, { L"sys_getsockname", 3 } }, { 368, { L"sys_getpeername", 3 } }, { 369, { L"sys_sendto", 6 } },
	{ 370, { L"sys_sendmsg", 3 } }, { 371, { L"sys_recvfrom", 6 } }, { 372, { L"sys_recvmsg", 3 } }, { 373, { L"sys_shutdown", 2 } },
	{ 374, { L"sys_userfaultfd", 1 } }, { 375, { L"sys_membarrier", 2 } }, { 376, { L"sys_mlock2", 3 } }, { 377, { L"sys_copy_file_range", 6 } },
	{ 378, { L"sys_preadv2", 6 } }, { 379, { L"sys_pwritev2", 6 } }, { 380, { L"sys_pkey_mprotect", 4 } }, { 381, { L"sys_pkey_alloc", 2 } },
	{ 382, { L"sys_pkey_free", 1 } }, { 383, { L"sys_statx", 5 } }, { 384, { L"sys_arch_prctl", 2 } }, { 385, { L"sys_io_pgetevents", 6 } },
	{ 386, { L"sys_rseq", 4 } }, { 403, { L"sys_clock_gettime64", 2 } }, { 404, { L"sys_clock_settime64", 2 } }, { 406, { L"sys_clock_getres_time64", 2 } },
	{ 407, { L"sys_clock_nanosleep_time64", 4 } }, { 412, { L"sys_utimensat_time64", 4 } }, { 413, { L"sys_pselect6_time64", 6 } }, { 414, { L"sys_ppoll_time64", 5 } },
	{ 422, { L"sys_futex_time64", 6 } }, { 424, { L"sys_pidfd_send_signal", 4 } }, { 425, { L"sys_io_uring_setup", 2 } }, { 426, { L"sys_io_uring_enter", 6 } },
	{ 427, { L"sys_io_uring_register", 4 } }, { 434, { L"sys_pidfd_open", 2 } }, { 435, { L"sys_clone3", 2 } }, { 436, { L"sys_close_range", 3 } },
	{ 437, { L"sys_openat2", 4 } }, { 439, { L"sys_faccessat2", 4 } }, { 462, { L"sys_mseal", 3 } },

};

const int32_t decompiler::syscalls32_count = static_cast < int32_t > ( sizeof ( syscalls32 ) / sizeof ( syscalls32 [ 0 ] ) );

const decompiler::syscall_row decompiler::syscalls_arm64 [ ] = {

	{ 0, { L"sys_io_setup", 2 } }, { 1, { L"sys_io_destroy", 1 } }, { 2, { L"sys_io_submit", 3 } }, { 3, { L"sys_io_cancel", 3 } },
	{ 4, { L"sys_io_getevents", 5 } }, { 5, { L"sys_setxattr", 5 } }, { 6, { L"sys_lsetxattr", 5 } }, { 7, { L"sys_fsetxattr", 5 } },
	{ 8, { L"sys_getxattr", 4 } }, { 9, { L"sys_lgetxattr", 4 } }, { 10, { L"sys_fgetxattr", 4 } }, { 11, { L"sys_listxattr", 3 } },
	{ 12, { L"sys_llistxattr", 3 } }, { 13, { L"sys_flistxattr", 3 } }, { 14, { L"sys_removexattr", 2 } }, { 15, { L"sys_lremovexattr", 2 } },
	{ 16, { L"sys_fremovexattr", 2 } }, { 17, { L"sys_getcwd", 2 } }, { 18, { L"sys_lookup_dcookie", 3 } }, { 19, { L"sys_eventfd2", 2 } },
	{ 20, { L"sys_epoll_create1", 1 } }, { 21, { L"sys_epoll_ctl", 4 } }, { 22, { L"sys_epoll_pwait", 6 } }, { 23, { L"sys_dup", 1 } },
	{ 24, { L"sys_dup3", 3 } }, { 25, { L"sys_fcntl", 3 } }, { 26, { L"sys_inotify_init1", 1 } }, { 27, { L"sys_inotify_add_watch", 3 } },
	{ 28, { L"sys_inotify_rm_watch", 2 } }, { 29, { L"sys_ioctl", 3 } }, { 30, { L"sys_ioprio_set", 3 } }, { 31, { L"sys_ioprio_get", 2 } },
	{ 32, { L"sys_flock", 2 } }, { 33, { L"sys_mknodat", 4 } }, { 34, { L"sys_mkdirat", 3 } }, { 35, { L"sys_unlinkat", 3 } },
	{ 36, { L"sys_symlinkat", 3 } }, { 37, { L"sys_linkat", 5 } }, { 38, { L"sys_renameat", 4 } }, { 39, { L"sys_umount2", 2 } },
	{ 40, { L"sys_mount", 5 } }, { 41, { L"sys_pivot_root", 2 } }, { 42, { L"sys_nfsservctl", 3 } }, { 43, { L"sys_statfs", 2 } },
	{ 44, { L"sys_fstatfs", 2 } }, { 45, { L"sys_truncate", 2 } }, { 46, { L"sys_ftruncate", 2 } }, { 47, { L"sys_fallocate", 4 } },
	{ 48, { L"sys_faccessat", 3 } }, { 49, { L"sys_chdir", 1 } }, { 50, { L"sys_fchdir", 1 } }, { 51, { L"sys_chroot", 1 } },
	{ 52, { L"sys_fchmod", 2 } }, { 53, { L"sys_fchmodat", 3 } }, { 54, { L"sys_fchownat", 5 } }, { 55, { L"sys_fchown", 3 } },
	{ 56, { L"sys_openat", 4 } }, { 57, { L"sys_close", 1 } }, { 58, { L"sys_vhangup", 0 } }, { 59, { L"sys_pipe2", 2 } },
	{ 60, { L"sys_quotactl", 4 } }, { 61, { L"sys_getdents64", 3 } }, { 62, { L"sys_lseek", 3 } }, { 63, { L"sys_read", 3 } },
	{ 64, { L"sys_write", 3 } }, { 65, { L"sys_readv", 3 } }, { 66, { L"sys_writev", 3 } }, { 67, { L"sys_pread64", 4 } },
	{ 68, { L"sys_pwrite64", 4 } }, { 69, { L"sys_preadv", 5 } }, { 70, { L"sys_pwritev", 5 } }, { 71, { L"sys_sendfile", 4 } },
	{ 72, { L"sys_pselect6", 6 } }, { 73, { L"sys_ppoll", 5 } }, { 74, { L"sys_signalfd4", 4 } }, { 75, { L"sys_vmsplice", 4 } },
	{ 76, { L"sys_splice", 6 } }, { 77, { L"sys_tee", 4 } }, { 78, { L"sys_readlinkat", 4 } }, { 79, { L"sys_newfstatat", 4 } },
	{ 80, { L"sys_fstat", 2 } }, { 81, { L"sys_sync", 0 } }, { 82, { L"sys_fsync", 1 } }, { 83, { L"sys_fdatasync", 1 } },
	{ 84, { L"sys_sync_file_range", 4 } }, { 85, { L"sys_timerfd_create", 2 } }, { 86, { L"sys_timerfd_settime", 4 } }, { 87, { L"sys_timerfd_gettime", 2 } },
	{ 88, { L"sys_utimensat", 4 } }, { 89, { L"sys_acct", 1 } }, { 90, { L"sys_capget", 2 } }, { 91, { L"sys_capset", 2 } },
	{ 92, { L"sys_personality", 1 } }, { 93, { L"sys_exit", 1 } }, { 94, { L"sys_exit_group", 1 } }, { 95, { L"sys_waitid", 5 } },
	{ 96, { L"sys_set_tid_address", 1 } }, { 97, { L"sys_unshare", 1 } }, { 98, { L"sys_futex", 6 } }, { 99, { L"sys_set_robust_list", 2 } },
	{ 100, { L"sys_get_robust_list", 3 } }, { 101, { L"sys_nanosleep", 2 } }, { 102, { L"sys_getitimer", 2 } }, { 103, { L"sys_setitimer", 3 } },
	{ 104, { L"sys_kexec_load", 4 } }, { 105, { L"sys_init_module", 3 } }, { 106, { L"sys_delete_module", 2 } }, { 107, { L"sys_timer_create", 3 } },
	{ 108, { L"sys_timer_gettime", 2 } }, { 109, { L"sys_timer_getoverrun", 1 } }, { 110, { L"sys_timer_settime", 4 } }, { 111, { L"sys_timer_delete", 1 } },
	{ 112, { L"sys_clock_settime", 2 } }, { 113, { L"sys_clock_gettime", 2 } }, { 114, { L"sys_clock_getres", 2 } }, { 115, { L"sys_clock_nanosleep", 4 } },
	{ 116, { L"sys_syslog", 3 } }, { 117, { L"sys_ptrace", 4 } }, { 118, { L"sys_sched_setparam", 2 } }, { 119, { L"sys_sched_setscheduler", 3 } },
	{ 120, { L"sys_sched_getscheduler", 1 } }, { 121, { L"sys_sched_getparam", 2 } }, { 122, { L"sys_sched_setaffinity", 3 } }, { 123, { L"sys_sched_getaffinity", 3 } },
	{ 124, { L"sys_sched_yield", 0 } }, { 125, { L"sys_sched_get_priority_max", 1 } }, { 126, { L"sys_sched_get_priority_min", 1 } }, { 127, { L"sys_sched_rr_get_interval", 2 } },
	{ 128, { L"sys_restart_syscall", 0 } }, { 129, { L"sys_kill", 2 } }, { 130, { L"sys_tkill", 2 } }, { 131, { L"sys_tgkill", 3 } },
	{ 132, { L"sys_sigaltstack", 2 } }, { 133, { L"sys_rt_sigsuspend", 2 } }, { 134, { L"sys_rt_sigaction", 4 } }, { 135, { L"sys_rt_sigprocmask", 4 } },
	{ 136, { L"sys_rt_sigpending", 2 } }, { 137, { L"sys_rt_sigtimedwait", 4 } }, { 138, { L"sys_rt_sigqueueinfo", 3 } }, { 139, { L"sys_rt_sigreturn", 0 } },
	{ 140, { L"sys_setpriority", 3 } }, { 141, { L"sys_getpriority", 2 } }, { 142, { L"sys_reboot", 4 } }, { 143, { L"sys_setregid", 2 } },
	{ 144, { L"sys_setgid", 1 } }, { 145, { L"sys_setreuid", 2 } }, { 146, { L"sys_setuid", 1 } }, { 147, { L"sys_setresuid", 3 } },
	{ 148, { L"sys_getresuid", 3 } }, { 149, { L"sys_setresgid", 3 } }, { 150, { L"sys_getresgid", 3 } }, { 151, { L"sys_setfsuid", 1 } },
	{ 152, { L"sys_setfsgid", 1 } }, { 153, { L"sys_times", 1 } }, { 154, { L"sys_setpgid", 2 } }, { 155, { L"sys_getpgid", 1 } },
	{ 156, { L"sys_getsid", 1 } }, { 157, { L"sys_setsid", 0 } }, { 158, { L"sys_getgroups", 2 } }, { 159, { L"sys_setgroups", 2 } },
	{ 160, { L"sys_uname", 1 } }, { 161, { L"sys_sethostname", 2 } }, { 162, { L"sys_setdomainname", 2 } }, { 163, { L"sys_getrlimit", 2 } },
	{ 164, { L"sys_setrlimit", 2 } }, { 165, { L"sys_getrusage", 2 } }, { 166, { L"sys_umask", 1 } }, { 167, { L"sys_prctl", 5 } },
	{ 168, { L"sys_getcpu", 3 } }, { 169, { L"sys_gettimeofday", 2 } }, { 170, { L"sys_settimeofday", 2 } }, { 171, { L"sys_adjtimex", 1 } },
	{ 172, { L"sys_getpid", 0 } }, { 173, { L"sys_getppid", 0 } }, { 174, { L"sys_getuid", 0 } }, { 175, { L"sys_geteuid", 0 } },
	{ 176, { L"sys_getgid", 0 } }, { 177, { L"sys_getegid", 0 } }, { 178, { L"sys_gettid", 0 } }, { 179, { L"sys_sysinfo", 1 } },
	{ 180, { L"sys_mq_open", 4 } }, { 181, { L"sys_mq_unlink", 1 } }, { 182, { L"sys_mq_timedsend", 5 } }, { 183, { L"sys_mq_timedreceive", 5 } },
	{ 184, { L"sys_mq_notify", 2 } }, { 185, { L"sys_mq_getsetattr", 3 } }, { 186, { L"sys_msgget", 2 } }, { 187, { L"sys_msgctl", 3 } },
	{ 188, { L"sys_msgrcv", 5 } }, { 189, { L"sys_msgsnd", 4 } }, { 190, { L"sys_semget", 3 } }, { 191, { L"sys_semctl", 4 } },
	{ 192, { L"sys_semtimedop", 4 } }, { 193, { L"sys_semop", 3 } }, { 194, { L"sys_shmget", 3 } }, { 195, { L"sys_shmctl", 3 } },
	{ 196, { L"sys_shmat", 3 } }, { 197, { L"sys_shmdt", 1 } }, { 198, { L"sys_socket", 3 } }, { 199, { L"sys_socketpair", 4 } },
	{ 200, { L"sys_bind", 3 } }, { 201, { L"sys_listen", 2 } }, { 202, { L"sys_accept", 3 } }, { 203, { L"sys_connect", 3 } },
	{ 204, { L"sys_getsockname", 3 } }, { 205, { L"sys_getpeername", 3 } }, { 206, { L"sys_sendto", 6 } }, { 207, { L"sys_recvfrom", 6 } },
	{ 208, { L"sys_setsockopt", 5 } }, { 209, { L"sys_getsockopt", 5 } }, { 210, { L"sys_shutdown", 2 } }, { 211, { L"sys_sendmsg", 3 } },
	{ 212, { L"sys_recvmsg", 3 } }, { 213, { L"sys_readahead", 3 } }, { 214, { L"sys_brk", 1 } }, { 215, { L"sys_munmap", 2 } },
	{ 216, { L"sys_mremap", 5 } }, { 217, { L"sys_add_key", 5 } }, { 218, { L"sys_request_key", 4 } }, { 219, { L"sys_keyctl", 5 } },
	{ 220, { L"sys_clone", 5 } }, { 221, { L"sys_execve", 3 } }, { 222, { L"sys_mmap", 6 } }, { 223, { L"sys_fadvise64", 4 } },
	{ 224, { L"sys_swapon", 2 } }, { 225, { L"sys_swapoff", 1 } }, { 226, { L"sys_mprotect", 3 } }, { 227, { L"sys_msync", 3 } },
	{ 228, { L"sys_mlock", 2 } }, { 229, { L"sys_munlock", 2 } }, { 230, { L"sys_mlockall", 1 } }, { 231, { L"sys_munlockall", 0 } },
	{ 232, { L"sys_mincore", 3 } }, { 233, { L"sys_madvise", 3 } }, { 234, { L"sys_remap_file_pages", 5 } }, { 235, { L"sys_mbind", 6 } },
	{ 236, { L"sys_get_mempolicy", 5 } }, { 237, { L"sys_set_mempolicy", 3 } }, { 238, { L"sys_migrate_pages", 4 } }, { 239, { L"sys_move_pages", 6 } },
	{ 240, { L"sys_rt_tgsigqueueinfo", 4 } }, { 241, { L"sys_perf_event_open", 5 } }, { 242, { L"sys_accept4", 4 } }, { 243, { L"sys_recvmmsg", 5 } },
	{ 260, { L"sys_wait4", 4 } }, { 261, { L"sys_prlimit64", 4 } }, { 262, { L"sys_fanotify_init", 2 } }, { 263, { L"sys_fanotify_mark", 5 } },
	{ 264, { L"sys_name_to_handle_at", 5 } }, { 265, { L"sys_open_by_handle_at", 3 } }, { 266, { L"sys_clock_adjtime", 2 } }, { 267, { L"sys_syncfs", 1 } },
	{ 268, { L"sys_setns", 2 } }, { 269, { L"sys_sendmmsg", 4 } }, { 270, { L"sys_process_vm_readv", 6 } }, { 271, { L"sys_process_vm_writev", 6 } },
	{ 272, { L"sys_kcmp", 5 } }, { 273, { L"sys_finit_module", 3 } }, { 274, { L"sys_sched_setattr", 3 } }, { 275, { L"sys_sched_getattr", 4 } },
	{ 276, { L"sys_renameat2", 5 } }, { 277, { L"sys_seccomp", 3 } }, { 278, { L"sys_getrandom", 3 } }, { 279, { L"sys_memfd_create", 2 } },
	{ 280, { L"sys_bpf", 3 } }, { 281, { L"sys_execveat", 5 } }, { 282, { L"sys_userfaultfd", 1 } }, { 283, { L"sys_membarrier", 2 } },
	{ 284, { L"sys_mlock2", 3 } }, { 285, { L"sys_copy_file_range", 6 } }, { 286, { L"sys_preadv2", 6 } }, { 287, { L"sys_pwritev2", 6 } },
	{ 288, { L"sys_pkey_mprotect", 4 } }, { 289, { L"sys_pkey_alloc", 2 } }, { 290, { L"sys_pkey_free", 1 } }, { 291, { L"sys_statx", 5 } },
	{ 292, { L"sys_io_pgetevents", 6 } }, { 293, { L"sys_rseq", 4 } }, { 294, { L"sys_kexec_file_load", 5 } }, { 424, { L"sys_pidfd_send_signal", 4 } },
	{ 425, { L"sys_io_uring_setup", 2 } }, { 426, { L"sys_io_uring_enter", 6 } }, { 427, { L"sys_io_uring_register", 4 } }, { 434, { L"sys_pidfd_open", 2 } },
	{ 435, { L"sys_clone3", 2 } }, { 436, { L"sys_close_range", 3 } }, { 437, { L"sys_openat2", 4 } }, { 439, { L"sys_faccessat2", 4 } },

};

const int32_t decompiler::syscalls_arm64_count = static_cast < int32_t > ( sizeof ( syscalls_arm64 ) / sizeof ( syscalls_arm64 [ 0 ] ) );

const decompiler::syscall_entry* decompiler::linux_syscall ( int64_t number, bool wide ) {

	const syscall_row* rows = wide ? syscalls64 : syscalls32;
	int32_t low = 0;
	int32_t high = ( wide ? syscalls64_count : syscalls32_count ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;

		if ( rows [ middle ].number == number )
			return &rows [ middle ].entry;

		if ( rows [ middle ].number < number )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}

const decompiler::syscall_entry* decompiler::arm64_syscall ( int64_t number ) {

	int32_t low = 0;
	int32_t high = syscalls_arm64_count - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;

		if ( syscalls_arm64 [ middle ].number == number )
			return &syscalls_arm64 [ middle ].entry;

		if ( syscalls_arm64 [ middle ].number < number )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}

const wchar_t* decompiler::arm64_syscall_name ( int32_t id ) {

	const syscall_entry* found = arm64_syscall ( id - arm64_syscall_base );

	return found ? found->name : L"syscall";

}

const wchar_t* decompiler::syscall_intrinsic_name ( int32_t id ) {

	bool wide = id < syscall32_base;
	const syscall_entry* found = linux_syscall ( id - ( wide ? syscall_base : syscall32_base ), wide );

	return found ? found->name : L"syscall";

}

const analysis::syscall_name_row* decompiler::syscall_table ( int32_t which, int32_t& count ) {

	switch ( which ) {

		case 0: count = analysis::linux_arm_count; return analysis::linux_arm_calls;
		case 1: count = analysis::linux_mips_o32_count; return analysis::linux_mips_o32_calls;
		case 2: count = analysis::linux_mips_n64_count; return analysis::linux_mips_n64_calls;
		case 3: count = analysis::linux_mips_n32_count; return analysis::linux_mips_n32_calls;
		case 4: count = analysis::linux_ppc32_count; return analysis::linux_ppc32_calls;
		case 5: count = analysis::linux_ppc64_count; return analysis::linux_ppc64_calls;
		case 6: count = analysis::linux_riscv32_count; return analysis::linux_riscv32_calls;
		default: count = 0; return nullptr;

	}

}

int32_t decompiler::table_syscall_id ( int32_t which, int64_t number, int32_t& args ) {

	int32_t count = 0;
	const analysis::syscall_name_row* rows = syscall_table ( which, count );

	args = 0;

	for ( int32_t i = 0; rows && i < count; i++ ) {

		if ( rows [ i ].number != number )
			continue;

		args = 4;

		for ( int32_t k = 0; k < syscalls64_count; k++ ) {

			if ( base::same_text ( syscalls64 [ k ].entry.name, rows [ i ].name ) ) {

				args = syscalls64 [ k ].entry.count;

				break;

			}

		}

		return table_syscall_base + which * table_syscall_span + i;

	}

	return -1;

}

const wchar_t* decompiler::table_syscall_name ( int32_t id ) {

	int32_t which = ( id - table_syscall_base ) / table_syscall_span;
	int32_t index = ( id - table_syscall_base ) % table_syscall_span;
	int32_t count = 0;
	const analysis::syscall_name_row* rows = syscall_table ( which, count );

	return rows && index >= 0 && index < count ? rows [ index ].name : L"syscall";

}