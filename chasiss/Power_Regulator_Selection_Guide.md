# Power Regulator Selection Guide for HiWonder Chassis

## Overview
Your chassis has **two separate power domains**:
1. **12V Power Domain** — HiWonder Motor Board (direct from battery)
2. **5V Power Domain** — ESP32-S3 & Digital Servo (from regulator)

This guide helps you select the right voltage regulators.

---

## Power Requirement Analysis

### Component Power Consumption

| Component | Voltage | Current | Power | Type |
|-----------|---------|---------|-------|------|
| **HiWonder Board (idle)** | 12V | 50-100mA | 0.6-1.2W | Quiet |
| **HiWonder Board (4 motors @ full)** | 12V | 6-8A | 72-96W | ⚠️ High |
| **ESP32-S3** | 3.3V or 5V | 100-200mA | 0.33-1W | Moderate |
| **Digital Servo (idle)** | 5V | 10-20mA | 0.05-0.1W | Very Low |
| **Digital Servo (turning)** | 5V | 200-500mA | 1-2.5W | Moderate |
| **I2C Pull-up Resistors** | 5V | 5-10mA | 0.025-0.05W | Negligible |

### Total System Requirements
```
Motor Power:     12V @ 6-8A    (72-96W)      ← Direct from battery
Control Power:   5V @ 300-500mA (1.5-2.5W)   ← From regulator
Control Power:   3.3V @ 50-100mA (0.16-0.33W) ← From ESP32 internal
```

---

## Regulator Options (Recommended Order)

### ⭐ **BEST CHOICE: LM7805 Linear Regulator**

```
Input (12V Battery) ──┬──> [LM7805] ──> Output (5V @ 1A)
                      │
                     GND ──────────────────> GND
```

**Specifications:**
- **Input Voltage:** 7V–25V (12V is perfect)
- **Output Voltage:** Fixed 5V
- **Output Current:** 1A (plenty for servo + ESP32)
- **Cost:** $1-2 USD
- **Availability:** Very common, all electronics stores

**Pros:**
- ✅ Dirt cheap
- ✅ Extremely reliable
- ✅ No programming required
- ✅ Works immediately
- ✅ Perfect for 12V input

**Cons:**
- ❌ Generates heat (not efficient)
- ❌ Needs heatsink for high current
- ❌ No protection features

**Best For:** Your chassis (simple, proven solution)

---

### ⭐⭐ **BETTER: AMS1117-5V Linear Regulator**

```
Input (12V) ──┬──> [AMS1117-5V] ──> Output (5V @ 600mA)
              │
             GND ──────────────────> GND
```

**Specifications:**
- **Input Voltage:** 4.75V–15V (perfect for 12V)
- **Output Voltage:** Fixed 5V
- **Output Current:** 600mA
- **Cost:** $0.50-1 USD
- **Availability:** Very common on cheap breakout boards

**Pros:**
- ✅ Cheaper than LM7805
- ✅ SMD package = compact
- ✅ Lower dropout voltage
- ✅ Easier to find as module

**Cons:**
- ❌ Less current (600mA vs 1A)
- ❌ Smaller heatsink

**Best For:** Space-constrained chassis

---

### ⭐⭐⭐ **BEST EFFICIENCY: MP1584 Switching Regulator**

```
Input (12V) ──┬──> [MP1584] ──> Output (5V @ 3A)
              │                   (adjustable)
             GND ──────────────────> GND
```

**Specifications:**
- **Input Voltage:** 4.5V–28V
- **Output Voltage:** 0.8V–20V (adjustable, set to 5V)
- **Output Current:** 3A
- **Efficiency:** 92-96% (much more efficient)
- **Cost:** $2-3 USD
- **Availability:** Common on Amazon as module

**Pros:**
- ✅ Highly efficient (less heat)
- ✅ High current output (3A)
- ✅ Adjustable voltage (5V or 3.3V)
- ✅ Compact size
- ✅ Works great for robotics

**Cons:**
- ⚠️ Slightly higher cost
- ⚠️ Small SMD components
- ⚠️ Needs adjustment for 5V

**Best For:** Long battery life, serious robotics

---

### ⭐⭐⭐⭐ **PREMIUM: RECOM R-78E5.0-0.5 Isolated Regulator**

```
Input (12V) ──┬──> [R-78E5.0] ──> Output (5V @ 500mA)
              │                   (isolated)
             GND ──────────────────> GND
```

