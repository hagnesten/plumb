#include "analysis/syscalls/tables/tables.h"

const analysis::syscall_name_row analysis::darwin_calls [ ] = {
	{ 1, L"exit" }, { 2, L"fork" }, { 3, L"read" }, { 4, L"write" }, { 5, L"open" }, { 6, L"close" }, { 7, L"wait4" }, { 9, L"link" },
	{ 10, L"unlink" }, { 12, L"chdir" }, { 13, L"fchdir" }, { 14, L"mknod" }, { 15, L"chmod" }, { 16, L"chown" }, { 18, L"getfsstat" }, { 20, L"getpid" },
	{ 23, L"setuid" }, { 24, L"getuid" }, { 25, L"geteuid" }, { 26, L"ptrace" }, { 27, L"recvmsg" }, { 28, L"sendmsg" }, { 29, L"recvfrom" }, { 30, L"accept" },
	{ 31, L"getpeername" }, { 32, L"getsockname" }, { 33, L"access" }, { 34, L"chflags" }, { 35, L"fchflags" }, { 36, L"sync" }, { 37, L"kill" }, { 39, L"getppid" },
	{ 41, L"dup" }, { 42, L"pipe" }, { 43, L"getegid" }, { 46, L"sigaction" }, { 47, L"getgid" }, { 48, L"sigprocmask" }, { 49, L"getlogin" }, { 50, L"setlogin" },
	{ 51, L"acct" }, { 52, L"sigpending" }, { 53, L"sigaltstack" }, { 54, L"ioctl" }, { 55, L"reboot" }, { 56, L"revoke" }, { 57, L"symlink" }, { 58, L"readlink" },
	{ 59, L"execve" }, { 60, L"umask" }, { 61, L"chroot" }, { 65, L"msync" }, { 66, L"vfork" }, { 73, L"munmap" }, { 74, L"mprotect" }, { 75, L"madvise" },
	{ 78, L"mincore" }, { 79, L"getgroups" }, { 80, L"setgroups" }, { 81, L"getpgrp" }, { 82, L"setpgid" }, { 83, L"setitimer" }, { 85, L"swapon" }, { 86, L"getitimer" },
	{ 89, L"getdtablesize" }, { 90, L"dup2" }, { 92, L"fcntl" }, { 93, L"select" }, { 95, L"fsync" }, { 96, L"setpriority" }, { 97, L"socket" }, { 98, L"connect" },
	{ 100, L"getpriority" }, { 104, L"bind" }, { 105, L"setsockopt" }, { 106, L"listen" }, { 111, L"sigsuspend" }, { 116, L"gettimeofday" }, { 117, L"getrusage" }, { 118, L"getsockopt" },
	{ 120, L"readv" }, { 121, L"writev" }, { 122, L"settimeofday" }, { 123, L"fchown" }, { 124, L"fchmod" }, { 126, L"setreuid" }, { 127, L"setregid" }, { 128, L"rename" },
	{ 131, L"flock" }, { 132, L"mkfifo" }, { 133, L"sendto" }, { 134, L"shutdown" }, { 135, L"socketpair" }, { 136, L"mkdir" }, { 137, L"rmdir" }, { 138, L"utimes" },
	{ 139, L"futimes" }, { 140, L"adjtime" }, { 142, L"gethostuuid" }, { 147, L"setsid" }, { 151, L"getpgid" }, { 152, L"setprivexec" }, { 153, L"pread" }, { 154, L"pwrite" },
	{ 157, L"statfs" }, { 158, L"fstatfs" }, { 159, L"unmount" }, { 165, L"quotactl" }, { 167, L"mount" }, { 169, L"csops" }, { 170, L"csops_audittoken" }, { 173, L"waitid" },
	{ 180, L"kdebug_trace" }, { 181, L"setgid" }, { 182, L"setegid" }, { 183, L"seteuid" }, { 184, L"sigreturn" }, { 188, L"stat" }, { 189, L"fstat" }, { 190, L"lstat" },
	{ 191, L"pathconf" }, { 192, L"fpathconf" }, { 194, L"getrlimit" }, { 195, L"setrlimit" }, { 196, L"getdirentries" }, { 197, L"mmap" }, { 199, L"lseek" }, { 200, L"truncate" },
	{ 201, L"ftruncate" }, { 202, L"sysctl" }, { 203, L"mlock" }, { 204, L"munlock" }, { 205, L"undelete" }, { 220, L"getattrlist" }, { 221, L"setattrlist" }, { 222, L"getdirentriesattr" },
	{ 223, L"exchangedata" }, { 225, L"searchfs" }, { 226, L"delete" }, { 227, L"copyfile" }, { 228, L"fgetattrlist" }, { 229, L"fsetattrlist" }, { 230, L"poll" }, { 234, L"getxattr" },
	{ 235, L"fgetxattr" }, { 236, L"setxattr" }, { 237, L"fsetxattr" }, { 238, L"removexattr" }, { 239, L"fremovexattr" }, { 240, L"listxattr" }, { 241, L"flistxattr" }, { 242, L"fsctl" },
	{ 243, L"initgroups" }, { 244, L"posix_spawn" }, { 245, L"ffsctl" }, { 266, L"shm_open" }, { 267, L"shm_unlink" }, { 268, L"sem_open" }, { 269, L"sem_close" }, { 270, L"sem_unlink" },
	{ 271, L"sem_wait" }, { 272, L"sem_trywait" }, { 273, L"sem_post" }, { 294, L"shared_region_check_np" }, { 327, L"issetugid" }, { 328, L"__pthread_kill" }, { 329, L"__pthread_sigmask" }, { 330, L"__sigwait" },
	{ 331, L"__disable_threadsignal" }, { 332, L"__pthread_markcancel" }, { 333, L"__pthread_canceled" }, { 334, L"__semwait_signal" }, { 336, L"proc_info" }, { 337, L"sendfile" }, { 338, L"stat64" }, { 339, L"fstat64" },
	{ 340, L"lstat64" }, { 344, L"getdirentries64" }, { 345, L"statfs64" }, { 346, L"fstatfs64" }, { 347, L"getfsstat64" }, { 348, L"__pthread_chdir" }, { 349, L"__pthread_fchdir" }, { 350, L"audit" },
	{ 360, L"bsdthread_create" }, { 361, L"bsdthread_terminate" }, { 362, L"kqueue" }, { 363, L"kevent" }, { 364, L"lchown" }, { 366, L"bsdthread_register" }, { 367, L"workq_open" }, { 368, L"workq_kernreturn" },
	{ 369, L"kevent64" }, { 372, L"thread_selfid" }, { 374, L"kevent_qos" }, { 381, L"__mac_syscall" }, { 396, L"read_nocancel" }, { 397, L"write_nocancel" }, { 398, L"open_nocancel" }, { 399, L"close_nocancel" },
	{ 463, L"openat" }, { 464, L"openat_nocancel" }, { 465, L"renameat" }, { 466, L"faccessat" }, { 467, L"fchmodat" }, { 468, L"fchownat" }, { 469, L"fstatat" }, { 470, L"fstatat64" },
	{ 471, L"linkat" }, { 472, L"unlinkat" }, { 473, L"readlinkat" }, { 474, L"symlinkat" }, { 475, L"mkdirat" }, { 476, L"getattrlistat" }, { 478, L"bsdthread_ctl" }, { 482, L"thread_selfusage" },
	{ 483, L"csrctl" }, { 488, L"renameatx_np" }, { 494, L"persona" }, { 500, L"getentropy" }, { 515, L"ulock_wait" }, { 516, L"ulock_wake" }, { 517, L"fclonefileat" }, { 520, L"terminate_with_payload" },
	{ 521, L"abort_with_payload" }
};

