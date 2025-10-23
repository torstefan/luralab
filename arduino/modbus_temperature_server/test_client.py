#!/usr/bin/env python3
"""
Simple Modbus TCP client to test the Arduino temperature server.

Requirements:
    pip install pymodbus

Usage:
    python test_client.py [IP_ADDRESS]

Example:
    python test_client.py 192.168.1.100
"""

import sys
import time
from pymodbus.client import ModbusTcpClient
from pymodbus.exceptions import ModbusException


def read_temperature_data(client, slave_id=1):
    """Read temperature and humidity from Arduino Modbus server."""
    try:
        # Read 3 holding registers starting at address 0
        result = client.read_holding_registers(address=0, count=3, slave=slave_id)

        if result.isError():
            print(f"Error reading registers: {result}")
            return None

        # Parse the registers
        temp_celsius = result.registers[0] / 10.0
        humidity = result.registers[1] / 10.0
        temp_fahrenheit = result.registers[2] / 10.0

        return {
            'celsius': temp_celsius,
            'fahrenheit': temp_fahrenheit,
            'humidity': humidity
        }

    except ModbusException as e:
        print(f"Modbus exception: {e}")
        return None
    except Exception as e:
        print(f"Unexpected error: {e}")
        return None


def main():
    # Get IP address from command line or use default
    if len(sys.argv) > 1:
        arduino_ip = sys.argv[1]
    else:
        arduino_ip = '192.168.1.100'

    port = 502
    slave_id = 1

    print("="*60)
    print(f"Modbus TCP Temperature Client")
    print(f"Connecting to: {arduino_ip}:{port}")
    print("="*60)

    # Create Modbus TCP client
    client = ModbusTcpClient(arduino_ip, port=port)

    try:
        # Connect to the Arduino
        if not client.connect():
            print(f"ERROR: Failed to connect to {arduino_ip}:{port}")
            print("Please check:")
            print("  - Arduino is powered on")
            print("  - Ethernet cable is connected")
            print("  - IP address is correct")
            print("  - Arduino and PC are on the same network")
            sys.exit(1)

        print(f"Connected successfully!\n")

        # Continuous reading loop
        print("Reading temperature data (Ctrl+C to stop)...\n")

        while True:
            data = read_temperature_data(client, slave_id)

            if data:
                print(f"Temperature: {data['celsius']:6.1f}°C  |  "
                      f"{data['fahrenheit']:6.1f}°F  |  "
                      f"Humidity: {data['humidity']:5.1f}%")
            else:
                print("Failed to read data from Arduino")

            time.sleep(2)  # Read every 2 seconds

    except KeyboardInterrupt:
        print("\n\nStopping client...")

    except Exception as e:
        print(f"\nUnexpected error: {e}")

    finally:
        # Close the connection
        client.close()
        print("Connection closed.")


if __name__ == "__main__":
    main()
