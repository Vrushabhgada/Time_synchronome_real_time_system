
#ifndef IMPORT_H
#define IMPORT_H

#define _GNU_SOURCE

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <linux/videodev2.h>
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/sysinfo.h>
#include <sys/time.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#include <syslog.h>
#include <math.h>
struct buffer
{
    void *start;
    size_t length;
};

#define CLEAR(x) memset(&(x), 0, sizeof(x))

#define NUMBER_OF_BUFFER (4)

typedef enum {
    F_1_Hz,
    F_10_Hz
} Freq;


extern int fd;
extern struct v4l2_format fmt;
extern struct buffer *buffers;
extern sem_t CaptureThread, ProcessThread,FrameReady,writeReady;
extern int enable_negative, enable_10x;
extern int DoNotAbort;
extern Freq frequency;

typedef enum {
    Orignal,
    Negative,
    Diff,
    Blur,
    Dublicate
} Image_Type;





void errno_exit(const char *s);
int xioctl(int fh, int request, void *arg);

#endif // IMPORT_H
