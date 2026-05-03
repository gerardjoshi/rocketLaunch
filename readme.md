# Dual-ESP32 Model Rocketry Telemetry and Launch System Architecture

This documentation outlines the system architecture, hardware connections, network topology, and logical control flow for a dual-ESP32 model rocketry flight computer and ground support system. The design segregates the ignition sequencing and the in-flight telemetry/deployment tasks into two physically isolated nodes to ensure operational safety, system redundancy, and data integrity.

---

## 1. Distributed System Architecture

The architecture relies on the physical isolation of the pyrotechnic ignition subsystem from the telemetry and deployment subsystem.
1.  **Node A: External Ignition Controller (Ground Support Equipment):** A stationary node responsible solely for receiving remote telecommands and driving the high-current ignition circuitry.
2.  **Node B: Internal Flight Computer (Onboard):** A mobile node enclosed within the airframe, responsible for high-frequency data acquisition, non-volatile storage writing, and autonomous kinematic calculation for parachute deployment.

---

## 2. Network Communication Protocol

Communication between the central command station and the distributed microcontrollers is handled via asynchronous full-duplex WebSockets.

1.  **Local Area Network:** A localized WLAN access point provides the underlying IEEE 802.11 transport layer for all devices.
2.  **WebSocket Server:** A Python-based server application manages client connections and command broadcasting. 
3.  **Tunneling Protocol:** The local server port is exposed to the WAN via Ngrok, providing a static ingress point. Both ESP32 nodes are hardcoded to establish WebSocket client connections to this external URL.
4.  **Command Synchronization:** The architecture leverages the broadcast nature of the WebSocket server to ensure that telecommands (e.g., the launch sequence initiation) are received and timestamped by both microcontrollers concurrently, minimizing latency drift between the internal and external sequences.

---

## 3. Flight Computer System Resilience (Non-Blocking Execution)

Continuous operation of Node B (Internal Flight Computer) during signal attenuation or complete loss of signal (LOS) is a critical requirement. The software architecture strictly avoids blocking network functions within the main execution loop.

The WebSocket client polling routine is encapsulated within a conditional statement evaluating the hardware radio state:

```cpp
if (WiFi.status() == WL_CONNECTED) {
  webSocket.loop();
}
```

Upon vehicle liftoff and subsequent departure from the WLAN coverage radius, the `WiFi.status()` evaluates to false. The microcontroller bypasses the network polling subroutine entirely. This ensures zero computational overhead or latency injection is introduced to the main 50Hz sensor acquisition and logging routines. The internal timer and autonomous ejection logic operate deterministically regardless of the network state.

---

## 4. Ignition Sequence Timeline

The execution of the `LAUNCH` telecommand initiates a synchronized state machine across both nodes.

*   **T-20.0s (Command Initialization):** The central server broadcasts the command. Node A and Node B independently capture the hardware millisecond timer (`millis()`) as the reference `launchCommandTime`.
*   **T-20.0s to T-0.0s (Pre-Flight):** Node A remains in an idle delay state. Node B actively polls I2C sensors and writes telemetry to the SPI-attached SD card at a 50Hz refresh rate.
*   **T-0.0s (Ignition & System Arming):** 
    *   Node A drives GPIO 32 high (3.3V), saturating the gate of the ignition MOSFET and completing the high-current circuit to the pyrotechnic igniter.
    *   Node B updates the internal system state boolean `isFlying = true`. This parameter acts as a software interlock, preventing the evaluation of ejection conditions while the vehicle is stationed on the launch pad.
*   **T+3.0s (Circuit De-energization):** Node A drives GPIO 32 low, terminating current flow to the ignition circuit to prevent thermal overload of the MOSFET.

---

## 5. Kinematic State Estimation and Parachute Deployment

Node B continuously calculates the vehicle's state vector utilizing data from the BMP180 barometric pressure sensor. At 20ms intervals, the algorithm computes the derivative of altitude with respect to time ($dz/dt$). 

The system evaluates two discrete logical conditions for parachute deployment. The occurrence of either condition triggers the ejection sequence.

**Primary Deployment Condition (Kinematic):**
*   **Parameter:** $dz/dt < -2.0$ m/s (Represented in logic as a positive descent rate > $2.0$ m/s).
*   **Rationale:** Indicates the vehicle has passed apogee and has achieved a sustained negative vertical velocity vector. 

