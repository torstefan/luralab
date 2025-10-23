# Modbus TCP Temperature Server for Arduino Uno

This project implements a Modbus TCP server on an Arduino Uno with Ethernet shield that reads temperature data from a DHT22 sensor and makes it available to Modbus clients over the network.

## Hardware Requirements

- **Arduino Uno**
- **Ethernet Shield** (W5100 or W5500 based)
- **DHT22 Temperature/Humidity Sensor** (also works with DHT11)
- **10kΩ Pull-up Resistor** (often included with DHT22 modules)
- **Jumper wires**
- **Ethernet cable**

## Wiring Connections

### DHT22 Sensor to Arduino

```
DHT22 Pin 1 (VCC)  →  Arduino 5V
DHT22 Pin 2 (DATA) →  Arduino Digital Pin 2
DHT22 Pin 3 (NC)   →  Not connected
DHT22 Pin 4 (GND)  →  Arduino GND
```

**Note:** Connect a 10kΩ resistor between DHT22 Pin 1 (VCC) and Pin 2 (DATA) as a pull-up resistor. Many DHT22 breakout modules have this resistor built-in.

### Ethernet Shield

Simply stack the Ethernet shield on top of the Arduino Uno. Connect an Ethernet cable from the shield to your network switch/router.

## Software Requirements

### Arduino IDE

