# Off-Grid Disaster SOS and Mesh Messaging Prototype

A low-cost, two-node ESP32 prototype that sends an emergency alert **without any cell tower, internet, WiFi router or satellite**. A victim node raises an alert either when its SOS button is pressed or when it detects strong shaking (earthquake simulation), and a receiver node sounds a buzzer alarm.

Built for a hardware hackathon on the theme **safety, security and disaster management**.

---

## Problem

During disasters such as earthquakes, floods and cyclones, mobile networks often fail exactly when people need them most. Phones lose signal, and victims cannot call for help or tell rescuers they are in danger.

## Solution

A small, cheap node that works **independently of all infrastructure**. It talks directly to a nearby receiver over ESP-NOW, the ESP32's built-in peer-to-peer radio protocol.

- **Manual SOS:** press one button to send an alert.
- **Automatic detection:** an MPU6050 motion sensor triggers the alert on strong shaking, so help can be called even if the victim cannot press anything.
- **Audible alarm:** the receiver node sounds a distinct buzzer pattern for each alert type.

---

## Features

- No internet, SIM card, WiFi router or satellite needed
- Two alert types with different buzzer patterns:
  - SOS button: Morse-style SOS pattern (... --- ...)
  - Earthquake / motion: rapid beeping
- Alarm stops automatically after 6 seconds (configurable)
- Serial Monitor logging with node ID, alert type and message counter
- Broadcast-based messaging, so more nodes can be added without changing any addresses
- Total hardware cost of roughly Rs 1,000 for both nodes

---

## Hardware required

| Component | Quantity | Node |
|---|---|---|
| ESP32 Dev Board | 2 | one per node |
| Push button | 1 | victim |
| MPU6050 accelerometer / gyro module | 1 | victim |
| 3-pin buzzer module (VCC, GND, I/O) | 1 | receiver |
| Breadboard | 1 | victim |
| Jumper wires | several | both |
| USB cables / power bank | 2 | both |

---

## Wiring

### Victim node

**MPU6050**

| MPU6050 pin | ESP32 pin |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |

**Push button**

| Button leg | ESP32 pin |
|---|---|
| One leg | GPIO 4 |
| Diagonally opposite leg | GND |

No external resistor is needed. The internal pull-up resistor is enabled in code.

### Receiver node

**3-pin buzzer module**

| Buzzer module pin | ESP32 pin |
|---|---|
| VCC | 3V3 |
| GND | GND |
| I/O | GPIO 25 |

> Most 3-pin buzzer modules are **low-level trigger** (they sound when the signal pin is LOW). If your buzzer sounds constantly and goes quiet during an alert, swap `BUZZER_ON` and `BUZZER_OFF` at the top of `receiver_node.ino`.

---

## How it works

```
 VICTIM NODE                                    RECEIVER NODE
 +-------------------+     ESP-NOW (2.4 GHz)     +-------------------+
 | Button  --+       |     broadcast packet      |                   |
 |           +--> ESP32 ------------------------> ESP32 --> Buzzer   |
 | MPU6050 --+       |  {nodeId, type, count,    |                   |
 +-------------------+   shakeValue}             +-------------------+
```

1. The victim ESP32 checks the button and the MPU6050 about 50 times per second.
2. If the button is pressed, or acceleration deviates from 1 g by more than the threshold, it broadcasts an alert packet.
3. The receiver ESP32 gets the packet, prints the details to the Serial Monitor, and sounds the matching buzzer pattern for 6 seconds.
4. A 3-second cooldown on the victim stops repeated triggers from flooding the receiver.

---

## Software setup

### 1. Install Arduino IDE

