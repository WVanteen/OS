# Linux 文件描述符与管道参考

阅读日期：2026-12-03；[dup(2)](https://man7.org/linux/man-pages/man2/dup.2.html)、[pipe(2)](https://man7.org/linux/man-pages/man2/pipe.2.html)、[pipe(7)](https://man7.org/linux/man-pages/man7/pipe.7.html)、[close(2)](https://man7.org/linux/man-pages/man2/close.2.html)。Linux 参考运行环境为 WSL2 Ubuntu 22.04 x86_64，内核 `6.6.87.2-microsoft-standard-WSL2`；参考手册内容并非该内核源码快照。本轮没有复制 Linux 内核源码。

Linux FD 表的多个条目可指向同一个打开文件描述，共享偏移和文件状态标志，FD_CLOEXEC 则是描述符标志；最后一个引用关闭才释放资源。dup 选最低空闲 FD；dup2 原子替换目标且相同 FD 有特殊处理；dup3 相同 FD 返回 EINVAL，并可设置 O_CLOEXEC。[dup(2)](https://man7.org/linux/man-pages/man2/dup.2.html)

管道是无消息边界的单向字节流：空管道有写端时阻塞，全部写端关闭且缓冲区空时 EOF；满管道通常阻塞，无读端写入涉及 EPIPE 和 SIGPIPE。pipe2 的非阻塞及关闭时执行标志具有明确语义。[pipe(7)](https://man7.org/linux/man-pages/man7/pipe.7.html)、[pipe(2)](https://man7.org/linux/man-pages/man2/pipe.2.html)

Starry-next 当前通过 `Arc<dyn FileLike>` 共享文件对象；本轮借鉴 FD 表锁内原子替换、保留稀疏表引用和管道短读/端点生命周期。没有声称实现 Linux 完整 flags、信号、等待队列或 PIPE_BUF 原子性。`O_NONBLOCK`、`O_CLOEXEC`、管道 packet 模式暂显式不支持；裸调用返回负 errno，而 Linux libc 返回 -1 并设置 errno。具体差分见 [专项记录](../testing/BASIC_THIRD_BATCH.md)。