const int32_t analysis::darwin_call_count = static_cast < int32_t > ( sizeof ( darwin_calls ) / sizeof ( darwin_calls [ 0 ] ) );

const analysis::syscall_name_row analysis::mach_traps [ ] = {
	{ 10, L"_kernelrpc_mach_vm_allocate_trap" }, { 12, L"_kernelrpc_mach_vm_deallocate_trap" }, { 14, L"_kernelrpc_mach_vm_protect_trap" }, { 15, L"_kernelrpc_mach_vm_map_trap" },
	{ 16, L"_kernelrpc_mach_port_allocate_trap" }, { 18, L"_kernelrpc_mach_port_deallocate_trap" }, { 19, L"_kernelrpc_mach_port_mod_refs_trap" }, { 20, L"_kernelrpc_mach_port_move_member_trap" },
	{ 21, L"_kernelrpc_mach_port_insert_right_trap" }, { 22, L"_kernelrpc_mach_port_insert_member_trap" }, { 23, L"_kernelrpc_mach_port_extract_member_trap" }, { 24, L"_kernelrpc_mach_port_construct_trap" },
	{ 25, L"_kernelrpc_mach_port_destruct_trap" }, { 26, L"mach_reply_port" }, { 27, L"thread_self_trap" }, { 28, L"task_self_trap" },
	{ 29, L"host_self_trap" }, { 31, L"mach_msg_trap" }, { 32, L"mach_msg_overwrite_trap" }, { 33, L"semaphore_signal_trap" },
	{ 34, L"semaphore_signal_all_trap" }, { 35, L"semaphore_signal_thread_trap" }, { 36, L"semaphore_wait_trap" }, { 37, L"semaphore_wait_signal_trap" },
	{ 38, L"semaphore_timedwait_trap" }, { 39, L"semaphore_timedwait_signal_trap" }, { 44, L"task_name_for_pid" }, { 45, L"task_for_pid" },
	{ 46, L"pid_for_task" }, { 59, L"swtch_pri" }, { 60, L"swtch" }, { 61, L"thread_switch" },
	{ 62, L"clock_sleep_trap" }, { 89, L"mach_timebase_info_trap" }, { 90, L"mach_wait_until_trap" }, { 91, L"mk_timer_create_trap" },
	{ 92, L"mk_timer_destroy_trap" }, { 93, L"mk_timer_arm_trap" }, { 94, L"mk_timer_cancel_trap" }
};