**Redundant Deployment Condition (Timer/Altitude Fail-Safe):**
*   **Parameter:** (Time since $T-0 > 15.0$ seconds) AND (Absolute Altitude $> 3.0$ meters).
*   **Rationale:** Functions as a fail-safe against barometric sensor hardware failure or port blockage. The secondary altitude constraint ($> 3.0$ meters) acts as a critical ground-abort interlock. If the ignition circuit fails to ignite the motor at T-0.0s, the 15-second timer will expire while the vehicle is static on the pad. The altitude constraint ensures the pyrotechnic ejection charge is not triggered while grounded.

---

## 6. Hardware and Pinout Specifications

### Critical Safety Note regarding Pyrotechnic Circuits
Both MOSFET gate connections utilize a 10kΩ pull-down resistor bridged to the common ground. This mitigates the risk of transient high states and pin floating during the ESP32 bootloader sequence, which could otherwise result in uncommanded pyrotechnic detonation prior to software initialization.

### Node A: External Ignition Controller

| ESP32 Pin | Component Connection | Subsystem |
| :--- | :--- | :--- |
| **VIN (or 5V)** | Power Supply (+) | Power |
| **GND** | Power Supply (-) | Power |
| **GND** | Ignition MOSFET Source | Power |
| **GPIO 32** | Ignition MOSFET Gate | Ignition Control |
| **GND** | 10kΩ Resistor $\rightarrow$ MOSFET Gate | Safety Interlock |

### Node B: Internal Flight Computer

| ESP32 Pin | Component Connection | Subsystem |
| :--- | :--- | :--- |
| **3.3V** | BMP180 VCC & MPU6050 VCC | Sensor Power |
| **VIN (or 5V)** | HW-125 MicroSD VCC | Storage Power |
| **GND** | BMP180, MPU6050, HW-125 GND | Common Ground |
| **GND** | Ejection MOSFET Source | Ejection Power |
| **GPIO 21 (SDA)**| BMP180 SDA & MPU6050 SDA | I2C Bus |
| **GPIO 22 (SCL)**| BMP180 SCL & MPU6050 SCL | I2C Bus |
| **GPIO 23** | HW-125 MOSI | SPI Bus |
| **GPIO 19** | HW-125 MISO | SPI Bus |
| **GPIO 18** | HW-125 SCK | SPI Bus |
| **GPIO 5** | HW-125 CS | SPI Bus |
| **GPIO 33** | Ejection MOSFET Gate | Ejection Control |
| **GND** | 10kΩ Resistor $\rightarrow$ MOSFET Gate | Safety Interlock |

---

## 7. Operational Deployment Checklist

1.  **Storage Initialization:** Ensure the onboard MicroSD card is formatted utilizing the FAT32 file system.
2.  **Network Initialization:** Energize the local WLAN access point.
3.  **Server Initialization:** Execute the Python WebSocket server script on the command terminal.
4.  **Tunnel Initialization:** Initialize the Ngrok HTTP tunnel targeting the local server port.
5.  **Firmware Verification:** Verify the Ngrok external URL is correctly defined in the firmware variables of both Node A and Node B prior to compilation and flashing.
6.  **System Arming:** Apply power to Node A (Ground Support Equipment), followed by Node B (Flight Computer).
7.  **Telemetry Verification:** Confirm successful WebSocket client handshakes via the Python server console output.
8.  **Execution:** Input telecommand `L` into the server console to initiate the automated launch sequence.


## 8. Execution Protocol and Build Instructions

The following procedures detail the exact sequence of operations required to provision the local environment, initialize the network infrastructure, compile the firmware, and execute the launch sequence. Strict adherence to this chronologic order is mandatory, as the firmware compilation depends on dynamic network variables generated during the infrastructure initialization.

### Phase 1: Host System Provisioning (Ground Station PC)

**1.1 Python Environment Setup**
The ground station requires Python 3.7 or higher to support the `asyncio` architecture.
1. Install Python from the official distribution. Ensure Python and `pip` are added to the system PATH.
2. Open a command terminal and install the required WebSocket dependency:
   `pip install websockets`

**1.2 Ngrok Tunnel Setup**
1. Download the Ngrok executable from the official repository.
2. Extract the executable to a known directory and add it to the system PATH.
3. Create an Ngrok account to obtain an authentication token.
4. Authenticate the local Ngrok instance via the terminal:
   `ngrok config add-authtoken <YOUR_AUTH_TOKEN>`

