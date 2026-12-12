# Lift-Alekseevich
An ESP32-powered 3D-printed miniature elevator with motorized sliding doors and integrated lighting. Built by a father for his son.


# Lift Alekseevich

My five-year-old son loves pressing elevator buttons and watching the doors open and close. So I decided to build him an elevator of his very own.

The project was designed in Shapr3D and manufactured using FDM 3D printing on an Anycubic Kobra S1.

The elevator is a standalone desktop model featuring automatic sliding doors, control buttons, and integrated cabin lighting. It can also be used as a night light.

## Specifications

### Electronic Components

| Component | Specifications | Quantity |
|---|---|---:|
| Microcontroller | ESP32 DevKit V1 (ESP-WROOM-32) | 1 |
| Servo motor | SG90, 5 V | 1 |
| Push button | Momentary | 2 |
| LED | 3 mm, warm white | 4 |
| MOSFET transistor | Lighting control | 1 |
| Resistor | LED current limiting | 4 |
| Resistor | 100 Ω | 1 |
| Resistor | 100 kΩ | 1 |
| Resistor | 1 kΩ, additional load | 4 |
| Power switch | Latching | 1 |
| Power supply | Power bank, 5 V | 1 |

### Mechanical Components

- Elevator housing.
- Door mechanism chassis.
- Sliding doors.
- Gear racks.
- Drive pinion.
- Interior decorative panels.
- Exterior decorative panels.
- Brass threaded inserts.
- Fasteners.

[Download 3D models on Printables](https://www.printables.com/model/1954204-elevator-with-working-doors)

Most mechanical components were specifically designed for this project and manufactured using 3D printing.

### Software and Equipment

| Purpose | Name |
|---|---|
| CAD design | Shapr3D |
| 3D printing | Anycubic Kobra S1 |
| Primary printing material | PLA / PLA+ |
| Programming language | C++ |
| Software framework | Arduino Framework |
| Hardware platform | ESP32 |

## Operating Logic

All electronic components are controlled by an ESP32 microcontroller.

### Door Control

- When the device is powered on, the doors automatically move to the open position.
- Pressing either of the two buttons toggles the target door position.
- The doors open and close smoothly.
- Pressing a button while the doors are moving reverses their direction.
- The last door position is not retained when the device is powered off.

The doors are driven by a single servo motor using a rack-and-pinion mechanism. The rotation of the pinion is converted into synchronized linear movement of the two door panels in opposite directions.

Servo motor end positions:

| Position | Angle |
|---|---:|
| Doors fully open | 5° |
| Doors fully closed | 175° |

```mermaid
flowchart TD
    A[Power on] --> B[Initialize ESP32]
    B --> C[Open doors]
    C --> D[Wait for button press]
    D --> E[Either button pressed]
    E --> F[Toggle target position]
    F --> G[Move doors smoothly]
    G --> H{Target position reached?}
    H -->|Yes| D
    H -->|No| I{Button pressed?}
    I -->|Yes| F
    I -->|No| G
```

### Lighting Control

The elevator cabin is illuminated by four warm-white LEDs.

Brightness is controlled by the microcontroller using pulse-width modulation (PWM) through a MOSFET transistor.

All four LEDs are controlled simultaneously. The firmware allows the maximum brightness and the brightness transition speed to be adjusted.

### Power Supply

The device is powered by a standalone 5 V power source.

To prevent the power bank from automatically shutting down due to low power consumption, an additional constant load consisting of four 1 kΩ resistors connected in parallel is used.

- Equivalent resistance: 250 Ω.
- Additional current consumption: 20 mA.
- Total power dissipation: 0.1 W.

## Electrical Schematic

<img width="1752" height="897" alt="Электрическая схема лифта Алексеевича на ESP32" src="https://github.com/user-attachments/assets/d09e930f-24a9-4668-88bc-8f2e59caa6a6" />


The microcontroller, servo motor, and lighting circuit are connected in parallel to a common 5 V power rail. All electronic components share a common ground (GND).

The servo motor and LEDs are powered directly from the power rail rather than from the microcontroller's GPIO pins.

### ESP32 Pin Assignment

| Pin | Function |
|---|---|
| GPIO18 | Servo motor control |
| GPIO25 | PWM lighting control |
| GPIO32 | Control button |
| GPIO33 | Control button |
| VIN / 5V | Power supply |
| GND | Common ground |

The buttons are connected using the ESP32's internal pull-up resistors (`INPUT_PULLUP`). Button debouncing is implemented in software.

The MOSFET gate is connected to the microcontroller's control pin through a 100 Ω resistor. A 100 kΩ pull-down resistor between the gate and ground ensures that the transistor remains off when no control signal is present.

Each LED has its own current-limiting resistor.

### Wiring Block Diagram

```mermaid
flowchart TD
    A[5V Power Bank] --> B[Power Switch]
    B --> C[5V Power Rail]
    C --> D[ESP32]
    C --> E[SG90 Servo Motor]
    C --> F[LEDs and Resistors]
    C --> G[Additional Load]
    H[Button 1] --> D
    I[Button 2] --> D
    D -->|GPIO18| E
    D -->|GPIO25 PWM| J[MOSFET]
    F --> J
    J --> K[Common Ground GND]
    D --> K
    E --> K
    G --> K
```

## Safety

This device is a hobby engineering project and has not been certified as a children's toy.

Keep fingers away from the moving door mechanism during operation. Children should only use the device under adult supervision.
