# Two-Node Wireless Sensor Network

A wireless temperature and humidity monitor built from two Arduino Uno boards. One node reads a DHT11 sensor and sends the readings over 2.4 GHz radio (nRF24L01+). The other receives them, shows them on a 16×2 LCD and warns you if the link drops.

*Microprocessors and Microcontrollers, Project 6, Fall 2026*

**[Watch the demo (22 s)](media/demo.mp4)** · [Technical documentation](docs/Two-Node-WSN-Documentation.pdf) · [Slides](docs/Two_Node_Wireless_Sensor_Network.pptx)

## Contents

- [Features](#features)
- [How it works](#how-it-works)
- [Hardware](#hardware)
- [Wiring](#wiring)
- [Software setup](#software-setup)
- [Running the project](#running-the-project)
- [Radio configuration and packet format](#radio-configuration-and-packet-format)
- [Firmware walkthrough](#firmware-walkthrough)
- [Troubleshooting](#troubleshooting)
- [Limitations](#limitations)
- [Future work](#future-work)
- [Team](#team)

## Features

- Temperature, humidity and heat index, sent about every 2.5 s
- Compact 12-byte binary packet
- Failed sensor reads are detected and never transmitted
- Radio hardware check at startup on both nodes
- Receiver loop without `delay()`, so it keeps listening between screen updates
- `NO SIGNAL` warning after 6 s without a packet
- Serial logging on both nodes at 9600 baud

## How it works

```mermaid
flowchart LR
    subgraph TX["Node 1: Transmitter"]
        DHT[DHT11] -->|D2| U1[Arduino Uno]
        U1 -->|SPI| R1[nRF24L01+]
    end
    R1 -. "2.4 GHz, channel 108" .-> R2
    subgraph RXN["Node 2: Receiver"]
        R2[nRF24L01+] -->|SPI| U2[Arduino Uno]
        U2 -->|I2C| LCD[16x2 LCD]
    end
```

| Transmitter | Receiver |
|---|---|
| ![Transmitter node](docs/images/transmitter.jpg) | ![Receiver node](docs/images/receiver.jpg) |

## Hardware

| Component | Qty | Notes | Approx. cost (EGP) |
|---|---|---|---|
| Arduino Uno R3 | 2 | ATmega328P, 16 MHz | 460 |
| nRF24L01+ | 2 | 2.4 GHz transceiver, 1.9–3.6 V | 240 |
| DHT11 sensor module | 1 | 0–50 °C (±2 °C), 20–90 % RH (±5 %) | 50 |
| 16×2 LCD with I2C backpack | 1 | Address `0x27`, 5 V | 100 |
| Breadboard, jumper wires, power leads | — | | 70 |
| **Total** | | | **~920** |

## Wiring

### nRF24L01+ (same on both nodes)

| Radio pin | Arduino Uno |
|---|---|
| VCC | **3.3V** pin |
| GND | GND |
| CE | D9 |
| CSN | D10 |
| MOSI | D11 |
| MISO | D12 |
| SCK | D13 |
| IRQ | Not connected |

### DHT11 (transmitter only)

| Sensor pin | Arduino Uno |
|---|---|
| VCC | 5V |
| DATA | D2 |
| GND | GND |

### I2C LCD (receiver only)

| LCD pin | Arduino Uno |
|---|---|
| VCC | 5V |
| GND | GND |
| SDA | A4 |
| SCL | A5 |

> **Warning:** never connect the radio's VCC to 5 V.
>
> Both radios are powered directly from the Uno's 3.3V pin, with no external capacitor. If the radio fails to start or packets drop, try adding a capacitor of at least 10 µF across the radio's VCC and GND.

## Software setup

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. In **Library Manager**, install:

   | Library | Used for |
   |---|---|
   | `RF24` (TMRh20) | Radio driver |
   | `DHT sensor library` (Adafruit) | DHT11 reading and heat index |
   | `Adafruit Unified Sensor` | Dependency of the DHT library |
   | `LiquidCrystal I2C` (Frank de Brabander) | LCD driver |

   `SPI` and `Wire` come with the IDE.

## Running the project

### Repository layout

```
.
├── MicroProject/MicroProject.ino   # Transmitter
├── RX/RX.ino                       # Receiver
├── docs/                           # Report, slides, photos
├── media/demo.mp4
└── README.md
```

### Upload

1. Wire both nodes as above.
2. Open `MicroProject/MicroProject.ino`, select **Arduino Uno** and the first board's port, then upload.
3. Open `RX/RX.ino`, select the second board's port, then upload.
4. Power both nodes. Open the Serial Monitor at **9600 baud** to see the logs.

### What you should see

The LCD shows these in order:

| State | Line 1 | Line 2 |
|---|---|---|
| Booting | `Welcome` | `Starting...` |
| Ready, no packet yet | `Welcome` | `Waiting..` |
| Receiving | `T:23.5 H:67.0` | `HI:23.7 C` |
| Link lost | `Welcome` | `NO SIGNAL` |

To test the link-loss warning, power off the transmitter. The warning appears about 6 s after the last packet.

Example transmitter log:

```
Radio initialized successfully
Radio configuration completed
NRF24 CONNECTED!
start loop
Transmission finished
23.50
sent
```

Example receiver log:

```
LCD initialized
T=23.50 H=67.00 HI=23.66
```

## Radio configuration and packet format

These settings must match in both sketches.

| Setting | Value |
|---|---|
| Pipe address | `"NODE1"` |
| Channel | 108 (2.508 GHz) |
| Data rate | 1 Mbps |
| Power level | `RF24_PA_LOW` |
| Auto-acknowledge | Off |
| CRC | 16-bit (library default) |
| Payload size | 12 bytes, fixed |

Channel 108 sits above the usual Wi-Fi channels, which reduces interference. Check which frequencies are permitted where you operate the radios.

```cpp
typedef struct {
  float temperature;  // bytes 0–3,  °C
  float humidity;     // bytes 4–7,  % RH
  float heat;         // bytes 8–11, heat index in °C
} packet;
```

The struct is sent as raw bytes, so both ends need the same field order and types. Two Unos satisfy this. A different architecture may need explicit serialization.

## Firmware walkthrough

### Transmitter

`setup()` starts serial and the DHT11, then initializes the radio. It halts if `radio.begin()` fails.

Each `loop()`:

1. Reads temperature and humidity.
2. If either is `NaN`, logs `DHT read failed`, waits 2 s and retries.
3. Computes the heat index in Celsius with the Adafruit DHT library's `computeHeatIndex()`.
4. Sends the packet and logs the result.
5. Waits 2.5 s.

### Receiver

`setup()` starts the LCD, checks the radio and begins listening on pipe 1.

Each `loop()`:

1. Reads every packet waiting in the radio's buffer and records the arrival time.
2. Redraws the LCD if at least 2 s have passed since the last redraw.
3. Shows `NO SIGNAL` if more than 6 s have passed since the last packet.

| Timing | Value | Where |
|---|---|---|
| Send interval | 2.5 s plus read and send time | `delay(2500)` |
| LCD refresh | 2 s | `DISPLAY_INTERVAL` |
| Link timeout | 6 s | `TIMEOUT_MS` |

## Troubleshooting

| Symptom | What to check |
|---|---|
| `Radio hardware not responding!` or `RADIO ERR` | SPI wiring, CE/CSN pins, VCC on the 3.3V pin |
| Stuck on `Waiting..` | Transmitter powered; channel, address and payload size match; try a capacitor across the radio power pins |
| Frequent `NO SIGNAL` | Radio power stability, distance, obstacles, transmitter sensor errors |
| `DHT read failed` | DATA on D2, sensor power and ground |
| Blank LCD or solid blocks | Contrast trimmer on the backpack; address may be `0x3F` instead of `0x27` |
| Garbled serial text | Set the Serial Monitor to 9600 baud |

## Limitations

- **`sent` does not mean received.** Auto-acknowledge is off, so the transmitter gets no confirmation. Check the receiver to verify delivery.
- The link is one-way, with no retries, encryption or sequence numbers.
- A sensor fault also appears as `NO SIGNAL` on the receiver, because nothing is sent.
- The transmitter's radio check after configuration only prints a message; it does not halt.
- Debug prints remain in the code (`start loop` on the transmitter, a `0` after link loss on the receiver).

## Future work

- Several sensor nodes reporting to one receiver, using the radio's six receive pipes
- Buzzer alerts at set thresholds
- SD card data logging
- Sleep modes for battery operation

## Team

- Farah Elsaid
- Nada Hesham
- Amr Farouk
- Farah Ahmed
