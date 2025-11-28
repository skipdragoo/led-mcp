"""
MCP server for controlling LED strip via Arduino.

Exposes tools for Claude to control WS2812B LED strip:

Basic Controls:
- set_solid_color: Fill strip with one color and optionally display text on LCD
- turn_off: Turn off all LEDs
- disconnect_serial: Manually close COM port (auto-reopens on next command)

Pulse Animation:
- pulse_start: Start a pulse animation with customizable colors and speed

Timer Controls:
- timer_start: Start a visual countdown timer with customizable colors and styles
- timer_pause: Pause the running timer
- timer_resume: Resume a paused timer
- timer_stop: Stop and clear the timer

Pomodoro Timer:
- pomo_start: Start a pomodoro timer with active/cooldown phases

Connection Management:
- Auto-disconnect after idle timeout (configurable via LED_RECONNECT_TIMEOUT)
- Graceful shutdown on Ctrl+C or SIGTERM
- Manual disconnect via disconnect_serial() tool
"""

from mcp.server.fastmcp import FastMCP
import serial
import time
import os
import threading
import logging
import atexit
import signal

# Setup logging
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)

# Create the MCP server instance with a readable name
mcp = FastMCP("Blink LED Controller")

# --- Configuration from environment variables ---
SERIAL_PORT = os.getenv("LED_SERIAL_PORT", "COM4")
BAUD_RATE = int(os.getenv("LED_BAUD_RATE", "9600"))
MAX_LEDS = int(os.getenv("LED_MAX_LEDS", "60"))
# Reconnection timeout in seconds (0 = keep connection open indefinitely)
RECONNECT_TIMEOUT = int(os.getenv("LED_RECONNECT_TIMEOUT", "30"))

# --- Global serial connection ---
_serial_connection = None
_serial_lock = threading.Lock()
_last_command_time = 0
_shutdown_flag = False

def _init_serial() -> None:
    """Initialize the persistent serial connection."""
    global _serial_connection, _last_command_time

    try:
        logger.info(f"Opening serial connection to {SERIAL_PORT} at {BAUD_RATE} baud")
        _serial_connection = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=2)
        # Give Arduino time to reset after opening the port
        time.sleep(2.0)
        _last_command_time = time.time()
        logger.info("Serial connection established")
    except Exception as e:
        logger.error(f"Failed to open serial port: {e}")
        _serial_connection = None
        raise

def _close_serial() -> None:
    """Close the serial connection gracefully."""
    global _serial_connection

    with _serial_lock:
        if _serial_connection is not None and _serial_connection.is_open:
            try:
                logger.info("Closing serial connection")
                _serial_connection.close()
                _serial_connection = None
                logger.info("Serial connection closed")
            except Exception as e:
                logger.error(f"Error closing serial connection: {e}")

def _ensure_serial() -> serial.Serial:
    """Ensure serial connection is open, reconnect if needed."""
    global _serial_connection, _last_command_time

    # Auto-disconnect after timeout if configured
    if RECONNECT_TIMEOUT > 0 and _serial_connection is not None:
        idle_time = time.time() - _last_command_time
        if idle_time > RECONNECT_TIMEOUT:
            logger.info(f"Auto-closing idle connection after {int(idle_time)}s")
            _close_serial()

    if _serial_connection is None or not _serial_connection.is_open:
        _init_serial()

    if _serial_connection is None:
        raise RuntimeError("Serial connection not available")

    return _serial_connection

def _send_serial(line: str) -> None:
    """Send a single line to the Arduino over serial."""
    global _last_command_time

    with _serial_lock:
        try:
            ser = _ensure_serial()
            ser.write((line + "\n").encode("ascii"))
            _last_command_time = time.time()
        except Exception as e:
            logger.error(f"Serial send error: {e}")
            raise RuntimeError(f"Failed to send command to Arduino: {e}")

