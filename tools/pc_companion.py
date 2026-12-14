#!/usr/bin/env python3
"""
CYD ESP32 Password Manager - PC Companion Tool
----------------------------------------------
This Python script connects to your ESP32 CYD Password Manager over USB Serial (COM port)
to support bi-directional clipboard sharing and testing.

Requirements:
  pip install pyserial pyperclip
"""

import sys
import time
import serial
import serial.tools.list_ports

try:
  import pyperclip
except ImportError:
  pyperclip = None


def get_clipboard_text():
  """Get text currently on PC clipboard."""
  if pyperclip:
    return pyperclip.paste()
  try:
    import tkinter as tk

    root = tk.Tk()
    root.withdraw()
    text = root.clipboard_get()
    root.destroy()
    return text
  except Exception:
    return ""


def find_esp32_port():
  """Find serial port matching ESP32 CH340 or CP210x."""
  ports = list(serial.tools.list_ports.comports())
  if not ports:
    print("[-] No serial COM ports detected on your PC.")
    return None

  print("[+] Available COM Ports:")
  for idx, p in enumerate(ports):
    print(f"    [{idx + 1}] {p.device} - {p.description}")

  if len(ports) == 1:
    print(f"[+] Auto-selecting {ports[0].device}")
    return ports[0].device

  choice = input(
      f"\nSelect COM port (1-{len(ports)}) or enter port name [1]: "
  ).strip()
  if not choice:
    return ports[0].device
  if choice.isdigit() and 1 <= int(choice) <= len(ports):
    return ports[int(choice) - 1].device
  return choice


def main():
  print("=" * 60)
  print("   CYD ESP32 PASSWORD MANAGER - PC COMPANION TOOL")
  print("=" * 60)

  port = find_esp32_port()
  if not port:
    sys.exit(1)

  try:
    ser = serial.Serial(port, 115200, timeout=0.1)
    print(f"[+] Connected to {port} at 115200 baud.")
  except Exception as e:
    print(f"[-] Failed to open {port}: {e}")
    sys.exit(1)

  print(
      "\n[+] Listening for CYD events (e.g. 'COPY PC' button taps on CYD)..."
  )
  print("[+] Commands available:")
  print("    u : Send current PC clipboard as Username")
  print("    p : Send current PC clipboard as Password")
  print("    l : Send custom Label")
  print("    q : Quit\n")

  try:
    while True:
      # Read incoming lines from ESP32
      if ser.in_waiting > 0:
        line = ser.readline().decode("utf-8", errors="replace").strip()
        if line:
          print(f"[CYD] {line}")

          # Automatic response when CYD requests clipboard
          if "[CMD:REQUEST_CLIPBOARD:USERNAME]" in line:
            clip = get_clipboard_text()
            print(f"[PC -> CYD] Sending clipboard as Username: {clip}")
            ser.write(f"SET_USER:{clip}\n".encode("utf-8"))

          elif "[CMD:REQUEST_CLIPBOARD:PASSWORD]" in line:
            clip = get_clipboard_text()
            print(f"[PC -> CYD] Sending clipboard as Password: {clip}")
            ser.write(f"SET_PASS:{clip}\n".encode("utf-8"))

          elif "[AUTO_TYPE_DATA]:" in line:
            data = line.replace("[AUTO_TYPE_DATA]:", "")
            print(f"[CYD PASTE EVENT] Received credentials: {data}")

      time.sleep(0.05)

  except KeyboardInterrupt:
    print("\n[+] Exiting PC companion.")
  finally:
    ser.close()


if __name__ == "__main__":
  main()

