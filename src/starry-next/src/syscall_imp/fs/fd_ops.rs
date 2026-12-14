use core::ffi::c_int;

use arceos_posix_api as api;

pub(crate) fn sys_dup(old_fd: c_int) -> c_int {
    api::sys_dup(old_fd)
}

pub(crate) fn sys_dup3(old_fd: c_int, new_fd: c_int, flags: c_int) -> c_int {
    const O_CLOEXEC: c_int = 0x80000;
    if flags & !O_CLOEXEC != 0 || old_fd == new_fd {
        return -(axerrno::LinuxError::EINVAL.code() as c_int);
    }
    if flags != 0 {
        return -(axerrno::LinuxError::EOPNOTSUPP.code() as c_int);
    }
    api::sys_dup2(old_fd, new_fd)
}

pub(crate) fn sys_close(fd: c_int) -> c_int {
    api::sys_close(fd)
}
