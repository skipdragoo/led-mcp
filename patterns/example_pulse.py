"""
Pattern: example_pulse
Description: Simple pulsing effect that smoothly fades a color in and out
Created: 2025-01-19
"""

import math


def generate_frames(config):
    """
    Simple pulse pattern that fades a color in and out.

    Config params:
        - led_count: Number of LEDs
        - duration_ms: Total duration
        - fps: Frames per second
        - color: [r, g, b] color to pulse (default: blue)
        - cycles: Number of pulse cycles (default: 3)
    """
    led_count = config['led_count']
    duration_ms = config['duration_ms']
    fps = config['fps']
    color = config.get('color', [0, 100, 255])  # Default blue
    cycles = config.get('cycles', 3)

    total_frames = int((duration_ms / 1000.0) * fps)

    for frame_num in range(total_frames):
        # Calculate brightness using sine wave
        progress = frame_num / total_frames
        brightness = (math.sin(progress * cycles * 2 * math.pi) + 1) / 2

        # Apply brightness to color
        r = int(color[0] * brightness)
        g = int(color[1] * brightness)
        b = int(color[2] * brightness)

        # Create frame with all LEDs the same color
        frame = [[r, g, b] for _ in range(led_count)]

        yield frame
