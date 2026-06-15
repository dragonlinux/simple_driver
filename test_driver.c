// Userspace test for simple_dev driver
// Tests: write, read, ioctl GETLEN, ioctl CLEAR

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

#define DEVICE     "/dev/simple_dev"
#define SIMPLE_IOC_MAGIC  's'
#define SIMPLE_IOC_CLEAR  _IO(SIMPLE_IOC_MAGIC, 0)
#define SIMPLE_IOC_GETLEN _IOR(SIMPLE_IOC_MAGIC, 1, int)

#define CHECK(cond, msg) \
    do { if (cond) { perror(msg); exit(1); } } while (0)

int main(void)
{
    int fd;
    char wbuf[] = "Hello, Linux Driver!";
    char rbuf[128] = {0};
    int len = 0;
    ssize_t n;

    printf("[TEST] Opening %s\n", DEVICE);
    fd = open(DEVICE, O_RDWR);
    CHECK(fd < 0, "open");

    // Write
    printf("[TEST] Writing: \"%s\"\n", wbuf);
    n = write(fd, wbuf, strlen(wbuf));
    CHECK(n < 0, "write");
    printf("[TEST] Wrote %zd bytes\n", n);

    // ioctl GETLEN
    CHECK(ioctl(fd, SIMPLE_IOC_GETLEN, &len) < 0, "ioctl GETLEN");
    printf("[TEST] GETLEN = %d\n", len);

    // Read back
    lseek(fd, 0, SEEK_SET);
    n = read(fd, rbuf, sizeof(rbuf) - 1);
    CHECK(n < 0, "read");
    rbuf[n] = '\0';
    printf("[TEST] Read %zd bytes: \"%s\"\n", n, rbuf);

    // Verify round-trip
    if (strcmp(wbuf, rbuf) == 0)
        printf("[TEST] PASS: write/read round-trip OK\n");
    else
        printf("[TEST] FAIL: data mismatch!\n");

    // ioctl CLEAR
    CHECK(ioctl(fd, SIMPLE_IOC_CLEAR) < 0, "ioctl CLEAR");
    printf("[TEST] Buffer cleared\n");

    ioctl(fd, SIMPLE_IOC_GETLEN, &len);
    printf("[TEST] GETLEN after clear = %d (expect 0)\n", len);

    close(fd);
    printf("[TEST] Done.\n");
    return 0;
}
