#include "utilities.h"

#define HRES 320
#define VRES 240

unsigned int n_buffers;

void init_mmap(char *dev_name)
{
    struct v4l2_requestbuffers req;

    CLEAR(req);

    req.count = NUMBER_OF_BUFFER;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;

    if (-1 == xioctl(fd, VIDIOC_REQBUFS, &req))
    {
        if (EINVAL == errno)
        {
            fprintf(stderr, "%s does not support "
                            "memory mapping\n",
                    dev_name);
            exit(EXIT_FAILURE);
        }
        else
        {
            errno_exit("VIDIOC_REQBUFS");
        }
    }

    if (req.count < 2)
    {
        fprintf(stderr, "Insufficient buffer memory on %s\n", dev_name);
        exit(EXIT_FAILURE);
    }

    buffers = calloc(req.count, sizeof(*buffers));

    if (!buffers)
    {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_FAILURE);
    }

    for (n_buffers = 0; n_buffers < req.count; ++n_buffers)
    {
        struct v4l2_buffer buf;

        CLEAR(buf);

        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = n_buffers;

        if (-1 == xioctl(fd, VIDIOC_QUERYBUF, &buf))
            errno_exit("VIDIOC_QUERYBUF");

        buffers[n_buffers].length = buf.length;
        buffers[n_buffers].start =
            mmap(NULL /* start anywhere */,
                 buf.length,
                 PROT_READ | PROT_WRITE /* required */,
                 MAP_SHARED /* recommended */,
                 fd, buf.m.offset);

        if (MAP_FAILED == buffers[n_buffers].start)
            errno_exit("mmap");
    }
}

void open_device(char *dev_name)
{
    struct stat st;

    // Check if the device file exists and retrieve its status
    if (-1 == stat(dev_name, &st))
    {
        fprintf(stderr, "Cannot identify '%s': %d, %s\n",
                dev_name, errno, strerror(errno));
        exit(EXIT_FAILURE);
    }

    // Check if the file is a character device (e.g., video device that streams data)
    if (!S_ISCHR(st.st_mode))
    {
        fprintf(stderr, "%s is no device\n", dev_name);
        exit(EXIT_FAILURE);
    }

    // Open the device file for read/write access in non-blocking mode
    fd = open(dev_name, O_RDWR /* required */ | O_NONBLOCK, 0);
    if (-1 == fd)
    {
        fprintf(stderr, "Cannot open '%s': %d, %s\n",
                dev_name, errno, strerror(errno));
        exit(EXIT_FAILURE);
    }
}

void init_device(char *dev_name)
{
    struct v4l2_capability cap;
    struct v4l2_cropcap cropcap;
    struct v4l2_crop crop;
    unsigned int min;

    // Query device capabilities, exit if device is not V4L2 compatible
    if (-1 == xioctl(fd, VIDIOC_QUERYCAP, &cap))
    {
        if (EINVAL == errno)
        {
            fprintf(stderr, "%s is no V4L2 device\n",
                    dev_name);
            exit(EXIT_FAILURE);
        }
        else
        {
            errno_exit("VIDIOC_QUERYCAP");
        }
    }

    // Check if device supports video capture
    if (!(cap.capabilities & V4L2_CAP_VIDEO_CAPTURE))
    {
        fprintf(stderr, "%s is no video capture device\n",
                dev_name);
        exit(EXIT_FAILURE);
    }

    // Check if device supports streaming I/O
    if (!(cap.capabilities & V4L2_CAP_STREAMING))
    {
        fprintf(stderr, "%s does not support streaming i/o\n",
                dev_name);
        exit(EXIT_FAILURE);
    }

    /* Select video input, video standard and tune here. */
    CLEAR(cropcap);
    cropcap.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (0 == xioctl(fd, VIDIOC_CROPCAP, &cropcap))
    {
        crop.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        crop.c = cropcap.defrect; /* reset to default */

        if (-1 == xioctl(fd, VIDIOC_S_CROP, &crop))
        {
            switch (errno)
            {
            case EINVAL:
                break;
            default:
                break;
            }
        }
    }

    // set the format of image that is taken
    CLEAR(fmt);
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = HRES;
    fmt.fmt.pix.height = VRES;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    fmt.fmt.pix.field = V4L2_FIELD_NONE;
    if (-1 == xioctl(fd, VIDIOC_S_FMT, &fmt))
        errno_exit("VIDIOC_S_FMT");

    /* Buggy driver paranoia. */
    // Adjust bytesperline and sizeimage
    min = fmt.fmt.pix.width * 2;
    if (fmt.fmt.pix.bytesperline < min)
        fmt.fmt.pix.bytesperline = min;
    min = fmt.fmt.pix.bytesperline * fmt.fmt.pix.height;
    if (fmt.fmt.pix.sizeimage < min)
        fmt.fmt.pix.sizeimage = min;

    init_mmap(dev_name);
}

