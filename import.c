#include "import.h"

int fd = -1;
struct v4l2_format fmt;
struct buffer *buffers;
Freq frequency = F_1_Hz; // Default frequency
int enable_negative = 0, enable_10x = 0;
int DoNotAbort = 1;
sem_t CaptureThread,ProcessThread,FrameReady,writeReady;

void errno_exit(const char *s)
{
    fprintf(stderr, "%s error %d, %s\n", s, errno, strerror(errno));
    exit(EXIT_FAILURE);
}

int xioctl(int fh, int request, void *arg)
{
    int r;

    do
    {
        r = ioctl(fh, request, arg);

    } while (-1 == r && EINTR == errno);

    return r;
}

