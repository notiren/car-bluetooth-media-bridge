"""Timestamp bridge output and forward commands typed on stdin."""

import argparse
import os
import sys
import threading
import time

import serial


def forward_commands(port):
    while data := os.read(sys.stdin.fileno(), 128):
        port.write(data.strip())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", help="USB serial device, e.g. /dev/cu.usbserial-0001")
    args = parser.parse_args()
    port = serial.Serial(baudrate=115200)
    port.port = args.port
    port.dtr = port.rts = False
    with port:
        threading.Thread(target=forward_commands, args=(port,), daemon=True).start()
        while True:
            line = port.readline().decode("utf-8", errors="replace").rstrip("\r\n")
            print(time.strftime("%H:%M:%S"), line, flush=True)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
    except serial.SerialException as error:
        sys.exit(str(error))