void start_capturing(void)
{
    unsigned int i;
    enum v4l2_buf_type type;
    // confiugre buffer for streaming data
    for (i = 0; i < n_buffers; ++i)
    {
        struct v4l2_buffer buf;

        CLEAR(buf);
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;

        if (-1 == xioctl(fd, VIDIOC_QBUF, &buf))
            errno_exit("VIDIOC_QBUF");
    }

    // Start caprureing data into buffer
    type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (-1 == xioctl(fd, VIDIOC_STREAMON, &type))
        errno_exit("VIDIOC_STREAMON");
}

void stop_capturing(void)
{
    enum v4l2_buf_type type;

    type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (-1 == xioctl(fd, VIDIOC_STREAMOFF, &type))
        errno_exit("VIDIOC_STREAMOFF");
}

void uninit_device(void)
{
    unsigned int i;

    for (i = 0; i < n_buffers; ++i)
        if (-1 == munmap(buffers[i].start, buffers[i].length))
            errno_exit("munmap");

    free(buffers);
}

void close_device(void)
{
    if (-1 == close(fd))
        errno_exit("close");

    fd = -1;
}

void timer_handler(int sig, siginfo_t *si, void *uc)
{
    struct timespec current_time;
    syslog(LOG_INFO,"Task Dispatched");
    sem_post(&CaptureThread);
    sem_post(&ProcessThread);
    sem_post(&writeReady);
}

#define SIG_TIMER (SIGRTMIN + 1)
timer_t my_timer;
#define TIMER_PERIOD_MS 50
#define NSEC_PER_MSEC 1000000
int setup_timer(void)
{
    struct sigaction sa;
    struct sigevent sev;
    struct itimerspec its;
    // // Configure the signal handler
    // Setup signal handler for timer signal
    memset(&sa, 0, sizeof(sa));
    // SA_SIGINFO flag tells the system to use sa_sigaction instead of sa_handler
    sa.sa_flags = SA_SIGINFO;
    sa.sa_sigaction = timer_handler;
    sigemptyset(&sa.sa_mask);
    // registers the signal and associates it with the timer_handler
    if (sigaction(SIG_TIMER, &sa, NULL) == -1)
    {
        perror("sigaction");
        return -1;
    }
    // // Create a POSIX timer and deliver signal on timmer exipers
    memset(&sev, 0, sizeof(sev));
    sev.sigev_notify = SIGEV_SIGNAL;
    sev.sigev_signo = SIG_TIMER;
    sev.sigev_value.sival_ptr = &my_timer;
    if (timer_create(CLOCK_MONOTONIC, &sev, &my_timer) == -1)
    {
        perror("timer_create");
        return -1;
    }
    // Set timer interval and initial expiration
    // if (frequency == F_1_Hz)
    // {
    //     its.it_value.tv_nsec = TIMER_PERIOD_MS * NSEC_PER_MSEC;
    //     its.it_interval.tv_nsec = TIMER_PERIOD_MS * NSEC_PER_MSEC;
    // }

    // if (frequency == F_10_Hz)
    // {
    its.it_value.tv_nsec = 33333333;
    its.it_interval.tv_nsec = 33333333;
    // }

    its.it_value.tv_sec = 0;
    its.it_interval.tv_sec = 0;
    if (timer_settime(my_timer, 0, &its, NULL) == -1)
    {
        perror("timer_settime");
        return -1;
    }
    return 0;
}

void set_scheduler(pthread_attr_t *fifo_sched_attr, struct sched_param *fifo_param, int Priority,int cpu)
{
    int max_prio, scope, rc, cpuidx;
    cpu_set_t cpuset;

    // Initialize the pthread attributes
    pthread_attr_init(fifo_sched_attr);
    pthread_attr_setinheritsched(fifo_sched_attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(fifo_sched_attr, SCHED_FIFO);

    // Set CPU affinity
    CPU_ZERO(&cpuset);
    cpuidx = cpu;
    CPU_SET(cpuidx, &cpuset);
    pthread_attr_setaffinity_np(fifo_sched_attr, sizeof(cpu_set_t), &cpuset);

    // Set priority

    fifo_param->sched_priority = Priority;

    // Set scheduler for current process
    if ((rc = sched_setscheduler(getpid(), SCHED_FIFO, fifo_param)) < 0)
        perror("sched_setscheduler");

    // Set thread scheduling parameters
    pthread_attr_setschedparam(fifo_sched_attr, fifo_param);
}