**Specifications:**
- **Input Voltage:** 7V–36V
- **Output Voltage:** Fixed 5V
- **Output Current:** 500mA
- **Isolation:** 1000V DC (reduces EMI/noise)
- **Cost:** $5-10 USD
- **Availability:** Industrial suppliers

**Pros:**
- ✅ Galvanic isolation (no ground bounce)
- ✅ Excellent for I2C reliability
- ✅ Industrial grade reliability

**Cons:**
- ❌ Expensive for hobby project
- ❌ Overkill for simple chassis

**Best For:** Professional applications with EMI concerns

---

## Recommended Setup Comparison

| Feature | LM7805 | AMS1117 | MP1584 | R-78E | Recommendation |
|---------|--------|---------|--------|-------|-----------------|
| **Cost** | $ | $ | $$ | $$$$ | LM7805 / MP1584 |
| **Efficiency** | 50% | 60% | 95% | 92% | MP1584 |
| **Current** | 1A | 600mA | 3A | 500mA | MP1584 |
| **Heat** | High | Medium | Low | Low | MP1584 |
| **Complexity** | Simple | Simple | Medium | High | LM7805 |
| **Availability** | Excellent | Good | Good | Poor | LM7805 |
| **Reliability** | Proven | Good | Excellent | Excellent | LM7805 |

---

## Circuit Diagrams

### Option 1: LM7805 (Simplest)
```
        ┌─────────────────────────────────────┐
        │                                     │
    12V Battery                           GND
        │                                     │
        ├──┬──────────────────────────┬───────┘
        │  │                          │
       (+) C1=0.33µF                 C2=0.1µF
        │  │  +                       │  +
        │  ├──LM7805───────┬─────────┐│
        │  │               │         ││
        │  │              5V ◄──────(+)◄─── To ESP32 & Servo (5V)
        │  │               │         │
        │  │              GND◄───────┴─────── To Ground
        │  │               │
        └──┴───────────────┴─────────────────── Ground

Component List:
- LM7805 Linear Regulator (TO-220 or TO-92)
- C1: 0.33µF (or 0.1µF) Electrolytic capacitor
- C2: 0.1µF Ceramic capacitor
- Heatsink (small aluminum) for LM7805
```

**Current Draw Calculation:**
```
Servo idle:     20mA
ESP32:         150mA
I2C/misc:       30mA
────────────────────
Total @ idle:  200mA  ✅ Well within 1A limit
```

---

### Option 2: MP1584 (Best Efficiency)
```
        ┌──────────────────────────────────┐
        │                                  │
    12V Battery                        GND
        │                                  │
        ├─┬────────────────────────────┬──┘
        │ │                            │
        │C1=22µF                       C2=22µF
        │ │  +                         │  +
        │ ├─[MP1584]────┬──────────────┤
        │ │              │             │
        │ │   ADJ ◄──5V Set (via resistor divider)
        │ │              │
        │ │             5V ◄─────(+)◄─── To ESP32 & Servo
        │ │              │             │
        └─┴──────────────GND◄──────────┘
                         │
                    To Ground
```

**MP1584 Adjustment (if adjustable version):**
```
Vout = 0.8V × (1 + R2/R1)
For 5V:  R1=10kΩ, R2=51kΩ
```

---

## My Recommendation for Your Chassis

### **SHORT TERM (Testing): LM7805**
```
✅ Cost:        $1-2
✅ Reliability: 100% proven
✅ Setup:       5 minutes
✅ Quality:     Good for hobby
```

**Shopping List:**
- 1x LM7805 (TO-220 package) - $1
- 1x Aluminum heatsink - $0.50
- 2x Capacitors (0.33µF + 0.1µF) - $0.50
- **Total: ~$2**

**Wiring (3 wires only!):**
```
12V Battery (+) ──> LM7805 pin 1 (IN)
12V Battery (-) ──> LM7805 pin 2 (GND)
LM7805 pin 3 (OUT) ──> ESP32 5V + Servo 5V
LM7805 pin 2 (GND) ──> ESP32 GND + Servo GND
```

---

### **LONG TERM (Production): MP1584**
```
✅ Cost:        $2-3
✅ Efficiency:  95% (less heat, longer battery)
✅ Reliability: Excellent
✅ Quality:     Professional grade
```

