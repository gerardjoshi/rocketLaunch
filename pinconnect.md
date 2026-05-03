
### 1. The External Ignition Pad (ESP32 #1)
Because this ESP32 acts solely as a remote-controlled relay via Wi-Fi and WebSockets, its physical wiring is extremely minimal. 

**Power and Grounding:** The external ESP32 will receive its power either via a standard USB connection or through an external battery pack providing 5V to the **VIN** pin and grounding to the **GND** pin. 

**The Ignition Circuit:** The only logic pin actively used on this board is **GPIO 32**. You will connect a wire from GPIO 32 directly to the Gate pin of your IRL (logic-level) MOSFET. Additionally, you must place a 10kΩ pull-down resistor between this Gate pin and the ESP32's **GND**. This is a critical safety measure; it physically anchors the MOSFET in the "off" state while the ESP32 is booting up and the pins are momentarily unstable. The Source pin of your MOSFET will connect to the common ground of your high-current firing battery, and the Drain pin will connect to your pyrotechnic igniter. 

### 2. The Internal Flight Computer (ESP32 #2)
This board handles all the telemetry, data logging, and the mid-air ejection logic, requiring a denser web of connections across three different protocols (Power, I2C, and SPI).

**Power Distribution:** Powering the flight computer requires matching the voltage needs of your different modules. The ESP32's **3.3V** pin acts as the power supply for your sensors, branching out to connect to the VCC (or VIN) pin on the BMP180 barometer and the VCC pin on the MPU6050 accelerometer. However, the HW-125 MicroSD card adapter requires more overhead for its onboard regulator, so you will connect the ESP32's **5V (or VIN)** pin directly to the VCC pin of the HW-125. Finally, you must create a common ground plane: connect the ESP32's **GND** pin to the GND pins of the BMP180, MPU6050, and HW-125 so that all electrical signals share the same 0V reference.

**The Shared I2C Sensor Bus:** Your flight sensors communicate over a shared two-wire bus. You will run a wire from the ESP32's **GPIO 21** (the SDA, or Serial Data line) and split it so it connects to the SDA pin on the BMP180 and the SDA pin on the MPU6050. Similarly, you will run a wire from the ESP32's **GPIO 22** (the SCL, or Serial Clock line) and split it to connect to the SCL pins on both the BMP180 and MPU6050. The ESP32 uses built-in addresses in the code to ensure data from these two sensors doesn't collide on these shared wires.

**The Dedicated SPI Logging Bus:** The MicroSD card handles massive amounts of data and requires the faster SPI protocol, which uses four dedicated pins. From the ESP32, **GPIO 23** connects to the MOSI (Master Out Slave In) pin on the HW-125 to send data to the card. **GPIO 19** connects to the MISO (Master In Slave Out) pin to read data back. **GPIO 18** connects to the SCK (Serial Clock) pin to synchronize the data transfer. Finally, **GPIO 5** connects to the CS (Chip Select) pin on the HW-125, which the ESP32 uses to explicitly command the SD card to wake up and listen to the bus.

**The Ejection Circuit:** For deploying the parachute, the flight computer uses **GPIO 33**. Just like the ignition pad, a wire goes from GPIO 33 to the Gate of your onboard ejection MOSFET. You must also include a 10kΩ pull-down resistor from this Gate back to the ESP32's **GND** to prevent an accidental, premature parachute deployment during the rocket's power-up sequence on the launch pad.Here is the comprehensive, pin-by-pin breakdown for your entire dual-ESP32 rocketry architecture. To keep things clear, I have divided the explanation into the two separate physical systems: the External Ignition Pad and the Internal Flight Computer.

### 1. The External Ignition Pad (ESP32 #1)
Because this ESP32 acts solely as a remote-controlled relay via Wi-Fi and WebSockets, its physical wiring is extremely minimal. 

**Power and Grounding:** The external ESP32 will receive its power either via a standard USB connection or through an external battery pack providing 5V to the **VIN** pin and grounding to the **GND** pin. 

**The Ignition Circuit:** The only logic pin actively used on this board is **GPIO 32**. You will connect a wire from GPIO 32 directly to the Gate pin of your IRL (logic-level) MOSFET. Additionally, you must place a 10kΩ pull-down resistor between this Gate pin and the ESP32's **GND**. This is a critical safety measure; it physically anchors the MOSFET in the "off" state while the ESP32 is booting up and the pins are momentarily unstable. The Source pin of your MOSFET will connect to the common ground of your high-current firing battery, and the Drain pin will connect to your pyrotechnic igniter. 