def _cleanup() -> None:
    """Cleanup function called on shutdown."""
    global _shutdown_flag
    _shutdown_flag = True
    logger.info("Shutting down LED MCP server...")
    _close_serial()
    logger.info("Shutdown complete")


@mcp.tool()
def set_solid_color(r: int, g: int, b: int, line1: str = "", line2: str = "") -> str:
    """
    Fill the entire LED strip with a solid color and optionally display text on LCD.

    Args:
        r: Red value (0-255)
        g: Green value (0-255)
        b: Blue value (0-255)
        line1: Optional text for LCD line 1 (max 16 chars)
        line2: Optional text for LCD line 2 (max 16 chars)
    """
    try:
        # Clamp values
        r = max(0, min(255, int(r)))
        g = max(0, min(255, int(g)))
        b = max(0, min(255, int(b)))

        # Build command: SOLID <r> <g> <b> [line1|line2]
        cmd = f"SOLID {r} {g} {b}"

        # Add LCD text if provided
        if line1 or line2:
            # Truncate to 16 chars
            line1 = line1[:16] if line1 else ""
            line2 = line2[:16] if line2 else ""
            if line1 or line2:
                cmd += f" {line1}|{line2}"

        _send_serial(cmd)
        logger.info(f"Sent to Arduino: {cmd}")

        result = f"Set solid color: RGB({r}, {g}, {b})"
        if line1 or line2:
            result += f", LCD: '{line1}' / '{line2}'"
        return result
    except Exception as e:
        return f"Error: {e}"


@mcp.tool()
def turn_off() -> str:
    """
    Turn off all LEDs and clear display.
    """
    try:
        cmd = "OFF"
        _send_serial(cmd)
        logger.info(f"Sent to Arduino: {cmd}")
        return "LEDs turned off"
    except Exception as e:
        return f"Error: {e}"


# --- Pulse Animation ---

@mcp.tool()
def pulse_start(pulse_r: int = 255, pulse_g: int = 255, pulse_b: int = 255,
                bg_r: int = 0, bg_g: int = 0, bg_b: int = 255,
                tail_length: int = 10, speed: int = 30,
                line1: str = "", line2: str = "") -> str:
    """
    Start a pulse animation - a moving dot with fading tail that bounces back and forth.

    Args:
        pulse_r, pulse_g, pulse_b: RGB color for the pulse dot (default: white)
        bg_r, bg_g, bg_b: RGB color for the background (default: blue)
        tail_length: Length of the fading tail (1-60, default: 10)
        speed: Speed of movement in milliseconds (10-1000, default: 30)
        line1: Optional text for LCD line 1 (max 16 chars)
        line2: Optional text for LCD line 2 (max 16 chars)
    """
    try:
        # Clamp values
        pulse_r = max(0, min(255, int(pulse_r)))
        pulse_g = max(0, min(255, int(pulse_g)))
        pulse_b = max(0, min(255, int(pulse_b)))
        bg_r = max(0, min(255, int(bg_r)))
        bg_g = max(0, min(255, int(bg_g)))
        bg_b = max(0, min(255, int(bg_b)))
        tail_length = max(1, min(MAX_LEDS, int(tail_length)))
        speed = max(10, min(1000, int(speed)))

        # Build command: PULSE [pulseR pulseG pulseB] [bgR bgG bgB] [tailLength] [speed] [line1|line2]
        cmd = f"PULSE {pulse_r} {pulse_g} {pulse_b} {bg_r} {bg_g} {bg_b} {tail_length} {speed}"

        # Add LCD text if provided
        if line1 or line2:
            # Truncate to 16 chars
            line1 = line1[:16] if line1 else ""
            line2 = line2[:16] if line2 else ""
            if line1 or line2:
                cmd += f" {line1}|{line2}"

        _send_serial(cmd)
        logger.info(f"Sent to Arduino: {cmd}")

        result = f"Pulse started: pulse=RGB({pulse_r},{pulse_g},{pulse_b}), bg=RGB({bg_r},{bg_g},{bg_b}), tail={tail_length}, speed={speed}ms"
        if line1 or line2:
            result += f", LCD: '{line1}' / '{line2}'"
        return result
    except Exception as e:
        return f"Error: {e}"


