use core::ffi::c_int;

use arceos_posix_api as api;

pub(crate) fn sys_pipe2(fds: *mut i32, flags: c_int) -> c_int {
    const O_NONBLOCK: c_int = 0x800;
    const O_DIRECT: c_int = 0x4000;
    const O_CLOEXEC: c_int = 0x80000;
    if flags & !(O_NONBLOCK | O_DIRECT | O_CLOEXEC) != 0 {
        return -(axerrno::LinuxError::EINVAL.code() as c_int);
    }
    if flags != 0 {
        return -(axerrno::LinuxError::EOPNOTSUPP.code() as c_int);
    }
    if fds.is_null() {
        return -(axerrno::LinuxError::EFAULT.code() as c_int);
    }
    let fds_slice: &mut [c_int] = unsafe {
        core::slice::from_raw_parts_mut(fds, 2)
    };
    api::sys_pipe(fds_slice)
}
