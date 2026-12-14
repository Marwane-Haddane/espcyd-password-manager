#!/usr/bin/env python3
import sys, time, serial, serial.tools.list_ports
try:
    import pyperclip
except ImportError:
    pyperclip = None

def get_clipboard_text():
    if pyperclip:
        return pyperclip.paste()
    return ""

def main():
    ports = list(serial.tools.list_ports.comports())
    if not ports:
        print("No COM ports detected.")
        return
    port = ports[0].device
    ser = serial.Serial(port, 115200, timeout=0.1)
    print(f"Connected to {port}")
    while True:
        if ser.in_waiting > 0:
            line = ser.readline().decode('utf-8', errors='ignore').strip()
            print(f"[CYD] {line}")
            if "[CMD:REQUEST_CLIPBOARD:USERNAME]" in line:
                clip = get_clipboard_text()
                ser.write(f"SET_USER:{clip}
".encode('utf-8'))
            elif "[CMD:REQUEST_CLIPBOARD:PASSWORD]" in line:
                clip = get_clipboard_text()
                ser.write(f"SET_PASS:{clip}
".encode('utf-8'))
        time.sleep(0.05)

if __name__ == '__main__':
    main()