const int32_t analysis::mach_trap_count = static_cast < int32_t > ( sizeof ( mach_traps ) / sizeof ( mach_traps [ 0 ] ) );

const analysis::syscall_name_row analysis::freebsd_calls [ ] = {
	{ 1, L"exit" }, { 2, L"fork" }, { 3, L"read" }, { 4, L"write" }, { 5, L"open" }, { 6, L"close" }, { 7, L"wait4" }, { 9, L"link" },
	{ 10, L"unlink" }, { 12, L"chdir" }, { 13, L"fchdir" }, { 15, L"chmod" }, { 16, L"chown" }, { 17, L"break" }, { 20, L"getpid" }, { 21, L"mount" },
	{ 22, L"unmount" }, { 23, L"setuid" }, { 24, L"getuid" }, { 25, L"geteuid" }, { 26, L"ptrace" }, { 27, L"recvmsg" }, { 28, L"sendmsg" }, { 29, L"recvfrom" },
	{ 30, L"accept" }, { 31, L"getpeername" }, { 32, L"getsockname" }, { 33, L"access" }, { 34, L"chflags" }, { 35, L"fchflags" }, { 36, L"sync" }, { 37, L"kill" },
	{ 39, L"getppid" }, { 41, L"dup" }, { 43, L"getegid" }, { 44, L"profil" }, { 45, L"ktrace" }, { 47, L"getgid" }, { 49, L"getlogin" }, { 50, L"setlogin" },
	{ 51, L"acct" }, { 53, L"sigaltstack" }, { 54, L"ioctl" }, { 55, L"reboot" }, { 56, L"revoke" }, { 57, L"symlink" }, { 58, L"readlink" }, { 59, L"execve" },
	{ 60, L"umask" }, { 61, L"chroot" }, { 65, L"msync" }, { 66, L"vfork" }, { 73, L"munmap" }, { 74, L"mprotect" }, { 75, L"madvise" }, { 78, L"mincore" },
	{ 79, L"getgroups" }, { 80, L"setgroups" }, { 81, L"getpgrp" }, { 82, L"setpgid" }, { 83, L"setitimer" }, { 85, L"swapon" }, { 86, L"getitimer" }, { 89, L"getdtablesize" },
	{ 90, L"dup2" }, { 92, L"fcntl" }, { 93, L"select" }, { 95, L"fsync" }, { 96, L"setpriority" }, { 97, L"socket" }, { 98, L"connect" }, { 100, L"getpriority" },
	{ 104, L"bind" }, { 105, L"setsockopt" }, { 106, L"listen" }, { 116, L"gettimeofday" }, { 117, L"getrusage" }, { 118, L"getsockopt" }, { 120, L"readv" }, { 121, L"writev" },
	{ 122, L"settimeofday" }, { 123, L"fchown" }, { 124, L"fchmod" }, { 126, L"setreuid" }, { 127, L"setregid" }, { 128, L"rename" }, { 131, L"flock" }, { 132, L"mkfifo" },
	{ 133, L"sendto" }, { 134, L"shutdown" }, { 135, L"socketpair" }, { 136, L"mkdir" }, { 137, L"rmdir" }, { 138, L"utimes" }, { 140, L"adjtime" }, { 147, L"setsid" },
	{ 148, L"quotactl" }, { 165, L"sysarch" }, { 166, L"rtprio" }, { 175, L"setfib" }, { 176, L"ntp_adjtime" }, { 181, L"setgid" }, { 182, L"setegid" }, { 183, L"seteuid" },
	{ 191, L"pathconf" }, { 192, L"fpathconf" }, { 194, L"getrlimit" }, { 195, L"setrlimit" }, { 198, L"__syscall" }, { 202, L"__sysctl" }, { 203, L"mlock" }, { 204, L"munlock" },
	{ 205, L"undelete" }, { 206, L"futimes" }, { 207, L"getpgid" }, { 209, L"poll" }, { 221, L"semget" }, { 222, L"semop" }, { 225, L"msgget" }, { 226, L"msgsnd" },
	{ 227, L"msgrcv" }, { 228, L"shmat" }, { 230, L"shmdt" }, { 231, L"shmget" }, { 232, L"clock_gettime" }, { 233, L"clock_settime" }, { 234, L"clock_getres" }, { 235, L"ktimer_create" },
	{ 236, L"ktimer_delete" }, { 237, L"ktimer_settime" }, { 238, L"ktimer_gettime" }, { 239, L"ktimer_getoverrun" }, { 240, L"nanosleep" }, { 244, L"clock_nanosleep" }, { 248, L"ntp_gettime" }, { 250, L"minherit" },
	{ 251, L"rfork" }, { 253, L"issetugid" }, { 254, L"lchown" }, { 255, L"aio_read" }, { 256, L"aio_write" }, { 257, L"lio_listio" }, { 272, L"getdents" }, { 274, L"lchmod" },
	{ 276, L"lutimes" }, { 289, L"preadv" }, { 290, L"pwritev" }, { 298, L"fhopen" }, { 304, L"kldload" }, { 305, L"kldunload" }, { 306, L"kldfind" }, { 307, L"kldnext" },
	{ 308, L"kldstat" }, { 309, L"kldfirstmod" }, { 310, L"getsid" }, { 311, L"setresuid" }, { 312, L"setresgid" }, { 314, L"aio_return" }, { 315, L"aio_suspend" }, { 316, L"aio_cancel" },
	{ 317, L"aio_error" }, { 324, L"mlockall" }, { 325, L"munlockall" }, { 326, L"__getcwd" }, { 327, L"sched_setparam" }, { 328, L"sched_getparam" }, { 329, L"sched_setscheduler" }, { 330, L"sched_getscheduler" },
	{ 331, L"sched_yield" }, { 332, L"sched_get_priority_max" }, { 333, L"sched_get_priority_min" }, { 334, L"sched_rr_get_interval" }, { 335, L"utrace" }, { 337, L"kldsym" }, { 338, L"jail" }, { 340, L"sigprocmask" },
	{ 341, L"sigsuspend" }, { 343, L"sigpending" }, { 345, L"sigtimedwait" }, { 346, L"sigwaitinfo" }, { 360, L"getresuid" }, { 361, L"getresgid" }, { 362, L"kqueue" }, { 376, L"eaccess" },
	{ 378, L"nmount" }, { 391, L"lchflags" }, { 392, L"uuidgen" }, { 393, L"sendfile" }, { 416, L"sigaction" }, { 417, L"sigreturn" }, { 421, L"getcontext" }, { 422, L"setcontext" },
	{ 423, L"swapcontext" }, { 429, L"sigwait" }, { 430, L"thr_create" }, { 431, L"thr_exit" }, { 432, L"thr_self" }, { 433, L"thr_kill" }, { 436, L"jail_attach" }, { 442, L"thr_suspend" },
	{ 443, L"thr_wake" }, { 444, L"kldunloadf" }, { 445, L"audit" }, { 446, L"auditon" }, { 454, L"_umtx_op" }, { 455, L"thr_new" }, { 456, L"sigqueue" }, { 463, L"abort2" },
	{ 464, L"thr_set_name" }, { 465, L"aio_fsync" }, { 466, L"rtprio_thread" }, { 475, L"pread" }, { 476, L"pwrite" }, { 477, L"mmap" }, { 478, L"lseek" }, { 479, L"truncate" },
	{ 480, L"ftruncate" }, { 481, L"thr_kill2" }, { 484, L"cpuset" }, { 485, L"cpuset_setid" }, { 486, L"cpuset_getid" }, { 487, L"cpuset_getaffinity" }, { 488, L"cpuset_setaffinity" }, { 489, L"faccessat" },
	{ 490, L"fchmodat" }, { 491, L"fchownat" }, { 492, L"fexecve" }, { 494, L"futimesat" }, { 495, L"linkat" }, { 496, L"mkdirat" }, { 497, L"mkfifoat" }, { 499, L"openat" },
	{ 500, L"readlinkat" }, { 501, L"renameat" }, { 502, L"symlinkat" }, { 503, L"unlinkat" }, { 504, L"posix_openpt" }, { 506, L"jail_get" }, { 507, L"jail_set" }, { 508, L"jail_remove" },
	{ 510, L"__semctl" }, { 511, L"msgctl" }, { 512, L"shmctl" }, { 513, L"lpathconf" }, { 516, L"cap_enter" }, { 517, L"cap_getmode" }, { 518, L"pdfork" }, { 519, L"pdkill" },
	{ 520, L"pdgetpid" }, { 522, L"pselect" }, { 523, L"getloginclass" }, { 524, L"setloginclass" }, { 530, L"posix_fallocate" }, { 531, L"posix_fadvise" }, { 532, L"wait6" }, { 533, L"cap_rights_limit" },
	{ 534, L"cap_ioctls_limit" }, { 535, L"cap_ioctls_get" }, { 536, L"cap_fcntls_limit" }, { 537, L"cap_fcntls_get" }, { 538, L"bindat" }, { 539, L"connectat" }, { 540, L"chflagsat" }, { 541, L"accept4" },
	{ 542, L"pipe2" }, { 543, L"aio_mlock" }, { 544, L"procctl" }, { 545, L"ppoll" }, { 546, L"futimens" }, { 547, L"utimensat" }, { 550, L"fdatasync" }, { 551, L"fstat" },
	{ 552, L"fstatat" }, { 553, L"fhstat" }, { 554, L"getdirentries" }, { 555, L"statfs" }, { 556, L"fstatfs" }, { 557, L"getfsstat" }, { 558, L"fhstatfs" }, { 559, L"mknodat" },
	{ 560, L"kevent" }, { 561, L"cpuset_getdomain" }, { 562, L"cpuset_setdomain" }, { 563, L"getrandom" }, { 564, L"getfhat" }, { 565, L"fhlink" }, { 566, L"fhlinkat" }, { 567, L"fhreadlink" },
	{ 568, L"funlinkat" }, { 569, L"copy_file_range" }, { 570, L"__sysctlbyname" }, { 571, L"shm_open2" }, { 572, L"shm_rename" }, { 573, L"sigfastblock" }, { 574, L"__realpathat" }, { 575, L"close_range" },
	{ 576, L"rpctls_syscall" }, { 577, L"__specialfd" }, { 578, L"aio_writev" }, { 579, L"aio_readv" }, { 580, L"fspacectl" }, { 581, L"sched_getcpu" }, { 582, L"swapoff" }, { 583, L"kqueuex" },
	{ 584, L"membarrier" }, { 585, L"timerfd_create" }, { 586, L"timerfd_gettime" }, { 587, L"timerfd_settime" }, { 588, L"kcmp" }, { 589, L"getrlimitusage" }
};