**1.3 Arduino IDE Configuration**
1. Install the Arduino IDE (v2.x recommended).
2. Install the ESP32 Board Package via the Boards Manager.
3. Open the Library Manager and install the following exact dependencies:
   * `WebSockets` by Markus Sattler
   * `Adafruit BMP085 Library` by Adafruit
   * `Adafruit MPU6050` by Adafruit
   * `Adafruit Unified Sensor` by Adafruit

---

### Phase 2: Network Infrastructure Initialization

This phase must be completed before modifying or flashing the microcontroller firmware.

**2.1 Local Area Network Establishment**
1. Initialize a dedicated WLAN Access Point (e.g., a mobile hotspot or dedicated router).
2. Ensure the Ground Station PC is connected to this specific network.
3. Note the precise SSID and cryptographic password for this network.

**2.2 Python Server Execution**
1. Save the Python script provided in the architecture documentation as `command_server.py`.
2. Open a terminal instance. Navigate to the directory containing the script.
3. Execute the script:
   `python command_server.py`
4. The terminal will output confirmation that it is listening on `ws://localhost:8765`. Do not close this terminal.

**2.3 Ngrok Tunnel Initialization**
1. Open a second, separate terminal instance.
2. Execute the following command to bridge the local port 8765 to the WAN:
   `ngrok http 8765`
3. The Ngrok interface will display a Forwarding URL formatted as `https://<random_string>.ngrok-free.app`.
4. Copy the host portion of this URL. **Crucial:** Strip the `https://` prefix. You only require the domain (e.g., `xyz123.ngrok-free.app`).

---

### Phase 3: Firmware Compilation and Flashing

**3.1 Node A (External Ignition Controller) Flashing**
1. Open the Node A C++ source code in the Arduino IDE.
2. Locate the Network Setup block.
3. Inject the network parameters:
   * Update `ssid` with the WLAN SSID from Step 2.1.
   * Update `password` with the WLAN password from Step 2.1.
   * Update `ws_host` with the stripped Ngrok domain from Step 2.3.
4. Connect the Node A ESP32 to the PC via USB.
5. Select the correct COM port and ESP32 Dev Module in the IDE.
6. Compile and upload the firmware. Disconnect Node A upon completion.

**3.2 Node B (Internal Flight Computer) Flashing**
1. Open the Node B C++ source code in the Arduino IDE.
2. Perform the exact same variable injection for `ssid`, `password`, and `ws_host` as performed in Step 3.1.
3. Connect the Node B ESP32 to the PC via USB.
4. Select the correct COM port.
5. Compile and upload the firmware. Disconnect Node B upon completion.

---

### Phase 4: Pre-Flight Arming and Execution

The hardware is now provisioned and the software tunnel is active. Proceed with hardware integration.

**4.1 Hardware Energization Sequence**
1. Ensure the pyrotechnic igniters are *not* currently connected to the MOSFET drain terminals.
2. Apply power to Node A (Ignition Controller).
3. Apply power to Node B (Flight Computer).
4. Observe the Python Server terminal window (from Step 2.2). You must see inbound connection logs confirming both clients have successfully established the WebSocket handshake.

**4.2 Final Arming**
1. Once network handshakes are verified, securely connect the pyrotechnic igniters to the respective Node A and Node B terminals.
2. Clear the launch pad radius. 

**4.3 Command Execution**
1. Return to the Python Server terminal window.
2. Input the character `L` (case-insensitive) and press Enter.
3. The server will broadcast the `LAUNCH` payload.
4. The terminal will output acknowledgment receipts from both Node A and Node B, confirming the synchronized initialization of the T-20 second countdown. 
5. System will proceed autonomously through ignition, liftoff state transition, and kinematic parachute deployment.</YOUR_AUTH_TOKEN>## 8. Execution Protocol and Build Instructions

The following procedures detail the exact sequence of operations required to provision the local environment, initialize the network infrastructure, compile the firmware, and execute the launch sequence. Strict adherence to this chronologic order is mandatory, as the firmware compilation depends on dynamic network variables generated during the infrastructure initialization.

### Phase 1: Host System Provisioning (Ground Station PC)

