/*
 * Modbus TCP Temperature Server for Arduino Uno + Ethernet Shield
 *
 * This sketch implements a Modbus TCP server that reads temperature from a DHT22 sensor
 * and makes it available via Modbus holding registers.
 *
 * Hardware Requirements:
 * - Arduino Uno
 * - Ethernet Shield (W5100/W5500)
 * - DHT22 Temperature/Humidity Sensor
 *
 * Required Libraries:
 * - Ethernet (built-in)
 * - ArduinoModbus (install via Library Manager)
 * - DHT sensor library (install via Library Manager)
 *
 * Modbus Register Map:
 * - Holding Register 0: Temperature (in Celsius * 10, e.g., 235 = 23.5°C)
 * - Holding Register 1: Humidity (in % * 10, e.g., 655 = 65.5%)
 * - Holding Register 2: Temperature in Fahrenheit * 10
 *
 * Default Configuration:
 * - IP Address: 192.168.1.100
 * - Modbus TCP Port: 502
 * - Sensor Pin: Digital Pin 2
 */

#include <SPI.h>
#include <Ethernet.h>
#include <ArduinoModbus.h>
#include <DHT.h>

// Network Configuration
byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };
IPAddress ip(192, 168, 1, 100);  // Change this to match your network
IPAddress subnet(255, 255, 255, 0);
IPAddress gateway(192, 168, 1, 1);

// DHT Sensor Configuration
#define DHTPIN 2          // DHT22 data pin connected to Arduino Digital Pin 2
#define DHTTYPE DHT22     // DHT 22 (AM2302)

DHT dht(DHTPIN, DHTTYPE);

// Modbus TCP Server
EthernetServer ethServer(502);  // Modbus TCP port
ModbusTCPServer modbusTCPServer;

// Timing variables
unsigned long lastSensorRead = 0;
const unsigned long SENSOR_READ_INTERVAL = 2000;  // Read sensor every 2 seconds

// Sensor data
float temperature = 0.0;
float humidity = 0.0;

void setup() {
  // Initialize Serial for debugging
  Serial.begin(9600);
  while (!Serial) {
    ; // Wait for serial port to connect (needed for native USB)
  }

  Serial.println("Modbus TCP Temperature Server");
  Serial.println("==============================");

  // Initialize DHT sensor
  dht.begin();
  Serial.println("DHT22 sensor initialized");

  // Initialize Ethernet
  Ethernet.begin(mac, ip, gateway, subnet);

  // Check for Ethernet hardware
  if (Ethernet.hardwareStatus() == EthernetNoHardware) {
    Serial.println("ERROR: Ethernet shield not found!");
    while (true) {
      delay(1);  // Halt if no Ethernet shield
    }
  }

  if (Ethernet.linkStatus() == LinkOFF) {
    Serial.println("WARNING: Ethernet cable is not connected.");
  }

  // Start the Modbus TCP server
  ethServer.begin();

  if (!modbusTCPServer.begin()) {
    Serial.println("ERROR: Failed to start Modbus TCP server!");
    while (true) {
      delay(1);
    }
  }

  // Configure Modbus holding registers
  // Register 0: Temperature (Celsius * 10)
  // Register 1: Humidity (% * 10)
  // Register 2: Temperature (Fahrenheit * 10)
  modbusTCPServer.configureHoldingRegisters(0, 3);

  Serial.println("Modbus TCP server started successfully");
  Serial.print("IP Address: ");
  Serial.println(Ethernet.localIP());
  Serial.print("Port: 502");
  Serial.println("\n");
  Serial.println("Register Map:");
  Serial.println("  Register 0: Temperature (°C * 10)");
  Serial.println("  Register 1: Humidity (% * 10)");
  Serial.println("  Register 2: Temperature (°F * 10)");
  Serial.println("\nWaiting for Modbus clients...\n");
}

void loop() {
  // Read sensor periodically
  unsigned long currentMillis = millis();
  if (currentMillis - lastSensorRead >= SENSOR_READ_INTERVAL) {
    lastSensorRead = currentMillis;
    readSensor();
    updateModbusRegisters();
  }

  // Listen for incoming Modbus TCP clients
  EthernetClient client = ethServer.available();

  if (client) {
    // Process Modbus requests
    modbusTCPServer.accept(client);

    if (client.connected()) {
      modbusTCPServer.poll();
    }
  }
}

void readSensor() {
  // Read humidity and temperature from DHT22
  float h = dht.readHumidity();
  float t = dht.readTemperature();  // Celsius

  // Check if readings are valid
  if (isnan(h) || isnan(t)) {
    Serial.println("ERROR: Failed to read from DHT sensor!");
    return;
  }

  temperature = t;
  humidity = h;

  // Debug output
  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.print(" °C | Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");
}

void updateModbusRegisters() {
  // Convert temperature to Celsius * 10 (to preserve one decimal place)
  int16_t tempCelsius = (int16_t)(temperature * 10);

  // Convert to Fahrenheit and multiply by 10
  int16_t tempFahrenheit = (int16_t)((temperature * 9.0 / 5.0 + 32.0) * 10);

  // Convert humidity to % * 10
  int16_t humidityPercent = (int16_t)(humidity * 10);

  // Update Modbus holding registers
  modbusTCPServer.holdingRegisterWrite(0, tempCelsius);
  modbusTCPServer.holdingRegisterWrite(1, humidityPercent);
  modbusTCPServer.holdingRegisterWrite(2, tempFahrenheit);
}
