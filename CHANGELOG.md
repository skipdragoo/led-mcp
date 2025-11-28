# Changelog

## 2025-01-XX - PULSE LCD Support

### Added
- **LCD text support for PULSE command** - Now follows same pattern as SOLID command
  - Arduino: Added `pulseLine1` and `pulseLine2` global variables
  - Arduino: Updated `handlePulseCommand()` to parse optional `line1|line2` text
  - MCP Server: Added `line1` and `line2` parameters to `pulse_start()` tool
  - Command format: `PULSE [r g b] [bgR bgG bgB] [tail] [speed] [line1|line2]`

### Changed
- **Connection Management** - Added auto-disconnect and graceful shutdown
  - New `LED_RECONNECT_TIMEOUT` env variable (default: 30 seconds)
  - Auto-closes COM port after idle timeout
  - Graceful shutdown on Ctrl+C or SIGTERM
  - New `disconnect_serial()` tool for manual port release

- **Baud Rate** - Updated default from 115200 to 9600 to match Arduino sketch

### Removed
- **Legacy Commands** - Removed unsupported functionality
  - Removed `blink_led()` tool (BLINK command not in Arduino sketch)
  - Removed `fire_warm()` tool (FIRE command not in Arduino sketch)
  - Removed `fire_cool()` tool (COOLFIRE command not in Arduino sketch)

### Updated
- **SOLID Command** - Added LCD text support (`line1|line2`)
- **TIMER START** - Added optional label parameter
- **POMO Command** - New pomodoro timer with dual-phase support
- **OFF Command** - Changed from `set_solid_color(0,0,0)` to direct `OFF` command

## Command Reference

### Current Commands (MCP Server → Arduino)

| Command | Format | Example |
|---------|--------|---------|
| SOLID | `SOLID <r> <g> <b> [line1\|line2]` | `SOLID 255 0 0 Status\|Ready` |
| PULSE | `PULSE [r g b] [bgR bgG bgB] [tail] [speed] [line1\|line2]` | `PULSE 255 255 255 0 0 255 10 30 Pulse\|Active` |
| TIMER START | `TIMER START <sec> <style> <rA gA bA> <rD gD bD> [label]` | `TIMER START 60 start 0 0 64 0 255 0 Work` |
| TIMER PAUSE | `TIMER PAUSE` | `TIMER PAUSE` |
| TIMER RESUME | `TIMER RESUME` | `TIMER RESUME` |
| TIMER STOP | `TIMER STOP` | `TIMER STOP` |
| POMO | `POMO <style> <activeSec> <coolSec> [rA gA bA] [rC gC bC] [rBg gBg bBg] [active\|cool]` | `POMO start 1500 300 0 0 255 255 255 0 255 255 255 Work\|Break` |
| OFF | `OFF` | `OFF` |

### MCP Tools Available

| Tool | Description |
|------|-------------|
| `set_solid_color(r, g, b, line1, line2)` | Solid color with optional LCD text |
| `pulse_start(pulse_r, pulse_g, pulse_b, bg_r, bg_g, bg_b, tail_length, speed, line1, line2)` | Pulse animation with optional LCD text |
| `timer_start(seconds, style, active_r, active_g, active_b, done_r, done_g, done_b, label)` | Countdown timer |
| `timer_pause()` | Pause running timer |
| `timer_resume()` | Resume paused timer |
| `timer_stop()` | Stop and clear timer |
| `pomo_start(active_seconds, cooldown_seconds, style, colors..., active_label, cooldown_label)` | Pomodoro timer |
| `turn_off()` | Turn off all LEDs |
| `disconnect_serial()` | Close COM port (auto-reconnects) |
