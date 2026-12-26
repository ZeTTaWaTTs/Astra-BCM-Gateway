#!/usr/bin/env python3
"""Tiny PC-side test client for TID Bridge V0.

Install dependency:
    pip install pyserial

Usage:
    python send_test.py COM5
or on Linux/macOS:
    python send_test.py /dev/ttyACM0
"""

import sys
import time
import serial

if len(sys.argv) != 2:
    raise SystemExit("Usage: python send_test.py <serial-port>")

port = sys.argv[1]
ser = serial.Serial(port, 115200, timeout=0.2)
time.sleep(1.2)

commands = [
    "PING",
    "STATUS",
    "BOOT",
    "TEXT|ASTRA ZT",
    "MEDIA|PLAY|LINKIN PARK|NUMB",
    "MEDIA|PAUSE|LINKIN PARK|NUMB",
]

for command in commands:
    print(f"> {command}")
    ser.write((command + "\n").encode("utf-8"))
    deadline = time.time() + 0.8
    while time.time() < deadline:
        line = ser.readline().decode("utf-8", errors="replace").strip()
        if line:
            print(f"< {line}")
    time.sleep(0.4)
