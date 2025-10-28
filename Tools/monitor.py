#!/usr/bin/env python3
"""
A simple serial port monitoring tool.
Sends data from stdin and prints received data to stdout.

Usage:
    python3 monitor.py <port> <baud_rate>

Example:
    python3 monitor.py /dev/ttyUSB0 115200
    python3 monitor.py /dev/ttyACM0 9600
"""

import sys
import serial
import time
import threading

def read_thread_func(ser, stop_event):
    """
    Thread function to continuously read from the serial port.
    """
    while not stop_event.is_set():
        try:
            # Read a line (waits for a newline or 1-second timeout)
            line = ser.readline()
            
            if line:
                try:
                    # Decode from bytes to string
                    # 'replace' handles any invalid UTF-8 characters
                    print(line.decode('utf-8', errors='replace'), end='')
                except UnicodeDecodeError as e:
                    print(f"[decode error: {e}] {line}")
                    
        except serial.SerialException as e:
            # Handle device disconnect
            print(f"\n--- Serial error in read thread: {e} ---")
            print("--- Type and press Enter to exit, or wait for reconnect... ---")
            stop_event.set() # Signal main thread to stop
        except Exception as e:
            # Handle other unexpected errors
            if not stop_event.is_set():
                print(f"\n--- Read thread error: {e} ---")
                stop_event.set()


def monitor_serial(port, baud_rate):
    """
    Connects to and monitors a serial port, with auto-reconnect.
    """
    ser = None
    
    try:
        while True:
            ser = None
            read_thread = None
            stop_event = threading.Event()

            print(f"--- Attempting to open port {port} at {baud_rate} baud. ---")
            
            try:
                # Open the serial port
                ser = serial.Serial(port, baud_rate, timeout=1)
                print(f"--- Port {port} opened successfully. ---")
                print("--- Type to send. Press Ctrl+C to stop. ---")
                
                # Start the read thread
                read_thread = threading.Thread(target=read_thread_func, args=(ser, stop_event))
                read_thread.start()
                
                # Main thread handles writing
                while not stop_event.is_set():
                    # Read a line from the user (blocking)
                    line_to_send = sys.stdin.readline()
                    
                    if not stop_event.is_set():
                        try:
                            # Send the user's line to the serial port
                            ser.write(line_to_send.encode('utf-8'))
                        except serial.SerialException as e:
                            print(f"\n--- Write error: {e} ---")
                            stop_event.set() # Stop threads and trigger reconnect
            
            except serial.SerialException as e:
                # Handle errors like "port not found" or "device disconnected"
                print(f"\n--- Serial error: {e} ---")
            except KeyboardInterrupt:
                # User pressed Ctrl+C
                print("\n--- Monitoring stopped by user. ---")
                break # Exit the main while True loop
            finally:
                # Clean up threads and close port
                if stop_event:
                    stop_event.set()
                if read_thread:
                    read_thread.join()
                if ser and ser.is_open:
                    ser.close()
                    print(f"--- Port {port} closed. ---")

            # If we're here, it's a disconnect, not a Ctrl+C
            if not ser:
                print("--- Retrying in 5 seconds... ---")
                time.sleep(5)
            
    except KeyboardInterrupt:
        # Handle Ctrl+C if it happens during the 5-second sleep
        print("\n--- Exiting. ---")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        print(__doc__)
        sys.exit(1)
        
    port_name = sys.argv[1]
    try:
        baud = int(sys.argv[2])
    except ValueError:
        print(f"Error: Invalid baud rate '{sys.argv[2]}'. Must be an integer.")
        sys.exit(1)
        
    monitor_serial(port_name, baud)

