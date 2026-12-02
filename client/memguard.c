/* memguard - keep the TomTom healthy without physical access.
 *
 * - pets the S3C2410 hardware watchdog (/dev/watchdog) every 5 s;
 *   if this process dies or hangs, the SoC reboots by itself.
 * - reads /proc/meminfo (no malloc) every ~60 s and reboots the device
 *   after 3 consecutive samples below the threshold (kB).
 *
 * Static ARM binary started by /init. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/reboot.h>

/* the toolchain's linux/watchdog.h is incomplete; only this ioctl is needed */
#ifndef WDIOC_SETTIMEOUT
#define WDIOC_SETTIMEOUT _IOWR('W', 3, int)
#endif

static int memfree_kb(void)
{
    static char buf[2048];
    int fd = open("/proc/meminfo", O_RDONLY);
    if (fd < 0)
        return -1;
    int n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0)
        return -1;
    buf[n] = 0;
    char *p = strstr(buf, "MemFree:");
    return p ? atoi(p + 8) : -1;
}

int main(int argc, char **argv)
{
    int threshold = argc > 1 ? atoi(argv[1]) : 4096; /* kB */
    int low = 0, tick = 0;

    int wd = open("/dev/watchdog", O_WRONLY);
    if (wd >= 0) {
        int timeout = 30;
        ioctl(wd, WDIOC_SETTIMEOUT, &timeout);
        fprintf(stderr, "memguard: watchdog ok, threshold %d kB\n", threshold);
    } else {
        fprintf(stderr, "memguard: no /dev/watchdog, memory check only\n");
    }
    fflush(stderr);

    for (;;) {
        if (wd >= 0) {
            char pet = '1';
            if (write(wd, &pet, 1) != 1) {
                /* transient error: keep trying, the watchdog will reset us */
            }
        }
        if (tick % 12 == 0) { /* every ~60 s */
            int m = memfree_kb();
            if (m >= 0 && m < threshold) {
                low++;
                fprintf(stderr, "memguard: low %d kB (%d/3)\n", m, low);
                fflush(stderr);
                if (low >= 3) {
                    sync();
                    reboot(RB_AUTOBOOT);
                }
            } else {
                low = 0;
            }
        }
        tick++;
        sleep(5);
    }
    return 0;
}
