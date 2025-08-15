#include "image.h"
#include "queue.h"
#define HRES_STR "320"
#define VRES_STR "240"
char ppm_header[] = "P6\n#9999999999 sec 9999999999 msec \n" HRES_STR " " VRES_STR "\n255\n";
char ppm_dumpname[50] = "frames/test00000000.ppm";
int frame_size = 230400;
unsigned char *pptr = NULL;
int size = 0;
int BlureThrehold = 120;
#define FRAME_BUFFER_SIZE (1280 * 960) // assuming max resolution, YUYV is 2 bytes per pixel
unsigned char RGB_Buffer[(FRAME_BUFFER_SIZE)];
unsigned char frame_copy_buffer[FRAME_BUFFER_SIZE];     // statically allocated
unsigned char previous_frame_buffer[FRAME_BUFFER_SIZE]; // statically allocated
unsigned char negative_frame[FRAME_BUFFER_SIZE];        // statically allocated
unsigned char diff[FRAME_BUFFER_SIZE];                  // statically allocated

// #define Debug
static inline int fast_abs(int x)
{
    return (x ^ (x >> 31)) - (x >> 31);
}

int count_pixel_difference(unsigned char *current, unsigned char *previous,
                           int x, int y, int width, int height,
                           int img_width, int img_height, int threshold)
{
    int pixel_diff_count = 0;

    // Clip bounds once
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (x + width > img_width)
        width = img_width - x;
    if (y + height > img_height)
        height = img_height - y;

    int stride = img_width * 3;                 // Bytes per row
    int start_offset = (y * img_width + x) * 3; // Starting byte offset

    for (int row = 0; row < height; row++)
    {
        unsigned char *curr_row = current + start_offset + row * stride;
        unsigned char *prev_row = previous + start_offset + row * stride;

        for (int col = 0; col < width; col++)
        {
            unsigned char *curr = &curr_row[col * 3];
            unsigned char *prev = &prev_row[col * 3];

            int diff_r = fast_abs(curr[0] - prev[0]);
            int diff_g = fast_abs(curr[1] - prev[1]);
            int diff_b = fast_abs(curr[2] - prev[2]);
            int diff_index = (row * width + col) * 3;

            if (diff_r > 50)
            {
                diff[diff_index] = 255;
            }
            else
            {
                diff[diff_index] = 0;
            }

            if (diff_g > 50)
            {
                diff[diff_index + 1] = 255;
            }
            else
            {
                diff[diff_index + 1] = 0;
            }

            if (diff_g > 50)
            {
                diff[diff_index + 2] = 255;
            }
            else
            {
                diff[diff_index + 2] = 0;
            }

            int pixel_total_diff = diff_r + diff_g + diff_b;

            pixel_diff_count += (pixel_total_diff > threshold);
        }
    }

    return pixel_diff_count;
}

void draw_red_rectangle(unsigned char *buffer, int x, int y, int width, int height, int img_width, int img_height)
{
    // Bounds checking
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (x + width > img_width)
        width = img_width - x;
    if (y + height > img_height)
        height = img_height - y;

    // Draw top and bottom horizontal lines
    for (int col = x; col < x + width; col++)
    {
        // Top line
        if (y >= 0 && y < img_height && col >= 0 && col < img_width)
        {
            int pixel_index = (y * img_width + col) * 3;
            buffer[pixel_index] = 255;   // R
            buffer[pixel_index + 1] = 0; // G
            buffer[pixel_index + 2] = 0; // B
        }

        // Bottom line
        int bottom_y = y + height - 1;
        if (bottom_y >= 0 && bottom_y < img_height && col >= 0 && col < img_width)
        {
            int pixel_index = (bottom_y * img_width + col) * 3;
            buffer[pixel_index] = 255;   // R
            buffer[pixel_index + 1] = 0; // G
            buffer[pixel_index + 2] = 0; // B
        }
    }

    // Draw left and right vertical lines
    for (int row = y; row < y + height; row++)
    {
        // Left line
        if (row >= 0 && row < img_height && x >= 0 && x < img_width)
        {
            int pixel_index = (row * img_width + x) * 3;
            buffer[pixel_index] = 255;   // R
            buffer[pixel_index + 1] = 0; // G
            buffer[pixel_index + 2] = 0; // B
        }

        // Right line
        int right_x = x + width - 1;
        if (row >= 0 && row < img_height && right_x >= 0 && right_x < img_width)
        {
            int pixel_index = (row * img_width + right_x) * 3;
            buffer[pixel_index] = 255;   // R
            buffer[pixel_index + 1] = 0; // G
            buffer[pixel_index + 2] = 0; // B
        }
    }
}

