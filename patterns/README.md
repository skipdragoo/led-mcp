# LED Pattern Scripts

This directory contains pattern generator scripts for the LED strip.

## Pattern Script API

Each pattern script must define a `generate_frames(config)` function:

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

## Safety Restrictions

Pattern scripts run in a restricted environment:
- Limited execution time (based on duration_ms + buffer)
- Restricted imports (no os, subprocess, network access)
- Maximum frame count limit

## Example Pattern

See `example_pulse.py` for a simple reference implementation.