const int32_t analysis::freebsd_call_count = static_cast < int32_t > ( sizeof ( freebsd_calls ) / sizeof ( freebsd_calls [ 0 ] ) );

const analysis::syscall_name_row analysis::bsd_common_calls [ ] = {
	{ 1, L"exit" }, { 2, L"fork" }, { 3, L"read" }, { 4, L"write" }, { 5, L"open" }, { 6, L"close" }, { 9, L"link" }, { 10, L"unlink" },
	{ 12, L"chdir" }, { 13, L"fchdir" }, { 14, L"mknod" }, { 15, L"chmod" }, { 16, L"chown" }, { 20, L"getpid" }, { 21, L"mount" }, { 22, L"unmount" },
	{ 23, L"setuid" }, { 24, L"getuid" }, { 25, L"geteuid" }, { 26, L"ptrace" }, { 27, L"recvmsg" }, { 28, L"sendmsg" }, { 29, L"recvfrom" }, { 30, L"accept" },
	{ 31, L"getpeername" }, { 32, L"getsockname" }, { 33, L"access" }, { 34, L"chflags" }, { 35, L"fchflags" }, { 36, L"sync" }, { 41, L"dup" }, { 43, L"getegid" },
	{ 47, L"getgid" }, { 54, L"ioctl" }, { 57, L"symlink" }, { 58, L"readlink" }, { 59, L"execve" }, { 60, L"umask" }, { 61, L"chroot" }, { 66, L"vfork" },
	{ 73, L"munmap" }, { 74, L"mprotect" }, { 75, L"madvise" }, { 78, L"mincore" }, { 79, L"getgroups" }, { 80, L"setgroups" }, { 81, L"getpgrp" }, { 82, L"setpgid" },
	{ 90, L"dup2" }, { 92, L"fcntl" }, { 95, L"fsync" }, { 96, L"setpriority" }, { 97, L"socket" }, { 98, L"connect" }, { 100, L"getpriority" }, { 104, L"bind" },
	{ 105, L"setsockopt" }, { 106, L"listen" }, { 118, L"getsockopt" }, { 120, L"readv" }, { 121, L"writev" }, { 123, L"fchown" }, { 124, L"fchmod" }, { 126, L"setreuid" },
	{ 127, L"setregid" }, { 128, L"rename" }, { 131, L"flock" }, { 132, L"mkfifo" }, { 133, L"sendto" }, { 134, L"shutdown" }, { 135, L"socketpair" }, { 136, L"mkdir" },
	{ 137, L"rmdir" }, { 147, L"setsid" }, { 181, L"setgid" }, { 182, L"setegid" }, { 183, L"seteuid" }
};

