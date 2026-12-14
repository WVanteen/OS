#include "unistd.h"
#include "stdio.h"

#define CHECK(x) do { if (!(x)) { printf("DIRFD FAIL line %d\n", __LINE__); return 1; } } while (0)
int main(void) {
    char buf[8] = {0};
    int dir = open("/mnt", O_RDONLY | O_DIRECTORY);
    CHECK(dir >= 0);
    int empty = openat(dir, "test_mount", O_RDONLY);
    CHECK(empty >= 0 && read(empty, buf, sizeof(buf)) == 0);
    CHECK(close(empty) == 0 && close(empty) < 0);
    CHECK(openat(-1, "test_mount", O_RDONLY) < 0);
    int absolute = openat(-1, "/text.txt", O_RDONLY);
    CHECK(absolute >= 0 && close(absolute) == 0);
    int fd = openat(dir, "probe.txt", O_CREATE | O_RDWR);
    CHECK(fd >= 0 && write(fd, "abc", 3) == 3 && close(fd) == 0);
    fd = openat(dir, "probe.txt", O_RDONLY);
    CHECK(fd >= 0 && read(fd, buf, sizeof(buf)) == 3);
    CHECK(buf[0] == 'a' && buf[1] == 'b' && buf[2] == 'c');
    CHECK(read(fd, buf, sizeof(buf)) == 0 && close(fd) == 0);
    CHECK(close(dir) == 0 && openat(dir, "probe.txt", O_RDONLY) < 0);
    puts("DIRFD PASS\n");
    return 0;
}