### 2. The Internal Flight Computer (ESP32 #2)
This board handles all the telemetry, data logging, and the mid-air ejection logic, requiring a denser web of connections across three different protocols (Power, I2C, and SPI).

**Power Distribution:** Powering the flight computer requires matching the voltage needs of your different modules. The ESP32's **3.3V** pin acts as the power supply for your sensors, branching out to connect to the VCC (or VIN) pin on the BMP180 barometer and the VCC pin on the MPU6050 accelerometer. However, the HW-125 MicroSD card adapter requires more overhead for its onboard regulator, so you will connect the ESP32's **5V (or VIN)** pin directly to the VCC pin of the HW-125. Finally, you must create a common ground plane: connect the ESP32's **GND** pin to the GND pins of the BMP180, MPU6050, and HW-125 so that all electrical signals share the same 0V reference.

**The Shared I2C Sensor Bus:** Your flight sensors communicate over a shared two-wire bus. You will run a wire from the ESP32's **GPIO 21** (the SDA, or Serial Data line) and split it so it connects to the SDA pin on the BMP180 and the SDA pin on the MPU6050. Similarly, you will run a wire from the ESP32's **GPIO 22** (the SCL, or Serial Clock line) and split it to connect to the SCL pins on both the BMP180 and MPU6050. The ESP32 uses built-in addresses in the code to ensure data from these two sensors doesn't collide on these shared wires.

**The Dedicated SPI Logging Bus:** The MicroSD card handles massive amounts of data and requires the faster SPI protocol, which uses four dedicated pins. From the ESP32, **GPIO 23** connects to the MOSI (Master Out Slave In) pin on the HW-125 to send data to the card. **GPIO 19** connects to the MISO (Master In Slave Out) pin to read data back. **GPIO 18** connects to the SCK (Serial Clock) pin to synchronize the data transfer. Finally, **GPIO 5** connects to the CS (Chip Select) pin on the HW-125, which the ESP32 uses to explicitly command the SD card to wake up and listen to the bus.

**The Ejection Circuit:** For deploying the parachute, the flight computer uses **GPIO 33**. Just like the ignition pad, a wire goes from GPIO 33 to the Gate of your onboard ejection MOSFET. You must also include a 10kΩ pull-down resistor from this Gate back to the ESP32's **GND** to prevent an accidental, premature parachute deployment during the rocket's power-up sequence on the launch pad.

### Board 1: External Ignition Pad (ESP32)

**Power & Ground**
*   **VIN (or 5V)** ➔ Power Supply (+)
*   **GND** ➔ Power Supply (-)
*   **GND** ➔ Ignition MOSFET Source pin

**Ignition Circuit**
*   **GPIO 32** ➔ Ignition MOSFET Gate pin
*   **GND** ➔ 10kΩ Resistor ➔ Ignition MOSFET Gate pin *(Safety pull-down)*

---

### Board 2: Internal Flight Computer (ESP32)

**Power & Ground**
*   **3.3V** ➔ BMP180 VCC (or VIN)
*   **3.3V** ➔ MPU6050 VCC
*   **VIN (or 5V)** ➔ HW-125 MicroSD VCC
*   **GND** ➔ BMP180 GND
*   **GND** ➔ MPU6050 GND
*   **GND** ➔ HW-125 GND
*   **GND** ➔ Ejection MOSFET Source pin

**I2C Bus (Sensors)**
*   **GPIO 21** ➔ BMP180 SDA **AND** MPU6050 SDA
*   **GPIO 22** ➔ BMP180 SCL **AND** MPU6050 SCL

**SPI Bus (MicroSD)**
*   **GPIO 23** ➔ HW-125 MOSI
*   **GPIO 19** ➔ HW-125 MISO
*   **GPIO 18** ➔ HW-125 SCK
*   **GPIO 5**  ➔ HW-125 CS

**Ejection Circuit**
*   **GPIO 33** ➔ Ejection MOSFET Gate pin
*   **GND** ➔ 10kΩ Resistor ➔ Ejection MOSFET Gate pin *(Safety pull-down)*