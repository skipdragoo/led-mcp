````markdown
# Claude-Controlled LED & Arduino Project – Design Notes

## 1. Overarching Goal

Build a setup where **Claude can control physical lights and displays via MCP**, using:

- An **MCP server** on the PC (Python) that talks to hardware over serial.
- An **Arduino** driving:
  - A **WS2812B (NeoPixel-style) LED strip**.
  - Optionally a **16x2 I²C LCD**.
- A **flexible protocol** so Claude can:
  - Issue **high-level commands** (e.g. “run TRON fire for 5 seconds”).
  - Or define **generic patterns** as “clips” with keyframes and transitions that are expanded into frames by the MCP helper.

Long term, Claude should be able to:
- Invent new light patterns in natural language.
- Convert those into **structured pattern descriptions** (JSON).
- The MCP helper turns those into **frames** and sends them over serial to the Arduino.

---

## 2. Hardware Setup (Current)

### 2.1 Arduino

- Board: Arduino-class (Nano/Uno-style).
- Connected to PC via USB for:
  - Programming.
  - Serial communication for MCP → Arduino commands.

### 2.2 WS2812B LED Strip

- Strip type: **5V addressable** (WS2812B / NeoPixel-style).
- Pad labels between LEDs: `GND`, `DO`, `-`, `DI`, `5V`.
  - **GND** – ground.
  - **DI** – data in (from Arduino).
  - **DO** – data out (to next strip, currently unused).
  - **5V** – power.
  - Middle `-` pad ignored.
- Practical wiring for testing:
  - **Data**: `DI → Arduino digital pin 6`.
  - **Power** (recommended):
    - External **5V regulator** fed from 9V via a breadboard power module.
    - `5V_reg → strip 5V`.
    - **Common ground**:
      - `regulator GND ↔ strip GND ↔ Arduino GND`.
    - Arduino still powered by USB.
  - USB-only power caused flicker; external 5V fixed it.

### 2.3 I²C 16x2 LCD

- Pins: `GND`, `VCC`, `SDA`, `SCL`.
- Wiring (on Uno/Nano):
  - `GND → Arduino GND`.
  - `VCC → 5V` (either Arduino 5V or external 5V with common ground).
  - `SDA → A4`.
  - `SCL → A5`.
- I²C address: **0x27** (confirmed via scanner sketch).
- Library: `LiquidCrystal_I2C`.
- Behavior:
  - Simple “Hello, world” sketches work, but sometimes show garbled or leftover characters.
  - This seems more like **initialization / clearing quirks** than permanent hardware failure.
  - For now, LCD is considered **optional/secondary** while LED strip is primary focus.

---

## 3. Serial Protocols Used So Far

### 3.1 Early BLINK Protocol (for Built-in LED)

Initial testing with a **very simple serial protocol**:

- Commands like:
  - `BLINK <times> <speedMs>`
- Behavior:
  - Arduino parsed `BLINK` lines.
  - Blinked `LED_BUILTIN` (and optionally another LED on pin 8) that many times at the given delay.
- Key learning:
  - Opening the serial port from the PC resets the Arduino.
  - Needed a **delay (~2 seconds)** after opening the port before sending commands.

### 3.2 SOLID / FIRE Protocol (LED Strip Patterns on Arduino)

Then we added **FastLED** and realized patterns directly on Arduino:

- Commands:
  - `SOLID R G B`
    - Set entire strip to a solid color.
  - `FIRE [delayMs]`
    - Run a **warm fire** animation using Fire2012-style algorithm.
  - Later extended conceptually to:
    - `COOLFIRE [delayMs]`
      - Same Fire2012 motion, but with a **TRON-like blue/cyan color ramp** instead of warm fire colors.

- Implementation concepts:
  - **Mode enum**:
    - `MODE_SOLID`.
    - `MODE_FIRE_WARM`.
    - `MODE_FIRE_COOL` (for blue/cyan “cool fire”).
  - `loop()`:
    - If in a fire mode, repeatedly call `Fire2012()` and `FastLED.show()` with a delay `fireDelayMs`.
    - If in solid mode, no ongoing animation in `loop()`; color is static until the next command.

This gives a **standalone animation engine on the Arduino**, controlled by simple textual commands.

---

## 4. Current Arduino Sketch (FRAME-Based)

We then created a **new, dedicated sketch** focused on a generic **FRAME protocol**, leaving patterns to be computed on the PC side.

### 4.1 Behavior

- Uses **FastLED** with:
  - `LED_PIN = 6`.
  - `NUM_LEDS = 30` (configurable).
  - `BRIGHTNESS = 64`, `LED_TYPE = WS2812B`, `COLOR_ORDER = GRB`.

