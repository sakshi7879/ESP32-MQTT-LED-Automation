# ESP32-Based IoT LED Automation Using MQTT

## 1. Project Overview

This project demonstrates an IoT-based LED Automation System using the ESP32 DevKit V1, ESP-IDF framework, and MQTT communication protocol.

The system allows users to remotely control a physical LED through a web-based interface. The ESP32 connects to a Wi-Fi network and communicates with the EMQX Cloud MQTT broker using a secure TLS connection.

When a user presses the ON or OFF button, an MQTT message is transmitted through the broker. The ESP32 receives the message and controls the LED accordingly.

The project demonstrates the integration of embedded systems, wireless communication, cloud-based messaging, and web technologies.

## 2. Project Objectives

- Implement MQTT-based communication using ESP32.
- Establish Wi-Fi connectivity.
- Configure a cloud-based MQTT broker.
- Implement secure MQTT communication using TLS.
- Control physical hardware through remote commands.
- Understand the publish-subscribe communication model.

## 3. Hardware Requirements

| Component | Purpose |
|---|---|
| ESP32 DevKit V1 | Main microcontroller |
| LED | Output indicator |
| 220Ω Resistor | LED current limiting |
| Breadboard | Circuit connections |
| Jumper Wires | Hardware connections |
| USB Cable | Programming and power supply |

## 4. Software and Technologies

- **Programming Language:** Embedded C
- **Framework:** ESP-IDF v6.0.1
- **Microcontroller:** ESP32
- **Communication Protocol:** MQTT
- **MQTT Broker:** EMQX Cloud
- **Network:** Wi-Fi
- **Security:** TLS Encryption
- **MQTT Client:** MQTTX
- **Frontend:** HTML, CSS and JavaScript
- **IDE:** Visual Studio Code with ESP-IDF Extension

## 5. Hardware Connections

The LED is connected to GPIO 2 of the ESP32.

| ESP32 Pin | Connection |
|---|---|
| GPIO 2 | 220Ω Resistor |
| Resistor Output | LED Positive (Anode) |
| LED Negative (Cathode) | GND |

The resistor limits the current flowing through the LED and protects it from damage.

## 6. Project Architecture

The project follows an MQTT-based publish-subscribe architecture.

**Communication Flow:**

1. The user interacts with the web interface.
2. The web interface sends an ON/OFF command to the MQTT broker.
3. The EMQX Cloud broker receives the published message.
4. The ESP32 subscribes to the designated MQTT topic.
5. The ESP32 receives the command from the broker.
6. The ESP32 processes the message.
7. GPIO 2 is configured HIGH or LOW according to the received command.
8. The physical LED turns ON or OFF.

**MQTT Topic:**

`esp32/led/control`

**Commands:**
- `ON` – Turns the LED ON.
- `OFF` – Turns the LED OFF.

## 7. Development and Implementation Process

### Step 1: ESP-IDF Environment Setup

The project was developed using Espressif's ESP-IDF framework instead of Arduino IDE.

ESP-IDF was configured in Visual Studio Code, and the ESP32 target was selected.

```bash
idf.py set-target esp32
```

### Step 2: Project Creation

A new ESP-IDF project named `Mqtt_LED` was created.

The main application code was implemented in:

`main/main.c`

The project configuration and component dependencies were managed through CMake and the ESP-IDF Component Manager.

### Step 3: MQTT Component Installation

The MQTT component was added using:

```bash
idf.py add-dependency espressif/mqtt
```

This installs the ESP-MQTT component required for MQTT communication.

### Step 4: Wi-Fi Configuration

The ESP32 was configured with the Wi-Fi SSID and password.

The application initializes the required network components, connects to the Wi-Fi network, and obtains an IP address.

Once connected, the ESP32 can communicate with the cloud MQTT broker.

### Step 5: EMQX Cloud Configuration

An account was created on EMQX Cloud, and a cloud MQTT broker was configured.

The following connection details were used:

