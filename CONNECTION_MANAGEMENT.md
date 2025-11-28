# Connection Management

## Problem: COM Port Locking

When the MCP server holds the COM port open, it prevents:
- Arduino IDE from uploading new sketches
- Serial Monitor from connecting
- Other tools from accessing the port

## Solutions

### 1. Auto-Disconnect (Recommended)

The server automatically closes the connection after idle timeout:

```bash
# Set timeout to 30 seconds (default)
LED_RECONNECT_TIMEOUT=30 python blink_mcp_server.py

# Set timeout to 2 minutes
LED_RECONNECT_TIMEOUT=120 python blink_mcp_server.py

# Disable auto-disconnect (keep open indefinitely)
LED_RECONNECT_TIMEOUT=0 python blink_mcp_server.py
```

**How it works:**
- Tracks last command time
- After N seconds of inactivity, closes the connection
- Automatically reconnects on next command
- Arduino resets on reconnect (2-second delay built-in)

### 2. Manual Disconnect

Use the `disconnect_serial()` tool when you need to upload Arduino code:

```python
# In Claude or MCP client:
"Please disconnect from the serial port so I can upload new code"
```

The server will close the connection and automatically reopen it on the next command.

### 3. Graceful Shutdown

Stop the server cleanly:

```bash
# Press Ctrl+C in the terminal
# Or send SIGTERM/SIGINT signal
```

The server will:
- Close the serial connection
- Clean up resources
- Exit gracefully

## Workflow for Arduino Development

**Typical workflow:**

1. **Test LEDs via MCP server**
   ```python
   # Claude sends commands
   set_solid_color(255, 0, 0, "Testing", "Red")
   ```

2. **Upload new Arduino code**
   ```python
   # Ask Claude to disconnect
   "disconnect the serial port"
   # Or wait 30 seconds for auto-disconnect
   # Upload via Arduino IDE
   ```

3. **Resume testing**
   ```python
   # Next command auto-reconnects
   timer_start(60, "start")
   ```

## Configuration Reference

| Environment Variable | Default | Description |
|---------------------|---------|-------------|
| `LED_SERIAL_PORT` | `COM4` | Serial port name |
| `LED_BAUD_RATE` | `9600` | Baud rate (must match Arduino) |
| `LED_MAX_LEDS` | `60` | Number of LEDs in strip |
| `LED_RECONNECT_TIMEOUT` | `30` | Idle timeout in seconds (0 = disabled) |

## Troubleshooting

**Port locked by MCP server:**
```bash
# Option 1: Use disconnect_serial() tool
# Option 2: Wait for auto-disconnect timeout
# Option 3: Kill and restart server
```

**Connection keeps dropping:**
```bash
# Increase or disable timeout
LED_RECONNECT_TIMEOUT=300 python blink_mcp_server.py  # 5 minutes
LED_RECONNECT_TIMEOUT=0 python blink_mcp_server.py    # Never disconnect
```

**Arduino resets on every command:**
- This is normal behavior when reconnecting
- Connection stays open between commands (no reset)
- Only resets after timeout or manual disconnect