- State machine for input:
  - `STATE_IDLE`:
    - Expects a command like:  
      `FRAME N`
    - If valid:
      - Sets `frameExpectedCount = min(N, NUM_LEDS)`.
      - Sets `frameIndex = 0`.
      - Switches to `STATE_FRAME`.
  - `STATE_FRAME`:
    - Expects **N lines** (where N = `frameExpectedCount`) of:
      - `R G B`
    - For each line:
      - Parse R, G, B.
      - Clamp each to `0–255`.
      - Set `leds[frameIndex] = CRGB(r, g, b)`.
      - Increment `frameIndex`.
    - When `frameIndex >= frameExpectedCount`:
      - Call `FastLED.show()` to display the full frame.
      - Switch back to `STATE_IDLE`.
      - Print a debug message over Serial (e.g., `FRAME DONE, showed N pixels`).

- Parsing details:
  - Input is read line-by-line via Serial and accumulated into `String inputLine`.
  - On newline `\n`, `handleLine()` is called.
  - Pixel lines are in the form:
    - `R G B` (with spaces as separators).

### 4.2 Manual Testing Flow (Serial Monitor)

From Serial Monitor (115200 baud, newline enabled):

1. Send:
   ```text
   FRAME 5
````

→ Arduino replies:

* `FRAME START: expecting 5 pixels (R G B lines)`

2. Then send 5 pixel lines:

   ```text
   255 0 0
   255 0 0
   0 0 255
   0 0 255
   0 0 0
   ```

* Result:

  * First 2 LEDs red.
  * Next 2 LEDs blue.
  * 5th LED off.
  * Remaining LEDs unchanged from previous state.
* Arduino prints:

  * `FRAME DONE, showed 5 pixels`.

This **FRAME protocol** is now the main generic interface between the PC and the strip.

---

## 5. Pattern Script Approach (Code-Based Patterns)

The next phase is to **let Claude write pattern-generating code** instead of being limited to predefined pattern primitives.

### 5.1 High-Level Concept

Instead of:
* Claude → `define_clip(clip_json)`
* Pattern engine → interprets JSON → generates frames

We do:
* Claude → **writes a small pattern script** (Python code)
* MCP server → runs the script → generates frames → sends via FRAME protocol

This moves from **data description** (JSON) to **code description** (Python scripts).

### 5.2 Pattern Script API Contract

Each pattern script is a Python file that defines a required function:

```python
def generate_frames(config):
    """
    Yields successive frames for the LED strip.

    Args:
        config: dict with keys:
            - led_count: int (number of LEDs, e.g., 60)
            - duration_ms: int (total pattern duration)
            - fps: int (frames per second)
            - ... any other pattern-specific params

    Yields:
        List of [r, g, b] values, one per LED
        Each frame is a list of led_count RGB triplets
    """
    # Pattern logic here
    # yield [[r, g, b], [r, g, b], ...] for each frame
```

Example pattern (blue rain):
```python
import random

def generate_frames(config):
    led_count = config['led_count']
    fps = config['fps']
    duration_ms = config['duration_ms']

    drops = []  # List of (position, brightness) tuples
    total_frames = int((duration_ms / 1000.0) * fps)

    for frame_num in range(total_frames):
        # Advance existing drops
        drops = [(pos + 1, bright * 0.9) for pos, bright in drops if pos < led_count]

        # Spawn new drops randomly
        if random.random() < 0.3:
            drops.append((0, 1.0))

        # Build frame
        pixels = [[0, 0, 0] for _ in range(led_count)]
        for pos, bright in drops:
            if 0 <= pos < led_count:
                pixels[int(pos)] = [0, int(100 * bright), int(255 * bright)]

        yield pixels