# --- Timer Control Tools ---

@mcp.tool()
def timer_start(seconds: int, style: str = "start",
                active_r: int = 0, active_g: int = 0, active_b: int = 64,
                done_r: int = 0, done_g: int = 255, done_b: int = 0,
                label: str = "") -> str:
    """
    Start a visual countdown timer on the LED strip.

    Args:
        seconds: Duration in seconds (must be > 0)
        style: Visual style - "start" (left to right), "end" (right to left),
               "edges" (both edges inward), "center" (center outward)
        active_r, active_g, active_b: RGB color for remaining time (default: dim blue)
        done_r, done_g, done_b: RGB color for elapsed time (default: green)
        label: Optional text to display on LCD (max 16 chars)
    """
    try:
        if seconds <= 0:
            return "Error: seconds must be greater than 0"

        # Validate style
        valid_styles = ["start", "end", "edges", "center"]
        style_lower = style.lower()
        if style_lower not in valid_styles:
            return f"Error: style must be one of {valid_styles}"

        # Clamp color values
        active_r = max(0, min(255, int(active_r)))
        active_g = max(0, min(255, int(active_g)))
        active_b = max(0, min(255, int(active_b)))
        done_r = max(0, min(255, int(done_r)))
        done_g = max(0, min(255, int(done_g)))
        done_b = max(0, min(255, int(done_b)))

        # Build command: TIMER START <seconds> <style> <rA> <gA> <bA> <rD> <gD> <bD> [label]
        cmd = f"TIMER START {seconds} {style_lower} {active_r} {active_g} {active_b} {done_r} {done_g} {done_b}"
        if label:
            label = label[:16]  # Truncate to 16 chars
            cmd += f" {label}"

        _send_serial(cmd)
        logger.info(f"Sent to Arduino: {cmd}")
        result = f"Timer started: {seconds}s, style={style_lower}, active=RGB({active_r},{active_g},{active_b}), done=RGB({done_r},{done_g},{done_b})"
        if label:
            result += f", label='{label}'"
        return result
    except Exception as e:
        return f"Error: {e}"


@mcp.tool()
def timer_pause() -> str:
    """
    Pause the currently running timer.

    The timer will maintain its current progress and can be resumed with timer_resume().
    """
    try:
        cmd = "TIMER PAUSE"
        _send_serial(cmd)
        logger.info(f"Sent to Arduino: {cmd}")
        return "Timer paused"
    except Exception as e:
        return f"Error: {e}"


@mcp.tool()
def timer_resume() -> str:
    """
    Resume a paused timer.

    The timer will continue from where it was paused.
    """
    try:
        cmd = "TIMER RESUME"
        _send_serial(cmd)
        logger.info(f"Sent to Arduino: {cmd}")
        return "Timer resumed"
    except Exception as e:
        return f"Error: {e}"


@mcp.tool()
def timer_stop() -> str:
    """
    Stop the timer and clear all LEDs.

    This resets the timer state completely.
    """
    try:
        cmd = "TIMER STOP"
        _send_serial(cmd)
        logger.info(f"Sent to Arduino: {cmd}")
        return "Timer stopped and LEDs cleared"
    except Exception as e:
        return f"Error: {e}"


# --- Pomodoro Timer ---

