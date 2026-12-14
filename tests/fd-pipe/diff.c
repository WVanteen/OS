#ifdef HOST_LINUX
#define _GNU_SOURCE
#include <unistd.h>
#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/syscall.h>
static long raw3(long nr,long a,long b,long c) { long r=syscall(nr,a,b,c); return r == -1 ? -errno : r; }
#define DUP3 SYS_dup3
#define PIPE2 SYS_pipe2
#else
#include "unistd.h"
#include "stdio.h"
static long raw3(long n,long x,long y,long z) { register long a7 __asm__("a7")=n;register long a0 __asm__("a0")=x;register long a1 __asm__("a1")=y;register long a2 __asm__("a2")=z; __asm__ volatile("ecall":"+r"(a0):"r"(a7),"r"(a1),"r"(a2):"memory");return a0; }
#define DUP3 24
#define PIPE2 59
#endif
#define CHECK(x) do { if (!(x)) { printf("DIFF FAIL line %d\n",__LINE__); return 1; } } while (0)
int main(void) {
    char a[3]={0},b[3]={0};
    int f=open("text.txt",0); CHECK(f>=0);
    int d=dup(f); CHECK(d>=0 && d!=f);
    CHECK(read(f,a,2)==2 && read(d,b,2)==2);
    CHECK(a[0]=='H' && a[1]=='i' && b[0]==',' && b[1]==' ');
    CHECK(close(f)==0 && read(d,a,2)==2 && a[0]=='t' && a[1]=='h');
    CHECK(raw3(DUP3,d,d,0)==-22);
    CHECK(raw3(DUP3,-1,d,0)==-9);
    CHECK(raw3(DUP3,d,100,0x40000000)==-22);
    int target=open("text.txt",0); CHECK(target>=0);
    CHECK(raw3(DUP3,d,target,0)==target);
    CHECK(read(target,a,2)==2 && a[0]=='i' && a[1]=='s');
    CHECK(close(target)==0 && close(d)==0);
    int p[2]; CHECK(raw3(PIPE2,(long)p,0x40000000,0)==-22);
    CHECK(raw3(PIPE2,(long)p,0,0)==0);
    CHECK(write(p[1],"abc",3)==3);
    CHECK(close(p[1])==0 && read(p[0],a,2)==2 && read(p[0],b,2)==1);
    CHECK(a[0]=='a' && a[1]=='b' && b[0]=='c' && read(p[0],a,2)==0);
    CHECK(close(p[0])==0);
    puts("FD PIPE DIFF PASS\n"); return 0;
}
