"""
Pattern: rainbow_cycle
Description: Smooth rainbow colors cycling across the LED strip
Created: 2025-01-19
"""

import colorsys


def generate_frames(config):
    """
    Rainbow cycle pattern that smoothly transitions through all hues.

    Config params:
        - led_count: Number of LEDs
        - duration_ms: Total duration
        - fps: Frames per second
        - speed: How fast the rainbow moves (default: 1.0)
        - brightness: Overall brightness 0.0-1.0 (default: 1.0)
        - spread: How many full rainbows across the strip (default: 1.0)
    """
    led_count = config['led_count']
    duration_ms = config['duration_ms']
    fps = config['fps']
    speed = config.get('speed', 1.0)
    brightness = config.get('brightness', 1.0)
    spread = config.get('spread', 1.0)

    total_frames = int((duration_ms / 1000.0) * fps)

    for frame_num in range(total_frames):
        frame = []

        # Time-based offset for animation
        time_offset = (frame_num / total_frames) * speed

        for i in range(led_count):
            # Calculate hue based on position and time
            # Hue ranges from 0.0 to 1.0 (full color wheel)
            hue = ((i / led_count) * spread + time_offset) % 1.0

            # Convert HSV to RGB
            # Saturation = 1.0 (full color)
            # Value = brightness (0.0 to 1.0)
            r, g, b = colorsys.hsv_to_rgb(hue, 1.0, brightness)

            # Convert to 0-255 range
            r = int(r * 255)
            g = int(g * 255)
            b = int(b * 255)

            frame.append([r, g, b])

        yield frame
