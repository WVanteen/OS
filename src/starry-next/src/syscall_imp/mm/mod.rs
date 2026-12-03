mod mmap;

pub(crate) use self::mmap::*;

pub(crate) fn sys_brk(requested: usize) -> usize {
    use axtask::TaskExtRef;
    axtask::current().task_ext().aspace.lock().set_program_break(requested)
}
