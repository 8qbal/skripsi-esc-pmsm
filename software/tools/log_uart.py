#!/usr/bin/env python3
"""Rekam telemetri firmware ke CSV. Ketik perintah firmware langsung di terminal.

Contoh: python3 log_uart.py /dev/ttyUSB0 uji_1000rpm.csv --hz 200
Butuh: pip install pyserial
"""
import argparse
import sys
import threading

import serial


def main():
    a = argparse.ArgumentParser()
    a.add_argument("port")
    a.add_argument("csv")
    a.add_argument("--hz", type=int, default=200)
    a = a.parse_args()

    with serial.Serial(a.port, 500000, timeout=0.5) as ser, open(a.csv, "x") as out:
        done = threading.Event()

        def reader():
            while not done.is_set():
                line = ser.readline().decode("ascii", "replace").strip()
                if line.startswith("t_ms,") or line[:1].isdigit() and line.count(",") == 13:
                    out.write(line + "\n")
                elif line:
                    print(line)

        t = threading.Thread(target=reader)
        t.start()
        ser.write(f"log {a.hz}\n".encode())
        try:
            for cmd in sys.stdin:
                ser.write(cmd.encode())
        except KeyboardInterrupt:
            pass
        finally:
            ser.write(b"stop\nlog 0\n")     # keluar dari skrip = motor dihentikan
            done.set()
            t.join()


if __name__ == "__main__":
    main()
