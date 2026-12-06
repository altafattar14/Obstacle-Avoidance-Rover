# Obstacle Avoidance Rover — Independent Wheel-Lift System

Arduino Uno four-wheel rover with independent rack-and-pinion wheel lifting.

## Hardware
- Arduino Uno
- 4 × 12 V, 150 RPM DC geared motors
- 2 × L298N motor drivers
- 4 × IR obstacle sensors
- 4 × MG995 servos
- PCA9685 16-channel servo driver
- 12 V motor supply and separate regulated 5–6 V high-current servo supply

## Current programmed behaviour
- All four drive motors are continuously commanded at the configured speed.
- Only one wheel-lift servo operates at a time.
- A detected wheel lifts, then stays lifted for 2 seconds.
- FL and FR lower automatically.
- RL and RR remain lifted after the hold period and lock the sequence until reset/manual return.

## Arduino libraries
Install **Adafruit PWM Servo Driver Library** and **Adafruit BusIO** using Arduino IDE Library Manager. PCA9685 address: `0x40`.

## Pin map

| Function | Arduino connection |
|---|---|
| FL motor, front L298N Channel B | IN3 D2, IN4 D4, ENB D3 PWM |
| FR motor, front L298N Channel A | IN1 D7, IN2 D8, ENA D5 PWM |
| RL motor, rear L298N Channel A | IN1 D10, IN2 D11, ENA D6 PWM |
| RR motor, rear L298N Channel B | IN3 A0, IN4 A1, ENB D9 PWM |
| IR FL / FR / RL / RR OUT | A2 / A3 / D12 / D13 |
| PCA9685 SDA / SCL | A4 / A5 |
| PCA9685 CH0 / CH1 / CH2 / CH3 | FL / FR / RL / RR servo signals |

Remove ENA/ENB jumpers on both L298N boards when using Arduino PWM. All grounds must be common.

## Power and safety
- Motors: 12 V supply through the L298N boards.
- MG995 servos: separate regulated 5–6 V supply sized for combined servo current. Never power them from Arduino 5 V.
- Connect Arduino GND, both L298N GNDs, PCA9685 GND, sensor GNDs and servo-supply negative together.
- Never connect 12 V to PCA9685 V+ or Arduino logic pins.
- L298N modules can run hot and have significant voltage drop; check motor stall current and driver temperature.
- Test with chassis raised. Verify motor direction and calibrate servo angles with linkages unloaded.
- Servo angles in the sketch are provisional. Avoid forcing mechanical hard stops.
- Servo movement is time-estimated; there is no position feedback.

## Adjustments
- `motorSpeed`: 0–255, default 150.
- `SERVO_MOVE_TIME`: estimated servo travel time, default 1000 ms.
- `HOLD_TIME`: hold duration, default 2000 ms.
- `homeAngle[]` and `liftAngle[]`: calibrate for the actual mechanism.
- `IR_ACTIVE_LOW`: default `true`; change to `false` if your sensor output goes HIGH on detection.

## Files
- `src/Obstacle_Rover.ino` — firmware
- `docs/Obstacle_Rover_Block_and_Connection_Diagram.pdf` — project diagram