```

### 5.3 MCP Tools for Pattern Scripts

**Tool: `install_pattern`**
* Args: `name` (string), `source_code` (string), optional `description`
* Saves script to `patterns/{name}.py`
* Returns success/failure

**Tool: `run_pattern`**
* Args: `name` (string), `config` (dict), optional `loop` (bool)
* Loads script from `patterns/{name}.py`
* Runs in subprocess with timeout/resource limits
* For each frame from `generate_frames(config)`:
  * Calls existing `set_frame(pixels)` at appropriate FPS
* Returns when pattern completes or is stopped

**Tool: `list_patterns`**
* Returns list of installed pattern names and descriptions

**Tool: `delete_pattern`**
* Args: `name` (string)
* Removes `patterns/{name}.py`

### 5.4 Roles of Each Layer

**Claude:**
* Receives natural language request ("make blue rain falling down")
* Writes Python code implementing the pattern logic
* Calls `install_pattern(name="blue_rain", source_code="...")`
* Later calls `run_pattern(name="blue_rain", config={...})`

**MCP Server:**
* Stores pattern scripts in `patterns/` directory
* Runs scripts in controlled subprocess with:
  * Timeout protection (max duration)
  * Resource limits (restricted imports, no network/disk)
  * Frame count limits
* Bridges script output → `set_frame()` → serial → Arduino
* Manages timing (FPS) and looping

**Arduino:**
* Stays completely agnostic to patterns
* Only understands `FRAME N` + RGB lines
* Generic display engine

### 5.5 Why This Approach

**Advantages:**
* **Unlimited flexibility**: Claude can invent totally new pattern types (rain, plasma, spirals, text scrolling, noise, etc.) without updating the MCP server
* **Readable & debuggable**: Pattern logic is in plain Python files you can inspect and edit
* **Iterative development**: Can hand-edit scripts or ask Claude to refine them
* **No schema limitations**: Patterns define their own concepts (keyframes, physics, randomness, etc.)
* **Version control friendly**: Scripts are files that can be tracked in git

**Safeguards:**
* Run scripts in subprocess with timeout
* Limit execution time and frame count
* Restrict dangerous imports (no `os`, `subprocess`, network, etc.)
* Monitor memory/CPU usage
* Kill runaway processes

**Hybrid Approach:**
* Keep simple MCP tools like `set_solid_color()`, `set_gradient()` for convenience
* Use pattern scripts for complex/creative animations
* Claude chooses the right tool for the job

### 5.6 Example Flow

User: "Make a blue TRON-style rain effect"

Claude:
1. Writes a pattern script with rain physics (drops falling, fading trails)
2. Calls `install_pattern(name="tron_rain", source_code="...")`
3. Calls `run_pattern(name="tron_rain", config={'led_count': 60, 'fps': 30, 'duration_ms': 10000})`

MCP Server:
1. Loads `patterns/tron_rain.py`
2. Calls `generate_frames(config)` in subprocess
3. For each yielded frame:
   * Sends to Arduino via `set_frame(pixels)`
   * Waits 1/30 second (for 30 FPS)
4. Stops when generator finishes or timeout

Arduino:
* Receives FRAME commands
* Updates LED strip
* No knowledge of "rain" or "TRON"

---

## 6. Summary of Current State

### 6.1 Hardware (Complete ✅)

* Arduino + working WS2812B strip (60 LEDs on pin 6)
* External 5V supply for strip, common ground with Arduino
* I²C LCD at address 0x27 (optional, secondary priority)

### 6.2 Arduino Firmware (Complete ✅)

* **FRAME protocol** (primary):
  * Accepts `FRAME N` + N×`R G B` lines
  * Updates strip to arbitrary per-LED colors
  * Generic, pattern-agnostic display engine
* **BLINK protocol** (legacy):
  * Simple LED blinking for testing
* **SOLID/FIRE protocols** (legacy):
  * Built-in patterns on Arduino
  * Superseded by PC-side pattern generation

### 6.3 MCP Server (Complete ✅)

**Core Tools:**
* `set_frame(pixels)` - Send single frame to Arduino
* `set_solid_color(r, g, b)` - Fill strip with one color
* `turn_off()` - Turn off all LEDs
* `set_gradient(r1, g1, b1, r2, g2, b2)` - Linear gradient
* `set_chase(r, g, b, position, tail_length)` - Moving chase effect
* `play_animation(frames, fps, loop)` - Play frame sequences
* `stop_animation()` - Stop current animation
* `blink_led(times, speed_ms)` - Legacy blink command

**Features:**
* Persistent serial connection (no 2-second reset delays)
* Thread-safe serial access with locking
* Background animation playback
* Configurable via environment variables:
  * `LED_SERIAL_PORT` (default: COM3)
  * `LED_BAUD_RATE` (default: 115200)
  * `LED_MAX_LEDS` (default: 60)
* Comprehensive error handling and logging

### 6.4 Testing & Validation (Complete ✅)

* All MCP tools tested and working
* 5-frame color transition animation validated
* Serial communication stable
* Animation playback smooth at various FPS

### 6.5 Next Steps (Pattern Script System)

**Phase 1: Pattern Script Infrastructure**
1. Create `patterns/` directory structure
2. Implement `install_pattern(name, source_code, description)` tool
3. Implement `run_pattern(name, config, loop)` tool with subprocess execution
4. Add safety: timeouts, resource limits, restricted imports
5. Implement `list_patterns()` and `delete_pattern(name)` tools

**Phase 2: Example Patterns**
6. Create reference pattern scripts (rain, pulse, rainbow)
7. Document pattern API clearly for Claude
8. Test pattern execution with various configs

**Phase 3: Integration & Polish**
9. Add pattern metadata (description, author, params)
10. Improve error messages for pattern scripts
11. Add pattern validation before installation
12. Create user documentation

**Future Enhancements:**
* Pattern library/gallery
* Pattern sharing/export
* Pattern composition (layering, blending)
* Real-time parameter adjustment while pattern runs
* Pattern preview/simulation without hardware
