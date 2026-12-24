# HiWonder 4-Channel Encoder Motor Module Documentation

## Overview
The HiWonder Encoder Motor Module is an I2C-based motor controller for 4 brushed DC motors with integrated Hall encoder feedback. It's designed for small wheeled robots and supports closed-loop speed control via encoder feedback.

---

## Hardware Specifications

### I2C Communication
- **Default I2C Address**: `0x34` (can be modified)
- **Bus Speed**: 400 kHz
- **Voltage Range**: DC 3V–12V (depends on motor)
- **Number of Channels**: 4 independent motor outputs (M1–M4)

### Supported Motor Types
1. **MOTOR_TYPE_WITHOUT_ENCODER** (0): No encoder feedback
2. **MOTOR_TYPE_TT** (1): Small TT motors
3. **MOTOR_TYPE_N20** (2): N20 geared motors
4. **MOTOR_TYPE_JGB37_520_12V_110RPM** (3): JGB37-520 motor with 1:90 gear ratio *(default)*

### JGB37-520 Motor Specifications (Most Common)
- **Rated Voltage**: 12V DC
- **No-load Speed**: 110 RPM
- **Rated Torque**: 10 kg·cm
- **Maximum Torque**: 15 kg·cm
- **Gear Ratio**: 1:90
- **Encoder Resolution**: 11 pulses per motor turn
- **Output Shaft Pulses**: **990 pulses per full rotation** (11 × 90)
- **Quadrature Decoding**: 3960 counts per rotation (4× decoding)

---

## I2C Register Map

### Configuration Registers

| Register | Hex | Dec | Purpose | Range | Notes |
|----------|-----|-----|---------|-------|-------|
| `MOTOR_TYPE_ADDR` | 0x14 | 20 | Motor type configuration | 0–3 | Set which motor model is attached |
| `MOTOR_ENCODER_POLARITY_ADDR` | 0x15 | 21 | Encoder direction polarity | 0 or 1 | Reverses encoder/motor direction if needed |
| `MOTOR_FIXED_PWM_ADDR` | 0x1F | 31 | Open-loop PWM control | -100 to +100 | Direct PWM duty cycle, no feedback |
| `MOTOR_FIXED_SPEED_ADDR` | 0x33 | 51 | Closed-loop speed control | Motor-dependent | Pulses per 10ms (typical: ±50) |
| `ADC_BAT_ADDR` | 0x00 | 0 | Battery voltage telemetry | — | Read battery voltage |
| `MOTOR_ENCODER_TOTAL_ADDR` | 0x3C | 60 | Cumulative encoder counts | — | Read total pulses per motor |

### Data Structure for Speed/PWM Commands
When writing speed or PWM commands, write **4 bytes** (one per motor channel):
```
[Motor1_Value, Motor2_Value, Motor3_Value, Motor4_Value]
```
- **Positive values**: Forward rotation
- **Negative values**: Reverse rotation
- **Zero**: Stop

### Speed Mode (Closed-Loop)
- **Range**: Typically ±50 (pulses per 10ms), adjust based on motor and load
- **Control**: Automatic PID on-board
- **Feedback**: Uses encoder counts to maintain target speed
- **Precision**: ±5–10% speed variation

### PWM Mode (Open-Loop)
- **Range**: -100 to +100 (percentage of max PWM)
- **Control**: Direct H-bridge PWM, no feedback
- **Use Case**: Simple forward/reverse without speed regulation

---

## Distance Calculation from Encoder Pulses

### Formula
```
Distance = (Total_Pulses / Pulses_Per_Rotation) × Wheel_Diameter × π

Example for JGB37-520 with 150mm wheel:
  Distance = (500 / 990) × 150mm × π
  Distance ≈ 237mm per 500 pulses
```

### For Your Project
If you read **P pulses** from an encoder motor:
- **Wheel rotations** = P / 990
- **Linear distance** = (P / 990) × (πD) where D = wheel diameter in mm

---

## Typical I2C Command Examples

### Initialize Motor Setup (at Startup)
```c
// Set motor type to JGB37-520
uint8_t motorType = 3;  // MOTOR_TYPE_JGB37_520_12V_110RPM
WireWriteDataArray(MOTOR_TYPE_ADDR, &motorType, 1);
delay(5);

// Set encoder polarity (0 = default, 1 = reversed)
uint8_t polarity = 0;
WireWriteDataArray(MOTOR_ENCODER_POLARITY_ADDR, &polarity, 1);
delay(5);
```