Download Arduino IDE 2.x from [arduino.cc](https://www.arduino.cc/en/software).

### 2. Add ESP32 board support

1. Go to **File > Preferences**.
2. Add this URL under *Additional boards manager URLs*:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
3. Open **Tools > Board > Boards Manager**, search for **esp32**, and install the package by **Espressif Systems**.

### 3. Install the USB driver (if the board is not detected)

Check the small chip near the USB port: install the **CP210x** driver for a CP2102/CP2104 chip, or the **CH340** driver for a CH340 chip.

No extra libraries are required. The MPU6050 is read directly over I2C.

### 4. Upload the code

1. Open `victim_node/victim_node.ino`.
2. Select **Tools > Board > ESP32 Dev Module** and choose the correct **Port**.
3. Click **Upload**. If you see `Connecting....`, hold the **BOOT** button on the board until uploading starts.
4. Unplug the board, plug in the second ESP32, open `receiver_node/receiver_node.ino`, and upload it the same way.

> Close the Serial Monitor before uploading, or you will get a port-busy error.

---

## Usage

1. Power both boards from USB, a laptop or a power bank. Keep them a few metres apart.
2. Open the receiver's Serial Monitor at **115200 baud** to see alert logs.
3. **Press the victim's button.** The receiver plays the SOS pattern for 6 seconds.
4. **Shake the victim node.** The receiver plays the rapid earthquake alarm for 6 seconds.

Example Serial Monitor output on the receiver:

```
Receiver ready. My MAC: XX:XX:XX:XX:XX:XX
==============================
ALERT from Victim Node 1
Type: SOS BUTTON PRESSED
Message #1
==============================
Alarm stopped. Waiting for next alert...
```

---

## Configuration

| Setting | File | Default | What it does |
|---|---|---|---|
| `SHAKE_THRESHOLD` | victim_node.ino | 0.40 | Shake sensitivity in g. Lower is more sensitive. |
| `COOLDOWN_MS` | victim_node.ino | 3000 | Minimum gap between two alerts. |
| `NODE_ID` | victim_node.ino | 1 | ID of the victim node (change it for extra nodes). |
| `ALARM_TIME` | receiver_node.ino | 6000 | Alarm duration in milliseconds. |
| `BUZZER_ON` / `BUZZER_OFF` | receiver_node.ino | LOW / HIGH | Flip these for a high-trigger buzzer. |

---

## Troubleshooting

| Problem | Fix |
|---|---|
| Upload fails with a pySerial error | Close the Serial Monitor, reselect the port, hold BOOT during upload, lower the upload speed to 115200, or try another USB cable (some are charge-only). |
| `MPU6050 NOT found` | Recheck SDA to GPIO 21, SCL to GPIO 22, VCC to 3V3 and GND. |
| Button does nothing | Make sure the two wires are on diagonally opposite legs of the button. |
| Victim says `sent` but the receiver shows nothing | Press EN on both boards, keep them within a few metres, and confirm each board has its own sketch. |
| Buzzer beeps constantly or never | Swap `BUZZER_ON` and `BUZZER_OFF` in the receiver code. |

---

## How this differs from existing systems

| | Satellite SOS phones | Android / app earthquake alerts | LoRa mesh (Meshtastic) | **This project** |
|---|---|---|---|---|
| Works without internet | Yes | No | Yes | **Yes** |
| Works without a satellite or license | No | Yes | Yes | **Yes** |
| Automatic trigger on shaking | No | Yes (needs network) | No (manual typing) | **Yes** |
| One-button SOS with no phone | No | No | No (needs paired phone) | **Yes** |
| Approximate cost | High | Free (needs a phone) | Moderate | **About Rs 1,000** |

---

## Current limitations

- ESP-NOW range is roughly 100 to 200 m in open space and much less through walls.
- The receiver knows which node is alerting but not where it is (no GPS yet).
- Alerts are broadcast, but nodes do not yet relay each other's messages.
- The earthquake trigger is a simple motion threshold, not real seismic analysis.

## Future scope

- **Multi-hop mesh relaying:** each node re-broadcasts alerts it hears so messages travel beyond one node's range.
- **LoRa module:** extend range to several kilometres.
- **GPS module:** include the victim's location in the alert.
- **Battery and solar power** for long-duration deployment.
- **Receiver display and phone app** showing alerts, node IDs and a map.
- **Smarter earthquake detection:** filter out false triggers from drops and bumps.

---

## Repository structure

```
.
├── README.md
├── victim_node/
│   └── victim_node.ino
└── receiver_node/
    └── receiver_node.ino
```

## Team

- Your Name / Team Name
- College Name

## License

Released under the MIT License. Feel free to use, modify and build on this project.