const int32_t analysis::bsd_common_count = static_cast < int32_t > ( sizeof ( bsd_common_calls ) / sizeof ( bsd_common_calls [ 0 ] ) );

const analysis::syscall_name_row analysis::openbsd_calls [ ] = {
	{ 7, L"getentropy" }, { 8, L"__tfork" }, { 11, L"wait4" }, { 17, L"break" }, { 18, L"getdtablecount" }, { 19, L"getrusage" }, { 39, L"getppid" }, { 198, L"__syscall" },
	{ 199, L"lseek" }, { 200, L"truncate" }, { 201, L"ftruncate" }, { 202, L"sysctl" }, { 253, L"issetugid" }
};

const int32_t analysis::openbsd_call_count = static_cast < int32_t > ( sizeof ( openbsd_calls ) / sizeof ( openbsd_calls [ 0 ] ) );

const analysis::syscall_name_row analysis::netbsd_calls [ ] = {
	{ 17, L"break" }, { 37, L"kill" }, { 39, L"getppid" }, { 197, L"mmap" }, { 198, L"__syscall" }, { 199, L"lseek" }, { 200, L"truncate" }, { 201, L"ftruncate" },
	{ 202, L"__sysctl" }, { 305, L"issetugid" }
};

const int32_t analysis::netbsd_call_count = static_cast < int32_t > ( sizeof ( netbsd_calls ) / sizeof ( netbsd_calls [ 0 ] ) );

const wchar_t* analysis::syscall_lookup ( const syscall_name_row* rows, int32_t count, int64_t number ) {

	int32_t low = 0;
	int32_t high = count - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;

		if ( rows [ middle ].number == number )
			return rows [ middle ].name;

		if ( rows [ middle ].number < number )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}