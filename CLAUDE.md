# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

This is an MCP (Model Context Protocol) server that enables Claude to control a WS2812B addressable LED strip connected to an Arduino via USB serial. The system uses a pattern script architecture where Claude can write Python code to generate dynamic LED animations.

## Architecture

Three-layer system:
```
Claude (via MCP) → Python MCP Server → Serial FRAME Protocol → Arduino → LED Hardware
```

**Key Insight**: Instead of predefined animations, this system lets Claude write pattern-generating Python scripts. The MCP server executes these scripts to produce frame sequences sent to the Arduino.

## Running the Server

```bash
python blink_mcp_server.py
```

The server automatically:
- Opens persistent serial connection to Arduino (COM3 at 115200 baud)
- Creates `patterns/` directory if missing
- Listens for MCP tool calls

## Configuration

Environment variables (all optional):
- `LED_SERIAL_PORT` - Serial port (default: COM3)
- `LED_BAUD_RATE` - Baud rate (default: 115200)
- `LED_MAX_LEDS` - LED count (default: 60)

## MCP Tools

### Basic Control
- `set_frame(pixels)` - Core command: sends RGB array to Arduino via FRAME protocol
- `set_solid_color(r, g, b)` - Convenience wrapper
- `turn_off()` - Sets all LEDs to black
- `set_gradient(r1, g1, b1, r2, g2, b2)` - Linear gradient
- `set_chase(r, g, b, position, tail_length)` - Moving dot with fade

### Animation
- `play_animation(frames, fps, loop)` - Plays frame sequences in background thread
- `stop_animation()` - Stops current animation

### Pattern Scripts (Code-Based Patterns)
- `install_pattern(name, source_code, description)` - Saves pattern script to `patterns/`
- `run_pattern(name, config, loop)` - Executes pattern script
- `list_patterns()` - Shows installed patterns
- `delete_pattern(name)` - Removes pattern file
- `stop_pattern()` - Stops running pattern

## Pattern Script API

All pattern scripts must define:

```python
def generate_frames(config):
    """
    Args:
        config: dict with:
            - led_count: int (required)
            - duration_ms: int (required)
            - fps: int (required)
            - custom_param: any (pattern-specific)

    Yields:
        List of [r, g, b] triplets, one per LED
    """
    led_count = config['led_count']
    duration_ms = config['duration_ms']
    fps = config['fps']

    total_frames = int((duration_ms / 1000.0) * fps)

    for frame_num in range(total_frames):
        # Generate frame
        frame = [[r, g, b] for _ in range(led_count)]
        yield frame
```

**Examples**: See `patterns/example_pulse.py` and `patterns/rainbow_cycle.py`

## Serial Protocol

### FRAME Protocol (Primary)
```
FRAME N       <- Expect N pixels
R G B         <- Pixel 0
R G B         <- Pixel 1
...           <- N total pixels
```

Arduino displays frame immediately after receiving all pixels.

### Legacy Protocols
- `BLINK <times> <speedMs>` - Simple blink test
- Arduino also supports SOLID/FIRE commands (superseded by FRAME)

## Code Architecture

### blink_mcp_server.py (567 lines)

**Serial Management** (lines 67-113):
- `_init_serial()` - Opens persistent connection with 2-second Arduino reset delay
- `_ensure_serial()` - Reconnects if needed
- `_send_serial()` / `_send_serial_lines()` - Thread-safe serial writes using `_serial_lock`

**Animation Threading** (lines 288-351):
- `play_animation()` spawns background thread
- Uses `_animation_stop_flag` for graceful shutdown
- Shares thread with pattern execution (`_animation_thread`)

**Pattern Script Execution** (lines 460-558):
- `run_pattern()` loads pattern script using `importlib.util.spec_from_file_location()`
- Executes `generate_frames(config)` in background thread
- Safety limits: 5 min max duration, 100k max frames
- Frame count tracking prevents runaway generators

**Thread Safety**:
- `_serial_lock` protects all serial writes
- `_animation_stop_flag` / `_pattern_stop_flag` for clean thread termination
- Only one animation/pattern thread runs at a time

## Pattern Script Safety

Current safeguards:
- Pattern name validation (alphanumeric + underscores/hyphens)
- Required function check (`def generate_frames`)
- Duration limit: 300,000ms (5 minutes)
- Frame count limit: 100,000 frames
- Execution in background thread (non-blocking)

**Note**: Patterns currently run in-process. Future enhancement: subprocess isolation with import restrictions.

## Hardware Details

**WS2812B LED Strip (60 LEDs)**:
- Data: Arduino pin 6
- Power: External 5V regulator (USB power causes flicker)
- Common ground: Arduino GND ↔ Regulator GND ↔ Strip GND

**I²C LCD (Optional)**: 16x2 at address 0x27, SDA=A4, SCL=A5

**Serial Connection**: USB to Arduino, auto-resets on port open (requires 2-second delay)

## Development Notes

### Adding New MCP Tools
1. Add `@mcp.tool()` decorator
2. Include docstring with Args section (used by MCP schema)
3. Wrap in try/except, return error strings (not exceptions)
4. Use `logger.info()` / `logger.error()` for debugging
5. Update docstring at top of file

### Creating Pattern Scripts
1. Define `generate_frames(config)` with proper docstring
2. Use `config.get('param', default)` for optional params
3. Yield frames (list of [r, g, b] triplets)
4. Calculate `total_frames = int((duration_ms / 1000.0) * fps)`
5. Use `colorsys` for HSV/RGB conversions (smooth color transitions)
6. Test with `install_pattern()` then `run_pattern()`

### Debugging Serial Issues
- Check Arduino is on COM3 (or set `LED_SERIAL_PORT`)
- Verify baud rate matches Arduino sketch (115200)
- Serial monitor in Arduino IDE conflicts with MCP server (close it)
- Look for "Serial connection established" in logs

## Key Design Patterns

1. **Generator-Based Streaming**: Patterns yield frames lazily, enabling infinite animations without memory issues
2. **Thread-Safe Serial**: Mutex lock prevents concurrent serial writes
3. **Background Threads**: Animations run non-blocking, MCP remains responsive
4. **Code as Data**: Python scripts define patterns instead of JSON schemas (unlimited flexibility)

## Documentation

- **prd.md**: Complete product requirements and system architecture
- **test_pattern_system.md**: Pattern system implementation notes and testing guide
- **patterns/README.md**: Pattern script API reference

## Common Issues

**Flickering LEDs**: Use external 5V power supply, not Arduino USB power

**Arduino resets on connect**: Normal behavior, 2-second delay built into `_init_serial()`

**Pattern doesn't stop**: Use `stop_pattern()` to set stop flag and terminate thread

**Module import errors**: Pattern scripts run in isolated module context, ensure all imports are at top of script