**1.1 Python Environment Setup**
The ground station requires Python 3.7 or higher to support the `asyncio` architecture.
1. Install Python from the official distribution. Ensure Python and `pip` are added to the system PATH.
2. Open a command terminal and install the required WebSocket dependency:
   `pip install websockets`

**1.2 Ngrok Tunnel Setup**
1. Download the Ngrok executable from the official repository.
2. Extract the executable to a known directory and add it to the system PATH.
3. Create an Ngrok account to obtain an authentication token.
4. Authenticate the local Ngrok instance via the terminal:
   `ngrok config add-authtoken <YOUR_AUTH_TOKEN>`

**1.3 Arduino IDE Configuration**
1. Install the Arduino IDE (v2.x recommended).
2. Install the ESP32 Board Package via the Boards Manager.
3. Open the Library Manager and install the following exact dependencies:
   * `WebSockets` by Markus Sattler
   * `Adafruit BMP085 Library` by Adafruit
   * `Adafruit MPU6050` by Adafruit
   * `Adafruit Unified Sensor` by Adafruit

---

### Phase 2: Network Infrastructure Initialization

This phase must be completed before modifying or flashing the microcontroller firmware.

**2.1 Local Area Network Establishment**
1. Initialize a dedicated WLAN Access Point (e.g., a mobile hotspot or dedicated router).
2. Ensure the Ground Station PC is connected to this specific network.
3. Note the precise SSID and cryptographic password for this network.

**2.2 Python Server Execution**
1. Save the Python script provided in the architecture documentation as `command_server.py`.
2. Open a terminal instance. Navigate to the directory containing the script.
3. Execute the script:
   `python command_server.py`
4. The terminal will output confirmation that it is listening on `ws://localhost:8765`. Do not close this terminal.

**2.3 Ngrok Tunnel Initialization**
1. Open a second, separate terminal instance.
2. Execute the following command to bridge the local port 8765 to the WAN:
   `ngrok http 8765`
3. The Ngrok interface will display a Forwarding URL formatted as `https://<random_string>.ngrok-free.app`.
4. Copy the host portion of this URL. **Crucial:** Strip the `https://` prefix. You only require the domain (e.g., `xyz123.ngrok-free.app`).

---

### Phase 3: Firmware Compilation and Flashing

**3.1 Node A (External Ignition Controller) Flashing**
1. Open the Node A C++ source code in the Arduino IDE.
2. Locate the Network Setup block.
3. Inject the network parameters:
   * Update `ssid` with the WLAN SSID from Step 2.1.
   * Update `password` with the WLAN password from Step 2.1.
   * Update `ws_host` with the stripped Ngrok domain from Step 2.3.
4. Connect the Node A ESP32 to the PC via USB.
5. Select the correct COM port and ESP32 Dev Module in the IDE.
6. Compile and upload the firmware. Disconnect Node A upon completion.

**3.2 Node B (Internal Flight Computer) Flashing**
1. Open the Node B C++ source code in the Arduino IDE.
2. Perform the exact same variable injection for `ssid`, `password`, and `ws_host` as performed in Step 3.1.
3. Connect the Node B ESP32 to the PC via USB.
4. Select the correct COM port.
5. Compile and upload the firmware. Disconnect Node B upon completion.

---

### Phase 4: Pre-Flight Arming and Execution

The hardware is now provisioned and the software tunnel is active. Proceed with hardware integration.

**4.1 Hardware Energization Sequence**
1. Ensure the pyrotechnic igniters are *not* currently connected to the MOSFET drain terminals.
2. Apply power to Node A (Ignition Controller).
3. Apply power to Node B (Flight Computer).
4. Observe the Python Server terminal window (from Step 2.2). You must see inbound connection logs confirming both clients have successfully established the WebSocket handshake.

**4.2 Final Arming**
1. Once network handshakes are verified, securely connect the pyrotechnic igniters to the respective Node A and Node B terminals.
2. Clear the launch pad radius. 

**4.3 Command Execution**
1. Return to the Python Server terminal window.
2. Input the character `L` (case-insensitive) and press Enter.
3. The server will broadcast the `LAUNCH` payload.
4. The terminal will output acknowledgment receipts from both Node A and Node B, confirming the synchronized initialization of the T-20 second countdown. 
5. System will proceed autonomously through ignition, liftoff state transition, and kinematic parachute deployment.