@mcp.tool()
def pomo_start(active_seconds: int, cooldown_seconds: int, style: str = "start",
               active_r: int = 0, active_g: int = 0, active_b: int = 255,
               cooldown_r: int = 255, cooldown_g: int = 255, cooldown_b: int = 0,
               bg_r: int = 255, bg_g: int = 255, bg_b: int = 255,
               active_label: str = "", cooldown_label: str = "") -> str:
    """
    Start a pomodoro timer with active and cooldown phases.

    Args:
        active_seconds: Duration of active/work phase in seconds (must be > 0)
        cooldown_seconds: Duration of cooldown/break phase in seconds (must be > 0)
        style: Visual style - "start" (left to right), "end" (right to left),
               "edges" (both edges inward), "center" (center outward)
        active_r, active_g, active_b: RGB color for active phase (default: blue)
        cooldown_r, cooldown_g, cooldown_b: RGB color for cooldown phase (default: yellow)
        bg_r, bg_g, bg_b: RGB color for background/remaining time (default: white)
        active_label: Optional text to display during active phase (max 16 chars)
        cooldown_label: Optional text to display during cooldown phase (max 16 chars)
    """
    try:
        if active_seconds <= 0 or cooldown_seconds <= 0:
            return "Error: both active_seconds and cooldown_seconds must be greater than 0"

        # Validate style
        valid_styles = ["start", "end", "edges", "center"]
        style_lower = style.lower()
        if style_lower not in valid_styles:
            return f"Error: style must be one of {valid_styles}"

        # Clamp color values
        active_r = max(0, min(255, int(active_r)))
        active_g = max(0, min(255, int(active_g)))
        active_b = max(0, min(255, int(active_b)))
        cooldown_r = max(0, min(255, int(cooldown_r)))
        cooldown_g = max(0, min(255, int(cooldown_g)))
        cooldown_b = max(0, min(255, int(cooldown_b)))
        bg_r = max(0, min(255, int(bg_r)))
        bg_g = max(0, min(255, int(bg_g)))
        bg_b = max(0, min(255, int(bg_b)))

        # Build command: POMO <style> <activeSec> <cooldownSec> [rA gA bA] [rC gC bC] [rBg gBg bBg] [activeLabel|coolLabel]
        cmd = f"POMO {style_lower} {active_seconds} {cooldown_seconds} {active_r} {active_g} {active_b} {cooldown_r} {cooldown_g} {cooldown_b} {bg_r} {bg_g} {bg_b}"

        # Add labels if provided
        if active_label or cooldown_label:
            active_label = active_label[:16] if active_label else ""
            cooldown_label = cooldown_label[:16] if cooldown_label else ""
            cmd += f" {active_label}|{cooldown_label}"

        _send_serial(cmd)
        logger.info(f"Sent to Arduino: {cmd}")
        result = f"Pomodoro started: active={active_seconds}s, cooldown={cooldown_seconds}s, style={style_lower}"
        if active_label or cooldown_label:
            result += f", labels='{active_label}'/'{cooldown_label}'"
        return result
    except Exception as e:
        return f"Error: {e}"


@mcp.tool()
def disconnect_serial() -> str:
    """
    Manually close the serial connection to free the COM port.

    Useful when you need to upload new Arduino sketches or use the Serial Monitor.
    The connection will automatically reopen on the next command.
    """
    try:
        _close_serial()
        return "Serial connection closed. Will reconnect automatically on next command."
    except Exception as e:
        return f"Error: {e}"


def main():
    """Entry point for the MCP server."""
    # Register cleanup handlers
    atexit.register(_cleanup)
    signal.signal(signal.SIGINT, lambda sig, frame: _cleanup())
    signal.signal(signal.SIGTERM, lambda sig, frame: _cleanup())

    logger.info("LED MCP Server starting...")
    logger.info(f"Serial port: {SERIAL_PORT} @ {BAUD_RATE} baud")
    logger.info(f"Auto-disconnect timeout: {RECONNECT_TIMEOUT}s (0 = disabled)")
    logger.info("Press Ctrl+C to shutdown gracefully")

    try:
        mcp.run()  # Transport will be chosen by the MCP client (Claude, mcp dev, etc.)
    except KeyboardInterrupt:
        logger.info("Keyboard interrupt received")
    finally:
        _cleanup()


if __name__ == "__main__":
    main()
