#include "thread.h"
#include "image.h"

void *mainloop(void *threadp)
{
    unsigned int count;
    struct timespec read_delay;
    struct timespec time_error;

    count = 1;

    syslog(LOG_INFO, "Discarding the bank images\n");
    read_delay.tv_nsec = 0;
    count = 1000;
    struct timeval tv;
    /* Timeout. */

    // count = 1;
    struct timespec dq_start, dq_end;
    double acquisition_time;
    fd_set fds;
    int r;

    while (DoNotAbort)
    {

        sem_wait(&CaptureThread);
        syslog(LOG_INFO, "Task S1 started\n");

        tv.tv_sec = 2;
        tv.tv_usec = 0;
        FD_ZERO(&fds);
        FD_SET(fd, &fds);

        r = select(fd + 1, &fds, NULL, NULL, &tv);

        if (r < 1)
        {
            syslog(LOG_INFO, "\n\nerror\n\n");
            if (EINTR == errno)
            {
                syslog(LOG_INFO, "VIDIOC_QBUF");
                syslog(LOG_INFO, "Task S1 Ended\n");
                continue;
            }
            errno_exit("select");
        }

        read_frame(1);
        syslog(LOG_INFO, "Task S1 Ended\n");
    }
}


void Inital_frame_discard()
{
    struct timespec read_delay;
    struct timespec time_error;


    syslog(LOG_INFO, "Discarding the bank images\n");
    read_delay.tv_nsec = 0;
    struct timeval tv;
    /* Timeout. */

    // count = 1;
    struct timespec dq_start, dq_end;
    double acquisition_time;
    fd_set fds;
    int r;

    for(int k=0;k<50;k++)
    {
        syslog(LOG_INFO,"warm up frame number %d",k);
        tv.tv_sec = 2;
        tv.tv_usec = 0;
        FD_ZERO(&fds);
        FD_SET(fd, &fds);

        r = select(fd + 1, &fds, NULL, NULL, &tv);

        if (r < 1)
        {
            syslog(LOG_INFO, "\n\nerror\n\n");
            if (EINTR == errno)
            {
                syslog(LOG_INFO, "VIDIOC_QBUF");
                continue;
            }
            errno_exit("select");
        }

        read_frame(0);
    }
}