int countvalue(unsigned char *buffer, int x, int y, int width, int height, int img_width, int img_height)
{
    // Bounds checking
    int upperlimit = 140;
    int lowerlimit = 40;
    int pixel_count = 0;
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (x + width > img_width)
        width = img_width - x;
    if (y + height > img_height)
        height = img_height - y;

    for (int row = y; row < y + height; row++)
    {
        for (int col = x; col < x + width; col++)
        {
            int pixel_index = (row * img_width + col) * 3;
            if ((buffer[pixel_index] > lowerlimit && buffer[pixel_index] < upperlimit) &&
                (buffer[pixel_index + 1] > lowerlimit && buffer[pixel_index + 1] < upperlimit) &&
                (buffer[pixel_index + 2] > lowerlimit && buffer[pixel_index + 2] < upperlimit))
            {
                buffer[pixel_index] = 255;
                buffer[pixel_index + 1] = 0;
                buffer[pixel_index + 1] = 0;
                pixel_count++;
            }
        }
    }
    return pixel_count;
}

void yuv2rgb(int y, int u, int v, unsigned char *r, unsigned char *g, unsigned char *b)
{
    int r1, g1, b1;

    // replaces floating point coefficients
    int c = y - 16, d = u - 128, e = v - 128;

    // Conversion that avoids floating point
    r1 = (298 * c + 409 * e + 128) >> 8;
    g1 = (298 * c - 100 * d - 208 * e + 128) >> 8;
    b1 = (298 * c + 516 * d + 128) >> 8;

    // Computed values may need clipping.
    if (r1 > 255)
        r1 = 255;
    if (g1 > 255)
        g1 = 255;
    if (b1 > 255)
        b1 = 255;

    if (r1 < 0)
        r1 = 0;
    if (g1 < 0)
        g1 = 0;
    if (b1 < 0)
        b1 = 0;

    *r = r1;
    *g = g1;
    *b = b1;
}

void dump_ppm(const void *p, int size, struct timespec time, Image_Type image_type)
{
    static int image_count = 0;

    if (frame_fifo_push(&process_to_save, p, size, image_type, &time) == 0)
    {
        syslog(LOG_INFO, "failed image successfully\n");
    }

    if (image_type == Orignal)
    {
        image_count++;
        if (image_count > 1801)
        {
            DoNotAbort = 0;
        }
    }
}