**Advantages:**
- Runs cooler (no heatsink needed)
- Battery lasts 2x longer
- Adjustable voltage (5V or 3.3V)
- Future-proof

---

## Heat Dissipation Calculation

### LM7805 with 1A output at 12V input:
```
Power dissipated = (Vin - Vout) × Iout
                 = (12V - 5V) × 1A
                 = 7W of heat! ⚠️

Temperature rise = Power × Thermal Resistance
                 = 7W × 50°C/W (without heatsink)
                 = 350°C rise! ❌ WILL BURN!

With heatsink (5°C/W):
                 = 7W × 5°C/W
                 = 35°C rise ✅ Safe
```

**Conclusion:** Always use heatsink with LM7805 for 12V→5V

### MP1584 with 500mA output at 12V input:
```
Power dissipated = 95% efficient
                 = 7W × (1 - 0.95)
                 = 0.35W of heat ✅ Negligible
No heatsink needed!
```

---

## Wiring Precautions

### ⚠️ CRITICAL POINTS

1. **Place capacitors CLOSE to regulator pins** (within 1 inch)
   ```
   ❌ WRONG:  Battery ──2 feet── Capacitor ──2 feet── LM7805
   ✅ RIGHT:  Battery ──Capacitor ──[LM7805]── Capacitor ──Device
   ```

2. **Use thick wires for 12V line** (at least 16AWG for >1A)
   ```
   ❌ WRONG:  Thin servo wire for 12V power
   ✅ RIGHT:  12AWG or 14AWG for motor board
   ```

3. **Connect ground properly** (multiple ground points)
   ```
   Battery GND ──┬──> HiWonder Board GND
                 ├──> Regulator GND
                 └──> ESP32 GND (common ground essential!)
   ```

4. **Use a fuse** between battery and regulator
   ```
   Battery (+) ──[10A Fuse]──> LM7805 IN
   ```

---

## Component Links (Example Suppliers)

### LM7805 Option
- Amazon: Search "LM7805 voltage regulator TO-220"
- Part cost: $0.50-$1.50 USD

### AMS1117-5V Module
- Amazon: Search "AMS1117-5V breakout board"
- Pre-assembled board with capacitors
- Cost: $1-2 USD

### MP1584 Module (Recommended)
- Amazon: Search "MP1584 buck converter module 5V"
- Pre-assembled with adjustment
- Cost: $2-3 USD
- Usually includes heatsink

### Complete Kit
- Amazon: Search "12V to 5V converter kit" or "buck converter 12V 5V"
- Contains everything needed
- Cost: $3-5 USD

---

## Quick Selection Decision Tree

```
                    ┌─── START ───┐
                    │             │
         Do you want to test NOW?
            /            \
          YES              NO
           │                │
           ├─> LM7805 ✅    │
           │  ($1 quick)    │
           │                │
           │        Want long battery life?
           │         /           \
           │       YES             NO
           │        │              │
           │   MP1584 ⭐⭐⭐    LM7805 ✅
           │  (efficient)       (simple)
           │        │              │
           │        └──> Use Heatsink!
           │
        Follow wiring above
           │
        Power on!
```

---

## Testing After Installation

### Voltage Check
```bash
Multimeter Mode: DC Voltage
Probe (+): Output of regulator (should be 5V ± 0.5V)
Probe (-): GND
Expected: 4.5V to 5.5V ✅

If 0V: Check connections, reverse wires
If >6V: Regulator failed, replace
```

### Current Draw Check
```bash
Multimeter Mode: DC Current
Insert in series between regulator output and ESP32 power
Expected: 100-200mA at idle ✅
         500mA when servo turns ✅
If >1A: Short circuit, check wiring!
```

### Temperature Check
```
LM7805 heatsink temperature: Touch with finger
Expected: Warm (not hot, should hold for 3+ seconds) ✅

MP1584 temperature: Touch
Expected: Barely warm ✅
```

---

## Summary

| **Your Best Choice** | **LM7805** | **MP1584** |
|---|---|---|
| **For immediate testing** | ✅ BEST | ⭐ |
| **For final build** | ✅ Works | ⭐⭐⭐ BEST |
| **Cost** | $1-2 | $2-3 |
| **Setup time** | 5 min | 10 min |
| **Reliability** | Proven | Excellent |
| **Heat generation** | Needs heatsink | Minimal |

**🎯 RECOMMENDATION: Buy MP1584 module (~$3), install once, run forever!**

