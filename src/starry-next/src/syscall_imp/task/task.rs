use core::ffi::c_char;

use axtask::yield_now;
use axtask::{current, TaskExtRef};

use crate::{ctypes::{CloneFlags, WaitFlags, WaitStatus}, syscall_body, task::wait_pid};

pub(crate) fn sys_clone(
    flags: usize, 
    user_stack: usize,
    ptid: usize,
    arg3: usize,
    arg4: usize
) -> isize {
    syscall_body!(sys_clone, {
        // The legacy clone ABI reserves the low byte for the exit signal.
        // Only fork-like SIGCHLD children are currently supported.
        let signal = flags & 0xff;
        if flags >> 32 != 0 || signal > 64 {
            return Err(axerrno::LinuxError::EINVAL);
        }
        let bits = flags & !0xff;
        let sighand = CloneFlags::CLONE_SIGHAND.bits() as usize;
        let vm = CloneFlags::CLONE_VM.bits() as usize;
        let thread = CloneFlags::CLONE_THREAD.bits() as usize;
        let fs = CloneFlags::CLONE_FS.bits() as usize;
        let newns = CloneFlags::CLONE_NEWNS.bits() as usize;
        let newpid = CloneFlags::CLONE_NEWPID.bits() as usize;
        let parent = CloneFlags::CLONE_PARENT.bits() as usize;
        let sysvsem = CloneFlags::CLONE_SYSVSEM.bits() as usize;
        let newipc = 0x0800_0000usize;
        let newuser = 0x1000_0000usize;
        if (bits & thread != 0 && bits & sighand == 0)
            || (bits & sighand != 0 && bits & vm == 0)
            || (bits & fs != 0 && bits & (newns | newuser) != 0)
            || (bits & sysvsem != 0 && bits & newipc != 0)
            || (bits & newpid != 0 && bits & (thread | parent) != 0)
            || (bits & newuser != 0 && bits & thread != 0)
        {
            return Err(axerrno::LinuxError::EINVAL);
        }
        if signal != 17 || bits != 0 {
            return Err(axerrno::LinuxError::EOPNOTSUPP);
        }
        let tls = arg3;
        let ctid = arg4;
    
        let stack = if user_stack == 0 {
            None
        } else {
            Some(user_stack)
        };
    
        let curr_task = current();
    
        if let Ok(new_task_id) = curr_task.task_ext().clone_task(flags, stack, ptid, tls, ctid) {
            Ok(new_task_id as isize) 
        } else {
            Err(axerrno::LinuxError::ENOMEM)
        }
    })
    
}

pub(crate) fn sys_wait4(pid: i32, exit_code_ptr: *mut i32, option: u32) -> isize {
    syscall_body!(sys_wait4, {
        let option_flag = WaitFlags::from_bits(option).ok_or(axerrno::LinuxError::EINVAL)?;
        if option_flag.bits() & !WaitFlags::WNOHANG.bits() != 0 || pid == 0 || pid < -1 {
            return Err(axerrno::LinuxError::EOPNOTSUPP);
        }
        loop {
            let answer = wait_pid(pid, exit_code_ptr, option_flag.contains(WaitFlags::WNOHANG));
            match answer {
                Ok(pid) => {
                    return Ok(pid as isize);
                }
                Err(status) => {
                    match status {
                        WaitStatus::NotExist => {
                            return Err(axerrno::LinuxError::ECHILD);
                        }
                        WaitStatus::Running => {
                            if option_flag.contains(WaitFlags::WNOHANG) {
                                return Ok(0);
                            }
                            else {
                                yield_now();
                            }
                        }
                        _ => {
                            panic!("Shouldn't reach here!");
                        }
                    }
                }
            }
        }
    })
}

pub fn sys_execve(path: *const c_char, argv: *const usize, envp: *const usize) -> isize {
    let path_str = match arceos_posix_api::char_ptr_to_str(path) {
        Ok(path) => path,
        Err(err) => {
            warn!("Failed to convert path to str: {:?}", err);
            return -1;
        }
    };

    if path_str.split('/').filter(|s| !s.is_empty()).count() > 1 {
        info!("Multi-level directories are not supported");
        return -1;
    }

    let argv_valid = unsafe { argv.is_null() || *argv == 0 };
    let envp_valid = unsafe { envp.is_null() || *envp == 0 };

    if !argv_valid {
        info!("argv is not supported");
    }

    if !envp_valid {
        info!("envp is not supported");
    }

    match crate::task::exec(path_str) {
        Ok(_) => {
            unreachable!("exec should not return");
        },
        Err(err) => {
            error!("Failed to exec: {:?}", err);
            -1
        }
    }
}