Download and install the [Arduino IDE](https://www.arduino.cc/en/software) (version 1.8.x or 2.x).

### Required Libraries

Install the following libraries via Arduino IDE Library Manager (Sketch → Include Library → Manage Libraries):

1. **ArduinoModbus** by Arduino
   - Search for "ArduinoModbus"
   - Install the latest version

2. **DHT sensor library** by Adafruit
   - Search for "DHT sensor library"
   - Install the latest version
   - Also install the dependency: "Adafruit Unified Sensor"

3. **Ethernet** library
   - Usually pre-installed with Arduino IDE
   - If not, search for "Ethernet" by Arduino

## Configuration

### Network Settings

Edit the following lines in `modbus_temperature_server.ino` to match your network:

```cpp
IPAddress ip(192, 168, 1, 100);      // Arduino's IP address
IPAddress subnet(255, 255, 255, 0);  // Subnet mask
IPAddress gateway(192, 168, 1, 1);   // Gateway/router IP
```

**Important:** Choose an IP address that:
- Is in the same subnet as your network
- Doesn't conflict with other devices (use DHCP reservation or a static IP outside DHCP range)

### Sensor Pin

If you need to connect the DHT22 to a different pin, change:

```cpp
#define DHTPIN 2  // Change to your desired pin
```

## Modbus Register Map

The server exposes the following Modbus holding registers:

| Register | Description | Format | Example |
|----------|-------------|--------|---------|
| 0 | Temperature (Celsius) | Temp × 10 | 235 = 23.5°C |
| 1 | Humidity | Humidity × 10 | 655 = 65.5% |
| 2 | Temperature (Fahrenheit) | Temp × 10 | 745 = 74.5°F |

**Note:** Values are multiplied by 10 to preserve one decimal place using integer registers.

## Installation & Upload

1. Open `modbus_temperature_server.ino` in Arduino IDE
2. Select your board: **Tools → Board → Arduino AVR Boards → Arduino Uno**
3. Select the correct port: **Tools → Port → [Your Arduino Port]**
4. Click **Upload** button or press `Ctrl+U` (Windows/Linux) or `Cmd+U` (Mac)
5. Open **Serial Monitor** (`Ctrl+Shift+M`) at 9600 baud to view debug output

## Testing with Modbus Clients

### Using ModPoll (Command Line)

Download [ModPoll](https://www.modbusdriver.com/modpoll.html) and run:

```bash
# Read all 3 registers
modpoll -m tcp -a 1 -r 0 -c 3 192.168.1.100

# Read only temperature (Celsius)
modpoll -m tcp -a 1 -r 0 -c 1 192.168.1.100
```

### Using Python pymodbus

```python
from pymodbus.client import ModbusTcpClient

# Connect to Arduino
client = ModbusTcpClient('192.168.1.100', port=502)
client.connect()

# Read holding registers
result = client.read_holding_registers(address=0, count=3, slave=1)

if not result.isError():
    temp_celsius = result.registers[0] / 10.0
    humidity = result.registers[1] / 10.0
    temp_fahrenheit = result.registers[2] / 10.0

    print(f"Temperature: {temp_celsius}°C ({temp_fahrenheit}°F)")
    print(f"Humidity: {humidity}%")

client.close()
```

### Using QModMaster (GUI)

1. Download and install [QModMaster](https://sourceforge.net/projects/qmodmaster/)
2. Configure connection:
   - Mode: TCP
   - IP Address: 192.168.1.100
   - Port: 502
   - Slave ID: 1
3. Add registers to read:
   - Function Code: 0x03 (Read Holding Registers)
   - Start Address: 0
   - Number of Registers: 3

## Troubleshooting

### Ethernet Shield Not Detected

**Error:** "Ethernet shield not found!"

**Solution:**
- Ensure the Ethernet shield is properly seated on the Arduino
- Check that the shield is compatible (W5100/W5500)
- Verify the shield is not damaged

### Cannot Connect from Modbus Client

**Symptoms:** Connection timeout or refused

**Solutions:**
1. **Verify network connectivity:**
   - Check Serial Monitor for the assigned IP address
   - Ping the Arduino: `ping 192.168.1.100`

2. **Check IP configuration:**
   - Ensure the IP address is in the correct subnet
   - Verify no IP conflicts with other devices

3. **Firewall:**
   - Ensure your PC's firewall allows connections on port 502

4. **Cable:**
   - Verify Ethernet cable is properly connected
   - Check Serial Monitor for "Ethernet cable is not connected" warning

### Sensor Reading Errors

**Error:** "Failed to read from DHT sensor!"

**Solutions:**
1. **Check wiring:**
   - Verify VCC → 5V
   - Verify DATA → Pin 2
   - Verify GND → GND
   - Ensure pull-up resistor is connected

2. **Sensor power:**
   - Wait 2 seconds after power-up before first reading
   - Try a different power source if readings are unstable

3. **Sensor compatibility:**
   - If using DHT11 instead of DHT22, change:
     ```cpp
     #define DHTTYPE DHT11
     ```

### No Serial Output

**Solutions:**
- Ensure Serial Monitor is set to **9600 baud**
- Press the reset button on Arduino after opening Serial Monitor
- Check USB cable connection

## Technical Details

### Modbus Function Codes Supported

- **0x03 (Read Holding Registers)** - Read temperature and humidity data

### Performance

- **Sensor Update Rate:** 2 seconds (DHT22 limitation)
- **Modbus Response Time:** < 10ms (typical)
- **Maximum Concurrent Clients:** 1 (Arduino limitation)

### Memory Usage

Approximate memory usage on Arduino Uno:
- **Flash (Program):** ~20KB / 32KB
- **SRAM:** ~1.2KB / 2KB

## Customization

### Using Different Temperature Sensors

You can adapt this code for other sensors:

**DS18B20 (1-Wire Digital Sensor):**
- More accurate than DHT22
- Requires OneWire and DallasTemperature libraries
- Replace DHT code with DS18B20 reading logic

**Analog Temperature Sensors (LM35, TMP36):**
- Use `analogRead()` to read sensor
- Convert analog value to temperature using sensor's formula
- Simpler but less accurate

### Adding More Registers

To expose additional data (e.g., sensor count, status flags):

1. Increase register count:
   ```cpp
   modbusTCPServer.configureHoldingRegisters(0, 5);  // 5 registers
   ```

2. Write to new registers:
   ```cpp
   modbusTCPServer.holdingRegisterWrite(3, sensorStatus);
   modbusTCPServer.holdingRegisterWrite(4, readingCount);
   ```

## License

This code is provided as-is for educational and commercial use.

## Support

For issues or questions:
- Check the Serial Monitor output for error messages
- Verify all wiring connections
- Ensure libraries are properly installed
- Test sensor separately with example sketches from library

## References

- [ArduinoModbus Library](https://www.arduino.cc/reference/en/libraries/arduinomodbus/)
- [DHT Sensor Library](https://github.com/adafruit/DHT-sensor-library)
- [Modbus Protocol Specification](https://modbus.org/specs.php)
