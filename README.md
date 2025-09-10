# 🚀 ESP32 Stepper Motor Controller (28BYJ-48 + ULN2003)

This project demonstrates how to control a **28BYJ-48 stepper motor** with an **ESP32** using **FreeRTOS**, **ESP-IDF timers**, and **GPIO interrupts**.  
It supports **Full-step**, **Half-step**, and **Wave-drive** modes, with button-controlled rotation in both **clockwise** and **counter-clockwise** directions.

---

## 📸 Hardware Setup
![Breadboard setup with ESP32, ULN2003 driver, 28BYJ-48 stepper motor, and buttons](docs/setup.jpg)

---

## 📌 Features
- Control of 28BYJ-48 stepper motor via **ULN2003 driver board**
- **Three stepping modes**:
  - Half-step (best precision)
  - Full-step (best torque)
  - Wave-drive
- **Button inputs** for clockwise / counter-clockwise rotation
- **Stop control** using both buttons simultaneously
- **Periodic motor stepping** using `esp_timer`
- **Debouncing logic** with FreeRTOS queue

---

## 🛠 Hardware Requirements
- **ESP32 DevKit v1** (or similar)
- **28BYJ-48 stepper motor**
- **ULN2003 driver board**
- 2x **Push buttons**
- Jumper wires, breadboard, and 5V power supply

### Pin Connections
| ESP32 Pin | ULN2003 Input |
|-----------|---------------|
| GPIO14    | IN1           |
| GPIO27    | IN2           |
| GPIO26    | IN3           |
| GPIO32    | IN4           |

| ESP32 Pin | Button |
|-----------|--------|
| GPIO22    | Clockwise rotation button |
| GPIO23    | Counter-clockwise button  |

---