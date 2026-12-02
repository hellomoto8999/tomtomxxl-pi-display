#!/usr/bin/env python3
"""Nightly software reboot of the TomTom (no physical access needed).

Run from a systemd timer at 04:00, when the dashboard is idle. The TomTom has
no RTC, so the Pi (which has the correct time) schedules it. A software reboot
works while the device's userspace is alive; a hung device needs the power
button. Use it as a cheap way to clear a slow memory leak.
"""
import os
import socket
import time

TT = os.environ.get("TT_IP", "10.13.37.10")


def main():
    try:
        s = socket.create_connection((TT, 23), 5)
        s.settimeout(3)
        time.sleep(0.5)
        try:
            while True:
                s.recv(4096)
        except OSError:
            pass
        s.sendall(b"busybox reboot\n")
        time.sleep(0.5)
        s.close()
        print("reboot requested")
    except OSError as e:
        print(f"reboot failed: {e}")


if __name__ == "__main__":
    main()
