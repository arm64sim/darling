// arm64sim: where Darling's own Linux system calls are made on an arm64 host.
//
// A simulator program runs natively, and an arm64 Linux kernel runs any "svc" as its own system call x8. mldr's
// seccomp filter (trap_darwin_svc) turns every system call made from [DARLING_A64_GUEST_LO, DARLING_A64_GUEST_HI)
// into SIGSYS: that range holds the simulator's Mach-O code (the main program at 0x100000000, the dyld shared cache at
// 0x1C0000000, the images dyld_sim maps; Darling's allocator places them below 64 GB, as XNU's arm64 user VM), so a
// program's own "svc #0x80" (a Unity player's, IOKit's) reaches sigexc's emulate_darwin_svc, as XNU would answer it.
// Darling's own libraries are in that range too, so libsystem_kernel makes its Linux system calls here instead: a
// page outside it, at a fixed address, that mldr maps in every process before any Mach-O code runs. Fixed, because a
// seccomp filter outlives execve: a program started from a simulator process keeps its parent's filter.
// Everything below is assembled by mldr (mldr.c, svc_trampoline); the offsets are checked there with .org.
#ifndef DARLING_SVC_TRAMPOLINE_H
#define DARLING_SVC_TRAMPOLINE_H

#define DARLING_A64_SVC_PAGE 0xFFFF0000
// svc #0; ret                                            linux_syscall (linux-syscall.S): x8 the number
#define DARLING_A64_SVC_SYSCALL (DARLING_A64_SVC_PAGE + 0x00)
// mov x8, #139; svc #0                                   rt_sigreturn, _sig_restorer (sig_restorer.S)
#define DARLING_A64_SVC_RESTORER (DARLING_A64_SVC_PAGE + 0x08)
// ldrb w9, [x7]; cbnz w9, exit; svc #0 | ret | exit: mov x0, #-EINTR; ret
// linux_syscall_cancelable (pthread_canceled.c): x7 the cancel byte; [START, END) the window of
// linux_syscall_cancelable_window, EXIT where a cancel inside it continues
#define DARLING_A64_SVC_CANCEL_START (DARLING_A64_SVC_PAGE + 0x10)
#define DARLING_A64_SVC_CANCEL_END (DARLING_A64_SVC_PAGE + 0x1c)
#define DARLING_A64_SVC_CANCEL_EXIT (DARLING_A64_SVC_PAGE + 0x20)

#define DARLING_A64_GUEST_LO 0x100000000
#define DARLING_A64_GUEST_HI 0x1000000000

#endif