### Send Speed Command (Closed-Loop)
```c
// Move all 4 motors forward at speed 20 pulses/10ms
int8_t speeds[4] = {20, 20, 20, 20};  // Forward
WireWriteDataArray(MOTOR_FIXED_SPEED_ADDR, (uint8_t*)speeds, 4);

// Motor 1 & 3 forward, 2 & 4 reverse (differential steering)
int8_t steer[4] = {20, -15, 20, -15};
WireWriteDataArray(MOTOR_FIXED_SPEED_ADDR, (uint8_t*)steer, 4);

// Stop all motors
int8_t stop[4] = {0, 0, 0, 0};
WireWriteDataArray(MOTOR_FIXED_SPEED_ADDR, (uint8_t*)stop, 4);
```

### Send PWM Command (Open-Loop)
```c
// 50% forward on all motors
uint8_t pwm[4] = {50, 50, 50, 50};
WireWriteDataArray(MOTOR_FIXED_PWM_ADDR, pwm, 4);

// 75% reverse on motors 1&3, 50% forward on 2&4
int8_t pwm_mixed[4] = {-75, 50, -75, 50};
WireWriteDataArray(MOTOR_FIXED_PWM_ADDR, (uint8_t*)pwm_mixed, 4);
```

### Read Battery Voltage
```c
Wire.beginTransmission(0x34);
Wire.write(ADC_BAT_ADDR);
Wire.endTransmission();
Wire.requestFrom(0x34, 2);  // Read 2 bytes for 16-bit voltage
uint16_t batVoltage = Wire.read() | (Wire.read() << 8);
// voltage_mv = batVoltage * mV_per_count (depends on ADC calibration)
```

### Read Encoder Total Counts
```c
// Read 4-byte count for Motor 1 (each motor is 4 consecutive bytes)
Wire.beginTransmission(0x34);
Wire.write(MOTOR_ENCODER_TOTAL_ADDR);  // 0x3C
Wire.endTransmission();
Wire.requestFrom(0x34, 4);
uint32_t motor1_pulses = 0;
for (int i = 0; i < 4; i++) {
    motor1_pulses |= (Wire.read() << (i * 8));
}
// Motor 2: address 0x3C + 4, Motor 3: 0x3C + 8, Motor 4: 0x3C + 12
```

---

## Troubleshooting

### Motor Speed Not Responding
- **Check I2C wiring** (SDA, SCL, GND connections)
- **Verify I2C address** is 0x34 (can test with I2C scanner)
- **Check motor type setting** matches actual motor
- **Ensure power supply voltage** matches motor specs (typically 12V)

### Motor Rotates Wrong Direction
- Change `MOTOR_ENCODER_POLARITY_ADDR` from 0 to 1 (or vice versa)
- Alternatively, reverse the sign of speed commands

### Motor Speed Unstable or Won't Change
- **If in speed mode (closed-loop)**: Adjust speed range (try ±20 to ±50)
- **If in PWM mode (open-loop)**: Speed depends on supply voltage and load
- **Auto-stop**: Module auto-stops motors after ~1–2 seconds without new commands; resend periodically

### Encoder Counts Not Increasing
- **Wrong motor type** set in MOTOR_TYPE_ADDR
- **Encoder wiring** to motor disconnected
- **Motor not rotating** (check mechanical connection)

---

## Best Practices for Your Chassis Code

1. **Resend speed commands periodically** (~200ms) since the driver auto-stops without input
2. **Use signed integers** for speed values to handle reverse direction
3. **Test encoder polarity** at startup by rotating wheels and reading counts
4. **Calibrate speed range** for your specific motors under load
5. **Store wheel diameter** as a constant for distance calculations
6. **Use closed-loop speed mode** (MOTOR_FIXED_SPEED_ADDR) for stable motion control
7. **Monitor battery voltage** to detect low-power conditions

---

## References
- Official HiWonder Wiki: https://wiki.hiwonder.com/
- PX4 Autopilot Integration: https://docs.px4.io/v1.18/en/peripherals/hiwonder_emm
- JGB37-520 Motor Datasheet: https://manuals.plus/ae/33001192874

