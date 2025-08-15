import os
from datetime import datetime, timedelta


def parse_filename(fname):
    try:
        base = os.path.splitext(fname)[0]
        return datetime.strptime(base, "%H_%M_%S_%f")
    except:
        return None

# CONFIGURATION
folder_path = "./Orignal"  # change this to your actual folder path
file_times = []
for fname in os.listdir(folder_path):
    if fname.endswith(".ppm"):
        dt = parse_filename(fname)
        if dt:
            file_times.append(dt)
        else:
            print(f"Skipping file with invalid format: {fname}")

file_times.sort()
prev=99
prevs=""
count =0
for i in file_times:
    if prev == 99:
        prev = int(i.strftime("%S"))
        prevs = i.strftime("%H_%M_%S_%f")
    else:
        if (((prev +1) == int(i.strftime("%S"))) or  (prev == 59 and int(i.strftime("%S")) == 0)):
            prev = int(i.strftime("%S"))
            prevs = i.strftime("%H_%M_%S_%f")
        else:
            print(f"Missing second: {prevs} in file {i.strftime('%H_%M_%S_%f')}")
            prev = int(i.strftime("%S"))
            prevs = i.strftime("%H_%M_%S_%f")
            count=count+1

print(count)
            

