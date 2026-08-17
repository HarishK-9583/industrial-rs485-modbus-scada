#include <ModbusRTUSlave.h>

// --- Hardware Pin Definitions ---
#define POT_PIN         36    // Analog Input (ADC1_CH0 / VP pin)
#define SWITCH_PIN       4    // Discrete Digital Input (SPST Switch)
#define RELAY1_PIN      23    // Control Output (Relay Channel 1)
#define RELAY2_PIN      22    // Control Output (Relay Channel 2)

#define RX2_PIN         16    // ESP32 Hardware Serial2 RX -> MAX485 TXD
#define TX2_PIN         17    // ESP32 Hardware Serial2 TX -> MAX485 RXD

// --- Modbus RTU Settings ---
#define SLAVE_ID         1    // Modbus RTU Slave Address
#define BAUDRATE      9600    // Baud Rate for RS-485 Communication

// Initialize HardwareSerial for RS-485 (Serial2)
HardwareSerial RS485Serial(2);

// Initialize Modbus RTU Slave object
ModbusRTUSlave modbus(RS485Serial);

// --- Modbus Register Arrays ---
bool coils[2];             // Address 00001 (Relay 1), 00002 (Relay 2)
bool discreteInputs[1];    // Address 10001 (SPST Switch)
uint16_t holdingRegisters[2]; // Address 40001 (Raw ADC), 40002 (Scaled Speed %)

void setup() {
  // Initialize Debug Serial Monitor
  Serial.begin(115200);
  Serial.println("Starting Industrial RS-485 Modbus RTU Slave Node...");

  // Configure Hardware Pins
  pinMode(POT_PIN, INPUT);
  pinMode(SWITCH_PIN, INPUT);
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);

  // Set default relay states (Relays OFF - High/Low depending on active level)
  digitalWrite(RELAY1_PIN, HIGH); 
  digitalWrite(RELAY2_PIN, HIGH);

  // Initialize Hardware Serial2 for RS-485
  RS485Serial.begin(BAUDRATE, SERIAL_8N1, RX2_PIN, TX2_PIN);

  // Configure Modbus Slave Data Banks
  modbus.configureCoils(coils, 2);
  modbus.configureDiscreteInputs(discreteInputs, 1);
  modbus.configureHoldingRegisters(holdingRegisters, 2);

  // Start Modbus Slave listening on Address 1
  modbus.begin(SLAVE_ID, BAUDRATE);
  Serial.println("Modbus Slave Ready on Address 1 over RS-485!");
}

void loop() {
  // 1. Read Analog Input (Potentiometer)
  uint16_t rawADC = analogRead(POT_PIN);                 // Range: 0 to 4095
  uint16_t speedPercent = map(rawADC, 0, 4095, 0, 100);  // Scale to 0 - 100%

  // Update Holding Registers
  holdingRegisters[0] = rawADC;          // Register 40001
  holdingRegisters[1] = speedPercent;    // Register 40002

  // 2. Read Digital Input (SPST Switch)
  discreteInputs[0] = digitalRead(SWITCH_PIN); // Register 10001

  // 3. Process Modbus Communication
  modbus.poll();

  // 4. Update Relay Control Outputs from Modbus Coils
  // (Assuming Active-LOW relay module; flip logic if using Active-HIGH)
  digitalWrite(RELAY1_PIN, coils[0] ? LOW : HIGH); // Coil 00001 -> Relay 1
  digitalWrite(RELAY2_PIN, coils[1] ? LOW : HIGH); // Coil 00002 -> Relay 2
}