void *process_image(void *threadp)
{
    int i, newi;
    int y_temp, y2_temp, u_temp, v_temp;
    int blankPlxel = 0;
    struct timespec frame_time;
    static int frame_initialized = 0;
    int FoundNextImage = 0;
    int FoundFirstImage = 0;
    int BlurPixelCount = 0;
    int imageAboveThreshold = 0;
    int diff_r = 0;
    int diff_g = 0;
    int diff_b = 0;
    struct tm *tm_info;
    while (DoNotAbort)
    {
        sem_wait(&ProcessThread);
        sem_wait(&FrameReady);

        syslog(LOG_INFO, "Task S2 Started\n");
        int frame_size1;
        char dumpname1[3], header1[3];
        Image_Type type;

        // frame_copy_buffer
        if (frame_fifo_pop(&read_to_process, frame_copy_buffer, &frame_size1, &type, &frame_time) == 0)
        {
            syslog(LOG_INFO, "No Frame\n");
            continue;
        }

        // clock_gettime(CLOCK_REALTIME, &frame_time);
        // Convert YUYV to RGB (your existing conversion code)
        for (i = 0, newi = 0; i < size; i += 4, newi += 6)
        {
            y_temp = (int)frame_copy_buffer[i];
            u_temp = (int)frame_copy_buffer[i + 1];
            y2_temp = (int)frame_copy_buffer[i + 2];
            v_temp = (int)frame_copy_buffer[i + 3];

            yuv2rgb(y_temp, u_temp, v_temp, &RGB_Buffer[newi], &RGB_Buffer[newi + 1], &RGB_Buffer[newi + 2]);
            yuv2rgb(y2_temp, u_temp, v_temp, &RGB_Buffer[newi + 3], &RGB_Buffer[newi + 4], &RGB_Buffer[newi + 5]);

            if (enable_negative)
            {
                // Apply negative effect
                negative_frame[newi] = 255 - RGB_Buffer[newi];
                negative_frame[newi + 1] = 255 - RGB_Buffer[newi + 1];
                negative_frame[newi + 2] = 255 - RGB_Buffer[newi + 2];
                negative_frame[newi + 3] = 255 - RGB_Buffer[newi + 3];
                negative_frame[newi + 4] = 255 - RGB_Buffer[newi + 4];
                negative_frame[newi + 5] = 255 - RGB_Buffer[newi + 5];
            }
        }

        // Simple frame subtraction for second hand detection
        int significant_pixels = 0;
        int pixel_diff;

        if (frequency == F_1_Hz)
        {
            char time_str[32];
            tm_info = localtime(&frame_time.tv_sec);
            int milliseconds = frame_time.tv_nsec / 1000000;
            snprintf(time_str, sizeof(time_str), "%02d_%02d_%02d_%03d", tm_info->tm_hour, tm_info->tm_min, tm_info->tm_sec, milliseconds);
            snprintf(ppm_dumpname, sizeof(ppm_dumpname), "Orignal/%s.ppm", time_str);
            int significant_pixels = count_pixel_difference(RGB_Buffer, previous_frame_buffer, 0, 0, 320, 240, 320, 240, 50);

            if (significant_pixels > 100) // Range for second hand
            {
                FoundNextImage = 1;
                syslog(LOG_INFO, "found significant_pixels %d file name %s", significant_pixels, ppm_dumpname);
                // dump_ppm(diff, frame_size, frame_time, Diff);
            }
            else
            {
                if (significant_pixels < 40)
                {
                    if (FoundNextImage == 1)
                    {
                        FoundNextImage = 0;
                        syslog(LOG_INFO, "saved significant_pixels %d file name %s", significant_pixels, ppm_dumpname);
                        dump_ppm(RGB_Buffer, frame_size, frame_time, Orignal);
                        if (enable_negative)
                        {
                            dump_ppm(negative_frame, frame_size, frame_time, Negative);
                        }
                    }
                }
            }
        }

        else if (frequency == F_10_Hz)
        {
            char time_str[32];
            tm_info = localtime(&frame_time.tv_sec);
            int milliseconds = frame_time.tv_nsec / 1000000;
            snprintf(time_str, sizeof(time_str), "%02d_%02d_%02d_%03d", tm_info->tm_hour, tm_info->tm_min, tm_info->tm_sec, milliseconds);
            snprintf(ppm_dumpname, sizeof(ppm_dumpname), "Orignal/%s.ppm", time_str);

            draw_red_rectangle(RGB_Buffer, 225, 115, 30, 40, 320, 240);          // Draw rectangle on the frame
            BlurPixelCount = countvalue(RGB_Buffer, 225, 115, 30, 40, 320, 240); // Draw rectangle on the frame
            int significant_pixels1 = count_pixel_difference(RGB_Buffer, previous_frame_buffer, 225, 115, 30, 40, 320, 240, 60);

            if ((significant_pixels1 > 170)) // Range for second hand
            {
                if (FoundFirstImage)
                {
                    imageAboveThreshold = 1;
                    if (BlurPixelCount < BlureThrehold)
                    {
                        syslog(LOG_INFO, "first condition  significant_pixels1 %d BlurPix %d %s\t\t", significant_pixels1, BlurPixelCount, ppm_dumpname);
                        dump_ppm(RGB_Buffer, frame_size, frame_time, Orignal);
                        if (enable_negative)
                        {
                            dump_ppm(negative_frame, frame_size, frame_time, Negative);
                        }
                        imageAboveThreshold = 0;
                    }
                    else
                    {
                        syslog(LOG_INFO, "first condition fail  significant_pixels1 %d BlurPix %d %s\t\t", significant_pixels1, BlurPixelCount, ppm_dumpname);
#ifdef Debug
                        dump_ppm(RGB_Buffer, frame_size, frame_time, Dublicate);
#endif
                    }
                }
            }
            else
            {
                if ((FoundFirstImage == 1) && (imageAboveThreshold == 1))
                {
                    if (BlurPixelCount < BlureThrehold)
                    {
                        syslog(LOG_INFO, "second condition  significant_pixels1 %d BlurPix %d %s\t\t", significant_pixels1, BlurPixelCount, ppm_dumpname);
                        dump_ppm(RGB_Buffer, frame_size, frame_time, Orignal);
                        if (enable_negative)
                        {
                            dump_ppm(negative_frame, frame_size, frame_time, Negative);
                        }
                        imageAboveThreshold = 0;
                    }
                    else
                    {
                        syslog(LOG_INFO, "second condition fail significant_pixels1 %d BlurPix %d %s\t\t", significant_pixels1, BlurPixelCount, ppm_dumpname);
#ifdef Debug
                        dump_ppm(RGB_Buffer, frame_size, frame_time, Dublicate);
#endif
                    }
                }
                else
                {
                    syslog(LOG_INFO, "outside condition fail  significant_pixels1 %d BlurPix %d %s\t\t", significant_pixels1, BlurPixelCount, ppm_dumpname);
#ifdef Debug
                    dump_ppm(RGB_Buffer, frame_size, frame_time, Dublicate);
#endif
                }
                FoundFirstImage = 1;
            }
        }

        // Update previous frame buffer for next comparison
        memcpy(previous_frame_buffer, RGB_Buffer, frame_size);
        syslog(LOG_INFO, "Task S2 Ended\n");
    }

    fflush(stderr);
    fflush(stdout);
}