| Parameter | Configuration |
|---|---|
| Broker | EMQX Cloud |
| Server | `uc01a181.aka.ap-southeast-1.emqxsl.com` |
| MQTT TLS Port | `8883` |
| Protocol | MQTT over TLS |
| MQTT Topic | `esp32/led/control` |
| Authentication | Username and Password |
| Certificate | `emqxsl-ca.crt` |

The broker username and password are configured privately and should never be published in the GitHub repository.

The CA certificate is used to verify the broker's identity during the secure connection.

### Step 6: MQTT Connection and Subscription

The ESP32 MQTT client was initialized with the EMQX broker configuration.

The application establishes a secure MQTT connection using TLS.

After successful connection, the ESP32 subscribes to:

```text
esp32/led/control
```

It continuously listens for incoming MQTT messages.

### Step 7: LED Control Implementation

GPIO 2 was configured as an output pin.

The ESP32 processes incoming MQTT messages:

```c
ON  -> GPIO 2 HIGH -> LED ON

OFF -> GPIO 2 LOW  -> LED OFF
```

The MQTT event handler receives incoming messages and executes the corresponding LED control operation.

### Step 8: Web Interface Integration

A web-based interface provides ON and OFF buttons for controlling the LED.

The frontend uses HTML and CSS for its interface and JavaScript for interaction and MQTT communication.

The interface communicates with the MQTT broker, allowing commands to reach the ESP32 through the subscribed MQTT topic.

The web MQTT client must use the appropriate secure WebSocket endpoint and authentication settings configured in EMQX Cloud.

### Step 9: Testing with MQTTX

MQTTX was used to establish an MQTT client connection and verify communication.

Connection configuration:

- Host: EMQX Cloud server address
- Port: 8883
- Protocol: MQTT over TLS
- Username: EMQX username
- Password: EMQX password

After establishing the connection:

1. Create or select the MQTT topic `esp32/led/control`.
2. Publish the message `ON`.
3. Verify that the ESP32 receives the message.
4. Check that the LED turns ON.
5. Publish the message `OFF`.
6. Verify that the LED turns OFF.

The serial monitor was also used to observe MQTT connection status and LED control messages.

## 8. Building and Flashing the Project

Open the ESP-IDF terminal inside the project directory.

**Build the project:**

```bash
idf.py build
```

**Flash the firmware:**

```bash
idf.py -p COM5 flash
```

**Open the serial monitor:**

```bash
idf.py -p COM5 monitor
```

**Build, flash and monitor together:**

```bash
idf.py -p COM5 flash monitor
```

Replace `COM5` with your ESP32's actual serial port if it changes.

## 9. Expected Output

After successful implementation:

- ESP32 connects to the Wi-Fi network.
- Secure MQTT connection is established with EMQX Cloud.
- ESP32 successfully subscribes to the control topic.
- Publishing `ON` turns the physical LED ON.
- Publishing `OFF` turns the physical LED OFF.
- Serial monitor displays the corresponding status messages.

## 10. Key Learnings

Through this project, I gained practical experience in:

- Embedded C programming.
- ESP-IDF framework and project configuration.
- ESP32 GPIO interfacing.
- Wi-Fi connectivity and network initialization.
- MQTT publish-subscribe architecture.
- Cloud MQTT broker integration.
- Secure communication using TLS.
- MQTT client testing using MQTTX.
- Integration of embedded hardware with web technologies.

## 11. Future Improvements

- Add multiple LED and GPIO controls.
- Implement real-time device status monitoring.
- Develop a mobile application for remote control.
- Add sensor-based automation.
- Implement device monitoring and notifications.

## 12. Conclusion

Successfully developed an ESP32-based IoT LED Automation System that enables remote hardware control through MQTT communication. This project provided hands-on experience in embedded systems development, Wi-Fi networking, secure cloud communication, and IoT application integration.

---

**Developed using ESP32 | ESP-IDF | Embedded C | MQTT | EMQX Cloud**