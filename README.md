# ESP32 Stepper Motor Controller (28BYJ-48 + ULN2003)

This project demonstrates how to control a **28BYJ-48 stepper motor** with an **ESP32** using **FreeRTOS**, **ESP-IDF timers**, and **GPIO interrupts**.  
It supports **Full-step**, **Half-step**, and **Wave-drive** modes, with button-controlled rotation in both **clockwise** and **counter-clockwise** directions.

---

## Hardware Setup
![Breadboard setup with ESP32, ULN2003 driver, 28BYJ-48 stepper motor, and buttons](docs/setup.jpg)

---

## Features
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

## How It Works
1. The **28BYJ-48 stepper motor** is a unipolar motor with an internal gear reduction (~1/64).  
   - Without gearing: 32 steps/rev (11.25°/step in full-step mode).  
   - With gearing: ~2048 steps/rev (*full-step*) or ~4096 steps/rev (*half-step*).  

2. The **ULN2003 driver board** takes signals from the ESP32 on its 4 inputs (IN1–IN4) and powers the motor coils at 5V.  

3. **ESP32 + ESP-IDF logic**:  
   - Button press → ISR → sends GPIO pin number to a FreeRTOS queue.  
   - The main task reads from the queue and updates the motor direction.  
   - A high-resolution `esp_timer` runs periodically and calls `motor_step()`.  
   - `motor_step()` energizes the correct coil pattern depending on the selected step mode.  

4. **Stopping the motor**: if both buttons are pressed simultaneously → `esp_timer_stop()`.  
   Optionally, you can de-energize all coils with `coils_off()` to reduce heating.  

---

## Speeds
- **Safe stepping delay**: ~2–3 ms between steps (≈300–500 Hz).  
  Stable torque, no missed steps.  

- **Faster but less torque**: ~1.5 ms between steps (≈650 Hz).  
  Motor may skip if loaded.  

- **Theoretical upper limit**: ~1 ms between steps (≈1000 Hz).  
  Very low torque, easy to miss steps.  

### Practical RPM (with 1/64 gearbox)
- At 2 ms delay (500 Hz → 500 steps/sec):  
  - Half-step mode (4096 steps/rev): 500 / 4096 ≈ **7 RPM**  
  - Full-step mode (2048 steps/rev): 500 / 2048 ≈ **14 RPM**  

In practice, expect **7–12 RPM** reliable operation with the 28BYJ-48 + ULN2003.  
If you need higher speeds (>100 RPM), consider a larger stepper (e.g., NEMA17 with A4988/DRV8825 driver).  

---

## Hardware Requirements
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