void *write_Back(void *threadp)
{
    unsigned char Buffer[FRAME_BUFFER_SIZE]; // statically allocated
    char time_str[32];
    int size;

    struct tm *tm_info;
    Image_Type image_type;
    int dumpfd, total, written;
    struct timespec time;
    int quit = 10;
    int goBack = 1;

    while ((DoNotAbort == 1) || (quit > 0))
    {
        usleep(10000); // Sleep for 10ms
        syslog(LOG_INFO, "Task S3 released");
        if (frame_fifo_pop(&process_to_save, Buffer, &size, &image_type, &time) == 1)
        {
            syslog(LOG_INFO, "Task S3 found image");
            tm_info = localtime(&time.tv_sec);
            int milliseconds = time.tv_nsec / 1000000;
            snprintf(time_str, sizeof(time_str), "%02d_%02d_%02d_%03d", tm_info->tm_hour, tm_info->tm_min, tm_info->tm_sec, milliseconds);

            if (image_type == Negative)
            {
                snprintf(ppm_dumpname, sizeof(ppm_dumpname), "Negative/%s.ppm", time_str);
            }
            else if (image_type == Orignal)
            {

                snprintf(ppm_dumpname, sizeof(ppm_dumpname), "Orignal/%s.ppm", time_str);
            }
            else
            {
                syslog(LOG_INFO, "Unknown image type, using default name\n");
                continue;
                ;
            }

            // syslog(LOG_INFO, "file name is %s data retireve is %s\n",ppm_dumpname,time_str);

            dumpfd = open(ppm_dumpname, O_WRONLY | O_NONBLOCK | O_CREAT, 0666);
            if (dumpfd < 0)
            {
                syslog(LOG_INFO, "Failed to open file for writing %s\n", ppm_dumpname);
                continue;
                ;
            }
            tm_info = localtime(&time.tv_sec);
            snprintf(&ppm_header[4], 11, "%02d:%02d:%02d", tm_info->tm_hour, tm_info->tm_min, tm_info->tm_sec);
            snprintf(&ppm_header[19], 11, "%010d", (int)(time.tv_nsec / 1000000));
            snprintf(&ppm_header[29], sizeof(ppm_header) - 29, " msec \n" HRES_STR " " VRES_STR "\n255\n");

            written = write(dumpfd, ppm_header, sizeof(ppm_header) - 1);
            total = 0;

            // Write image data
            do
            {
                written = write(dumpfd, Buffer + total, size - total);
                if (written < 0)
                {
                    perror("Write failed");
                    close(dumpfd);
                    continue;
                }
                total += written;
            } while (total < size);

            close(dumpfd);
        }

        if (DoNotAbort == 0)
        {
            quit--;
        }
        syslog(LOG_INFO, "Task S3 Ended released");
    }
}

int read_frame(int useFrame)
{
    struct v4l2_buffer buf;
    CLEAR(buf);

    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;

    if (-1 == xioctl(fd, VIDIOC_DQBUF, &buf))
    {
        switch (errno)
        {
        case EAGAIN:
            return 0;
        case EIO:
            return 0;
        default:
            syslog(LOG_INFO, "mmap failure\n");
            errno_exit("VIDIOC_DQBUF");
        }
    }

    if (useFrame == 1)
    {
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);

        frame_fifo_push(&read_to_process, buffers[buf.index].start, buf.bytesused, Orignal, &ts);
        sem_post(&FrameReady);

        // // Copy the data to global static buffer
        // if (buf.bytesused <= FRAME_BUFFER_SIZE)
        // {
        //     memcpy(frame_copy_buffer, buffers[buf.index].start, buf.bytesused);
        // }
        // else
        // {
        //     syslog(LOG_INFO, "Frame too large for static buffer\n");
        //     return 0;
        // }
    }
    // Set global pointer to use copied buffer
    // pptr = frame_copy_buffer;
    size = buf.bytesused;

    // Requeue the buffer
    if (-1 == xioctl(fd, VIDIOC_QBUF, &buf))
        syslog(LOG_INFO, "VIDIOC_QBUF 2");

    return 1;
}
