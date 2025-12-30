# STM32CubeMX Configuration Guide for SK6812 RGBW

## Timer Configuration (TIM3 ตัวอย่าง)

### 1. เปิด Timer
- Pinout & Configuration -> Timers -> TIM3
- Mode: PWM Generation CH1

### 2. Parameter Settings

สำหรับ **170MHz System Clock** (STM32G474 max speed):

```
Prescaler (PSC):           0
Counter Period (ARR):      212
Pulse (CCR1):              0
PWM Mode:                  PWM Mode 1
CH Polarity:               High
```

**คำนวณ:**
- Timer Clock = 170 MHz
- PWM Frequency = 170MHz / (212+1) = ~800 kHz
- Period = 1.25µs (ตาม SK6812 spec)

### 3. DMA Settings

- Add DMA Request: TIM3_CH1 (หรือ TIM3_UP)
- Direction: Memory to Peripheral
- Priority: High
- Mode: Normal
- Data Width: Half Word (16-bit)
- Increment Address: Memory only

### 4. NVIC Settings

- Enable TIM3 global interrupt
- Enable DMA interrupt

---

## Alternative Timer Settings

### สำหรับ 144MHz Clock:
```
Prescaler (PSC):           0
Counter Period (ARR):      179
T0H = 54
T1H = 108
```

### สำหรับ 80MHz Clock:
```
Prescaler (PSC):           0
Counter Period (ARR):      99
T0H = 30
T1H = 60
```

### สำหรับ 48MHz Clock:
```
Prescaler (PSC):           0
Counter Period (ARR):      59
T0H = 18
T1H = 36
```

---

## Pin Selection

แนะนำใช้ Timer pins ที่รองรับ DMA:

| Timer   | Channel | Pins (G474)              |
|---------|---------|--------------------------|
| TIM1    | CH1     | PA8, PE9                 |
| TIM2    | CH1     | PA0, PA5, PA15           |
| TIM3    | CH1     | PA6, PB4, PC6            |
| TIM4    | CH1     | PB6, PD12                |
| TIM8    | CH1     | PA15, PC6                |

---

## Code Changes for Different Timers

แก้ไขใน `sk6812.h`:

```c
// เปลี่ยน Timer ที่ใช้
#define SK6812_USE_TIM      htim3      // หรือ htim1, htim2, etc.
#define SK6812_TIM_CHANNEL  TIM_CHANNEL_1

// เปลี่ยน timing ตาม clock
#define SK6812_T0H  64      // ปรับตาม clock
#define SK6812_T1H  128     
#define SK6812_PERIOD 212   
```

---

## Level Shifter Notes

SK6812 ใช้ VCC 5V และ data logic:
- VIH (Input High) = 0.7 × VCC = 3.5V
- VIL (Input Low) = 0.3 × VCC = 1.5V

**STM32 3.3V output อาจไม่เพียงพอ!**

### วิธีแก้:
1. **ใช้ Level Shifter** (แนะนำ)
   - 74HCT125 (unidirectional)
   - SN74LVC1T45 (bidirectional)

2. **ใช้ Transistor Buffer**
   - 2N7000 MOSFET + Pull-up resistor

3. **ลด VCC ของ SK6812** (ไม่แนะนำ)
   - บาง SK6812 ทำงานได้ที่ 3.7-4.2V

---

## Wiring Diagram

```
    STM32G474                    SK6812 LED Strip
    ─────────                    ─────────────────
         PA6 ─────────────────── DIN
         GND ─────────────────── GND
                                 
    5V Power Supply
    ───────────────
         +5V ─────────────────── VCC
         GND ─────────────────── GND
```

**หมายเหตุสำคัญ:**
- ต่อ capacitor 100-1000µF ใกล้ VCC ของ LED strip
- ต่อ resistor 330-470Ω ที่ data line (optional แต่แนะนำ)
- GND ของ STM32 และ 5V supply ต้องต่อร่วมกัน!

---

## Troubleshooting

### LEDs ไม่ติด
1. ตรวจสอบ power supply (ต้อง 5V, กระแสเพียงพอ)
2. ตรวจสอบ GND ต่อร่วมกันหรือไม่
3. ใช้ oscilloscope ดู waveform ที่ data pin

### สีผิด / กระพริบ
1. Timing ไม่ถูกต้อง - ปรับ T0H, T1H
2. Data line ยาวเกินไป - ใช้ buffer/driver
3. Noise - เพิ่ม capacitor, ใช้ shielded cable

### ทำงานบางครั้ง
1. ตรวจสอบ level shifting
2. ลด cable length
3. เพิ่ม reset time (RESET_SLOTS)

### First LED ทำงาน แต่ที่เหลือไม่
1. LED แรกเสีย - ลองข้าม LED แรก
2. Power supply ไม่เพียงพอ
3. Data line เสียหาย