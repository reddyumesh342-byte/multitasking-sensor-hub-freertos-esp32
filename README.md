# Week 1 – Tasks and Scheduling

## Project
**Multitasking Sensor Hub with FreeRTOS (ESP32)**

## Objective
Build an ESP32 sensor hub that runs three independent FreeRTOS tasks:
1. DHT22 temperature and humidity reading.
2. LED heartbeat.
3. Serial reporting and timing measurements.

## Hardware and simulator
- ESP32 DevKit
- DHT22 temperature and humidity sensor
- Red LED and 220 Ω resistor
- Wokwi simulator

## Wiring
| Component pin | ESP32 connection |
|---|---|
| DHT22 VCC | 3V3 |
| DHT22 DATA/SDA | GPIO 13 |
| DHT22 NC | Not connected |
| DHT22 GND | GND |
| LED anode (+), through 220 Ω resistor | GPIO 2 |
| LED cathode (-) | GND |

Check the pin labels in the Wokwi component before wiring.

## Software libraries
Install these in Wokwi Library Manager:
- DHT sensor library by Adafruit
- Adafruit Unified Sensor

## FreeRTOS tasks
| Task | Priority | Period | Function |
|---|---:|---:|---|
| Sensor Task | 2 | 2500 ms | Reads DHT22 temperature and humidity |
| LED Task | 1 | 500 ms | Toggles the heartbeat LED |
| Serial Task | 1 | 3000 ms | Prints sensor values and timing data |

The tasks use `xTaskCreate()` and periodic scheduling with `vTaskDelayUntil()`.
A mutex protects the shared sensor/timing structure.

## Timing observations
Observed in the supplied Serial Monitor output:
- Sensor period: approximately 2499–2500 ms
- Sensor read execution: approximately 6 ms
- LED period: 500 ms
- LED operation execution: 0 ms at millisecond timer resolution
- Serial period: approximately 2999–3000 ms

The first period values are 0 ms because no previous task start exists yet. The first DHT22 sample was invalid, while subsequent samples were valid (24.00 °C and 40.00% in the captured run). The firmware preserves the last valid sample if a later read fails.

## Task diagram
```mermaid
flowchart TD
    A[ESP32 startup] --> B[Initialize DHT22 and LED]
    B --> C[Create data mutex]
    C --> D[Create FreeRTOS tasks]
    D --> E[Sensor Task - Priority 2]
    D --> F[LED Task - Priority 1]
    D --> G[Serial Task - Priority 1]
    E --> H[Read temperature and humidity]
    H --> I[Update shared data under mutex]
    F --> J[Toggle LED and measure period]
    G --> K[Read shared data under mutex]
    K --> L[Print readings and timing]
```

## How to run
1. Open the project in Wokwi.
2. Install the two libraries listed above.
3. Confirm the wiring matches the table.
4. Start the simulation.
5. Open Serial Monitor at **115200 baud**.
6. Observe temperature, humidity, and task timing reports.

## Evidence to add
Add your own Wokwi screenshots to the `screenshots/` folder:
- `circuit.png` – complete circuit
- `serial-monitor.png` – successful sensor readings and timing
- `led-working.png` – LED heartbeat during simulation

## Conclusion
The Wokwi test demonstrated three independently scheduled FreeRTOS tasks, DHT22 readings, LED heartbeat operation, mutex-protected shared data, and periodic timing measurements.
