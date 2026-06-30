# ESP32 32x32 LED Matrix Game Console

A retro-style multi‑game console built using an **ESP32 Dev Kit** and a **32x32 monochrome LED matrix** made of 16 MAX7219 8x8 modules.

This project combines low-level LED control, differential rendering, Bluetooth gamepad input, and multiple classic-style games in a single embedded system.


---

## Video:
[![VIDEO](https://i.ytimg.com/vi/fXLSphPh5c4/oardefault.jpg?sqp=-oaymwEoCM0CENAFSFqQAgHyq4qpAxcIARUAAIhC2AEB4gEKCBgQAhgGOAFAAQ==&rs=AOn4CLCU05Fl0xlQGZNVRlk-gMstGwEIww&usqp=CCk)](https://www.youtube.com/shorts/fXLSphPh5c4)


---

# 1. Hardware Architecture

## Components

- ESP32 Dev Kit
- 16 × MAX7219 8x8 LED matrix modules
- Passive buzzer (GPIO 4)
- Bluetooth joystick (classic Bluetooth, not BLE)
- 5V power supply (recommended external supply for matrix)

---

# 2. LED Matrix Configuration

## Physical Layout (4x4 modules)

The 16 modules are arranged in a square grid:

```
+----+----+----+----+
| 16 | 15 | 14 | 13 |
+----+----+----+----+
|  9 | 10 | 11 | 12 |
+----+----+----+----+
|  8 |  7 |  6 |  5 |
+----+----+----+----+
|  1 |  2 |  3 |  4 |
+----+----+----+----+
```

Each module = 8x8 pixels  
Total resolution = **32 x 32 pixels**

---

## Daisy Chain Data Flow

```
ESP32
  │
  │ DIN (GPIO 23)
  ▼
+--------+     +--------+     +--------+            +--------+
| MAX7219| --> | MAX7219| --> | MAX7219| -->  ...   | MAX7219|
|   #1   |     |   #2   |     |   #3   |            |   #16  |
+--------+     +--------+     +--------+            +--------+
      DOUT ───────────────► DIN ───────────────► DIN
```

### Pin Connections

| MAX7219 | ESP32 GPIO |
|----------|------------|
| DIN      | 23         |
| CLK      | 18         |
| CS       | 5          |
| VCC      | 5V         |
| GND      | GND        |

Each module's DOUT connects to the next module's DIN.

## Detailed Wiring (ASCII Schematic)

```
                +----------------------+
                |       ESP32          |
                |----------------------|
                | GPIO23  (DATA)   ----|-------------------- DIN (Module 1)
                | GPIO18  (CLK)    ----|-------------------- CLK (All Modules)
                | GPIO5   (CS)     ----|-------------------- CS  (All Modules)
                | GPIO4   (BUZZ)   ----|---- Buzzer +
                | GND               ---|---- GND (All Modules + Buzzer)
                | 5V (External)     ---|---- VCC (All Modules)
                +----------------------+
```

---

## Module Orientation

Due to physical assembly:

- Row 0 (1–4) → Normal
- Row 1 (5–8) → Rotated 180°
- Row 2 (9–12) → Normal
- Row 3 (13–16) → Rotated 180°

The firmware automatically compensates rotation in software.

---

# 3. Coordinate System

Global coordinate space:

```
(0,0) bottom-left
(31,31) top-right
```

All games use this unified coordinate system.

Rendering pipeline:

1. Global (x,y)
2. Map to module index
3. Apply rotation compensation
4. Convert to MAX7219 internal coordinates
5. Set pixel

---

# 4. Bluetooth Controller Setup

The ESP32 uses **Bluetooth Classic**.

### Default device name:

```
ESP32-BT-Matrix-Led
```

### Pairing Steps

1. Power the device
2. Enable Bluetooth on your controller or phone
3. Search for devices
4. Select: `ESP32-BT-Matrix-Led`
5. If prompted for PIN:

```
1234
```

Once paired, button presses are received as serial commands.

---

# 5. System States

The firmware uses a state machine:

```
OFF
MENU
SNAKE
TETRIX
PONG
DOOM
TEST
```

Transitions are handled through controller input.

---

# 6. Menu Navigation

### Controls

| Button | Action |
|---------|--------|
| F / B   | Navigate menu |
| START   | Select |
| X       | Exit (if paused) |

Menu Items:

- SNAKE
- TETRIS
- PONG
- DOOM
- MUSIC
- TEST
- OFF

---

# 7. Games Overview

## Snake

- Classic snake gameplay
- Speed increases when eating
- Collision detection
- Pause / Exit system

---

## Tetrix

- 7 real Tetris pieces
- Differential rendering engine
- Line clear animation
- Preview window
- Background music (optional)
- Pause / Exit

---

## Pong

- Dynamic ceiling mechanic
- Ceiling lowers after configurable number of paddle returns
- Lives system
- Increasing speed
- Reset logic after Game Over

---

## Doom (32x32 Raycasting Engine)

- Simplified raycasting engine
- Enemies integrated as wall-type tiles
- 3x3 minimal enemy representation
- Level system
- Countdown timer
- Sound effects
- Mini-map toggle
- Game Over screen
- Pause system
- Only re-renders when movement occurs (performance optimized)

---

## Test Mode

- Hardware diagnostic mode
- Single pixel path traversal
- Perimeter + diagonal + module sweep + zig-zag scan
- Does not interfere with other rendering modes

---

# 8. Audio System

- Passive buzzer on GPIO 4
- Used for:
  - Menu navigation
  - Game events
  - Countdown warnings
  - Game Over
  - Weapon effects (Doom)
  - Pong collisions
  - Tetrix line clears

Audio is non-blocking where possible.

---

# 9. Rendering Strategy

The project avoids full-screen redraws when unnecessary.

Techniques used:

- Differential rendering (Tetrix)
- Movement-based refresh (Doom)
- Controlled pixel overwrite (Test mode)
- Selective redraw on state transitions

This ensures:

- Stable frame timing
- Lower CPU load
- Cleaner visual transitions

---

# 10. Power Recommendations

- Use stable 5V external supply for matrix
- Ensure common ground between ESP32 and MAX7219 chain
- Avoid powering full 16 modules from weak USB ports

---


# 📜 License

Free to use for educational and experimental purposes.

