# Testing the Pattern Script System

## Phase 1 Implementation Complete! ✅

The pattern script system is now ready to test. Here's what was implemented:

### New MCP Tools

1. **`install_pattern(name, source_code, description)`**
   - Saves pattern scripts to `patterns/` directory
   - Validates pattern name and checks for required `generate_frames` function
   - Adds metadata header with name, description, timestamp

2. **`run_pattern(name, config, loop)`**
   - Loads and executes pattern scripts
   - Runs in background thread
   - Safety limits: max duration, max frames
   - Config validation with sensible defaults

3. **`list_patterns()`**
   - Shows all installed patterns with descriptions

4. **`delete_pattern(name)`**
   - Removes pattern files

5. **`stop_pattern()`**
   - Stops currently running pattern

### Safety Features Implemented

- ✅ Pattern name validation (alphanumeric, underscores, hyphens)
- ✅ Required function checking (`generate_frames`)
- ✅ Maximum duration limit (5 minutes)
- ✅ Maximum frame count limit (100,000 frames)
- ✅ Background thread execution (non-blocking)
- ✅ Graceful stop mechanism
- ✅ Error handling and logging

### Example Pattern Included

`example_pulse.py` - A simple pulsing effect that demonstrates:
- Reading config parameters
- Using math for smooth animations
- Yielding frames
- Custom parameters (color, cycles)

## How to Test

### 1. Test listing patterns (should show example_pulse)

```
list_patterns()
```

Expected output:
```
Installed patterns:
- example_pulse: Simple pulsing effect that smoothly fades a color in and out
```

### 2. Test running the example pattern

```
run_pattern(
    name="example_pulse",
    config={
        "led_count": 60,
        "duration_ms": 5000,
        "fps": 30,
        "color": [0, 100, 255],
        "cycles": 2
    },
    loop=False
)
```

This should create a smooth blue pulsing effect for 5 seconds.

### 3. Test Claude installing a new pattern

Ask Claude to create a pattern. For example:

**User**: "Create a rainbow pattern that cycles through colors"

**Claude should**:
1. Write Python code with `generate_frames(config)`
2. Call `install_pattern(name="rainbow", source_code="...", description="...")`
3. Test it with `run_pattern(name="rainbow", config={...})`

### 4. Test pattern management

```
# List patterns
list_patterns()

# Delete a pattern
delete_pattern(name="rainbow")

# Confirm deletion
list_patterns()
```

## Pattern API Reference for Claude

When creating patterns, use this template:

```python
def generate_frames(config):
    """
    Pattern description.

    Config params:
        - led_count: int (required)
        - duration_ms: int (required)
        - fps: int (required)
        - custom_param: type (optional, describe default)
    """
    # Extract config values
    led_count = config['led_count']
    duration_ms = config['duration_ms']
    fps = config['fps']
    custom_param = config.get('custom_param', default_value)

    # Calculate total frames
    total_frames = int((duration_ms / 1000.0) * fps)

    # Generate frames
    for frame_num in range(total_frames):
        # Your pattern logic here
        frame = [[r, g, b] for _ in range(led_count)]
        yield frame
```

## Next Steps (Phase 2)

- Create more example patterns (rain, rainbow, chase, sparkle)
- Add pattern parameter documentation
- Test with more complex patterns
- Improve error messages

## Future Enhancements (Phase 3)

- Subprocess isolation for true sandboxing
- Import restrictions (no os, subprocess, network)
- Pattern validation before installation
- Pattern metadata (author, version, parameters schema)
- Real-time parameter adjustment
