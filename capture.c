
#include "utilities.h"
#include "thread.h"
#include "queue.h"

pthread_attr_t capture_sched_attr, process_sched_attr,write_sched_attr;
struct sched_param capture_param, process_param,write_param;

int main(int argc, char *argv[])
{

    if (argc > 1)
    {
        for (int i = 1; i < argc; i++)
        {
            syslog(LOG_INFO, "Argument %d: %s\n", i, argv[i]);

            if ((strcmp(argv[i], "--negative") == 0) || (strcmp(argv[i], "-n") == 0))
            {
                enable_negative = 1;
                syslog(LOG_INFO, "Negative effect enabled\n");
            }


            if ((strcmp(argv[i], "-f10") == 0))
            {
                frequency = F_10_Hz;
                syslog(LOG_INFO, "Negative effect enabled\n");
            }
        }
    }

    static char *dev_name;
    dev_name = "/dev/video0";
    open_device(dev_name);
    init_device(dev_name);
    start_capturing();

    frame_fifo_init(&read_to_process);
    frame_fifo_init(&process_to_save);

    Inital_frame_discard();
    if (sem_init(&CaptureThread, 0, 0))
    {
        syslog(LOG_INFO, "Failed to initialize CaptureThread semaphore\n");
        exit(-1);
    }
    if (sem_init(&ProcessThread, 0, 0))
    {
        syslog(LOG_INFO, "Failed to initialize ProcessThread semaphore\n");
        exit(-1);
    }
    if (sem_init(&FrameReady, 0, 0))
    {
        syslog(LOG_INFO, "Failed to initialize ProcessThread semaphore\n");
        exit(-1);
    }
    if (sem_init(&writeReady, 0, 0))
    {
        syslog(LOG_INFO, "Failed to initialize ProcessThread semaphore\n");
        exit(-1);
    }

    int max_prio = sched_get_priority_max(SCHED_FIFO);
    setup_timer();
    set_scheduler(&capture_sched_attr, &capture_param, max_prio,3);
    pthread_t caputre_thread;
    pthread_create(&caputre_thread,     // pointer to thread descriptor
                   &capture_sched_attr, // use FIFO RT max priority attributes
                   mainloop,            // thread function entry point
                   NULL);

    set_scheduler(&process_sched_attr, &process_param, (max_prio - 1),3);
    pthread_t process_image_thread;
    pthread_create(&process_image_thread, // pointer to thread descriptor
                   &process_sched_attr,   // use FIFO RT max priority attributes
                   process_image,         // thread function entry point
                   NULL);



    set_scheduler(&write_sched_attr, &write_param, (max_prio - 1),2);
    pthread_t write_thread;
    pthread_create(&write_thread, // pointer to thread descriptor
                   &write_sched_attr,   // use FIFO RT max priority attributes
                   write_Back,         // thread function entry point
                   NULL);

    pthread_join(caputre_thread, NULL);
    pthread_join(process_image_thread, NULL);
    pthread_join(write_thread, NULL);
    syslog(LOG_INFO,"Code Exection completed");

    stop_capturing();
    uninit_device();
    close_device();
}