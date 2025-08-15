# Time_synchronome_real_time_system

In real-time systems, accurate timekeeping and synchronization are fundamental. Whether in embedded systems, automation, communication networks, or computer vision applications, maintaining precise timing ensures correct operation, coordination between components, and consistent data capture. Without accurate time, systems may produce unreliable results, exhibit unpredictable behavior, or fail to align with external events or processes.

Time Synchronome is a project developed to demonstrate the importance and implementation of time-accurate image acquisition in embedded systems. It runs on a Raspberry Pi connected to a 30 FPS Logitech USB camera and is capable of capturing and storing frames that are synchronized precisely with real-world time. The system operates in two modes:

- 1 Hz Mode: Captures one frame per second of an analog clock, ensuring that the image of the second hand is sharp and blur-free at each tick.
- 10 Hz Mode: Captures frames of a digital clock every 100 milliseconds, accurately recording rapidly changing digits.

The captured images are saved in PPM format, each with a timestamp that matches the time of acquisition. Additionally, the system includes a configurable option to store a negative (color-inverted) version of each frame, offering flexibility for visualization or analysis.

## System Capabilities

- The system can run two services concurrently on a single CPU core.

- The system can operate at a frequency of 1 Hz while capturing non-blurry, unique frames with monotonically increasing timestamps in seconds.

- The system can store captured frames in PPM format, with filenames/timestamps that match the actual capture time.

- The system can capture at least 1801 frames at both 10 Hz and 1 Hz acquisition rates.
- The system provides an enable/disable option to store the negative (inverted) version of the acquired frames.
- The system can operate at a frequency of 10 Hz, capturing non-blurry, unique frames with monotonically increasing timestamps at a resolution of 0.1 seconds (1/10th of a second).

## Hardware used
- Raspberry Pi 4 Model B (4GB)
- Logitech C270 HD WEBCAM


## System Block Digram

![](./images/bloc_di.png)

The system consists of a Raspberry Pi 4 and a Logitech C270 HD WEBCAM which work at 30FPS. The program on the Rpi works on the consist of three services S1, S2 and S3. The service S1 and S2 are real time services and run on the same core where S1 has the higher priority than S2. The Service S3 is the Best Effort Service. Service S1 communicates with the Camera with the V4L2 interface and sends data to Service S2 via a FIFO Queue.  The Service S2 takes the Frame From Queue and then it processes it and if the image is selected then pushes the image to another queue so that services S3 can save it. Also there is a timer that releases the services S1 and S2 at every  33,333,333 ns or 33.333333 ms. The system diagram for 1Hz and 10 Hz are same.

## Flowchart

### Seervice 1
![](./images/1.png)

For both the mode of 1Hz and 10Hz the service remains the same. It captures the frame for the camera and pushes it in the read_to_process queue and the service ends and waits for the timer to release it again.


### Seervice 2
![](./images/2.png)

The work for the service S2 is a little bit different in both the modes and they are as follows




- 1 Hz Mode: 

The service checks whether there is any frame in the read_to_process queue. If not, it exits and waits for the timer to release it again. If a frame is available, it takes the oldest one and converts its format from YUYV to RGB. If the negative frame conversion feature is enabled, it also converts the image to its negative and stores it in another buffer.

If it is the first frame, it stores it as the previous frame, then exits and waits for the timer to release it again. If it is not the first frame, it compares the current image with the previous image by calculating the absolute difference for the R, G, and B values of each pixel. It then checks if the sum of these differences is greater than 30. If so, the pixel is considered different, and it is counted as such. This is done for all pixels, and the total is saved.

To determine if the image is non-blurry and contains a new second-hand position, the following logic is applied:

The system checks whether the number of different pixels in the current image is greater than a threshold. If it is, the image is marked as "greater than threshold." If the number of different pixels in the current image is less than the threshold, the system then checks whether the previous image had a number of different pixels greater than the threshold. If so, it pushes both the current frame and the negative frame buffer to the process_to_save queue and marks the current image as "less than threshold".

Finally, At the end of the service the previous image is replaced with the current image, and the service exits to wait for the timer to release it again.








- 10 Hz Mode: 

The service checks whether there is any frame in the read_to_process queue. If not, it exits and waits for the timer to release it again. If a frame is available, it takes the oldest one and converts its format from YUYV to RGB. If the negative frame conversion feature is enabled, it also converts the image to its negative and stores it in another buffer.

If it is the first frame, it stores it as the previous frame, then exits and waits for the timer to release it again. If it is not the first frame, it compares the current image with the previous image by calculating the absolute difference for the R, G, and B values of each pixel. It then checks if the sum of these differences is greater than 30. If so, the pixel is considered different, and it is counted as such. This is done for a section of the image where the digit after the second for the 1/10th is located. Also for the same section it calculates the number pixel which appears in a blur image. 

To determine if the image is non-blurry and contains a new 1/10th digit  position, the following logic is applied:

The system checks whether the number of different pixels in the current image is greater than a threshold 
- If yes then it checks for blurriness 
    - if it is less than threshold the frame is pushed in the process_to_save with negative image if enabled and marked as previous image below the threshold
    - If no then the image is marked as previous image above the threshold
- If not it check if the previous image is greater than threshold 
    -  If yes then it check the blurriness
        - if it is less than threshold the frame is pushed in the process_to_save with negative image if enabled and marked as previous image below the threshold

Finally, At the end of the service the previous image is replaced with the current image, and the service exits to wait for the timer to release it again.

### Seervice 3
![](./images/3.png)

Service 3 is a *best effort service*. It checks if there is any image in the process_to_save queue continuously if yes then it saves it. 


## Measured Analysis
![](./images/g1.png)
![](./images/g2.png)

The service Dispatch period was configured to be 33333.33µs and the average came to be 33333.34µs but it had the maximum jitter of 361.34 µs

![](./images/g3.png)
The Execution time of the Services 1 was measured using syslog and the average execution time came out to be 579.56 µs and the max jitter was 2328.44µs and the worst case execution time was  3008.0 µs or 3.008ms


![](./images/g4.png)

The Execution time of the Services 2 was measured using syslog and the average execution time came out to be 4079.51 µs and the max jitter was 3162.49µs and the worst execution time is 7242.0µs

## Theoretical Analysis Using cheder
![](./images/g5.png)

Since Rate Monotonic (RM) scheduling works on discrete timing, the computation time CCC for S1 is taken as 4 ms, although in practice it was measured as 3008.0 µs (or 3.008 ms). Similarly, the computation time CCC for S2 is taken as 8 ms, while the practical value was 7242.0 µs (or 7.242 ms). The total CPU utilization is 36.36%, which is well within the Least Upper Bound (LUB) for RM with two services, which is 82.8%. As a result the System is feasible and it is safe as no deadline is missed.

## Results
The result for 1Hz can be found in [F1](./F1/) and the Result for the 10Hz can be found in  [F10](./F10/)

## Note
 - For red rectangle in 10Hz you can adjust the coordinate in file [Image.c line 339 to 441](./image.c#L339) change in every line

- [Analog clock](https://www.visnos.com/demos/clock)
- [Digital clock](https://springdalerobotics.com/clock)

## How to run the code

Enter follwoing commonad in the termianl in the same folder 

```
make && sudo sudo ./capture 
```

Add following flag if needed

To store negative of the image

```
-n
```
 To run it in 10Hz Mode
```
-f10
```