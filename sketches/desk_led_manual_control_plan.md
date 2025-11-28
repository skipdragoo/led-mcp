# Desk LED Manual Control Feature - Planning Document

## Overview

Add physical button and rotary potentiometer controls to the desk LED system, allowing standalone operation without serial commands. The system will support navigation through display modes (Solid, Pulse, Timer, Pomo) and configuration of mode-specific settings.

## Hardware Requirements

- **2 Push Buttons**: Start/Pause button and Stop button
- **1 Rotary Potentiometer**: For scrolling through menu options and adjusting values
- **Debouncing**: Software debouncing for button presses (20-50ms delay)
- **Pin Assignments** (to be determined in test sketch):
  - Button 1 (Start/Pause): Digital input with pullup
  - Button 2 (Stop): Digital input with pullup
  - Potentiometer: Analog input (A0-A7)
  - Optional: Detect simultaneous press for menu mode

## Operating Modes

### 1. Normal Operation Mode
Default mode where buttons control the active display mode.

### 2. Menu Setup Mode
Accessed by pressing Start + Stop simultaneously. Allows user to select display mode and configure mode-specific settings.

## State Diagram

```
┌─────────────────────────────────────────────────────────────────┐
│                        SYSTEM STATES                             │
├─────────────────────────────────────────────────────────────────┤
│                                                                   │
│  ┌─────────────────┐                                            │
│  │  NORMAL MODE    │←─────────────────────┐                     │
│  └────────┬────────┘                       │                     │
│           │                                 │                     │
│           │ Start+Stop pressed             │ Exit menu           │
│           │ simultaneously                  │ (after final       │
│           ↓                                 │  setting)          │
│  ┌─────────────────┐                       │                     │
│  │   MENU MODE     │───────────────────────┘                     │
│  │  (Setup Mode)   │                                             │
│  └─────────────────┘                                             │
│                                                                   │
└─────────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────────┐
│                   NORMAL MODE - DISPLAY STATES                   │
├─────────────────────────────────────────────────────────────────┤
│                                                                   │
│  ┌──────────┐     ┌──────────┐     ┌──────────┐     ┌─────────┐│
│  │  SOLID   │     │  PULSE   │     │  TIMER   │     │  POMO   ││
│  │  IDLE    │     │  RUNNING │     │  RUNNING │     │ RUNNING ││
│  └────┬─────┘     └────┬─────┘     └────┬─────┘     └────┬────┘│
│       │                │                 │                 │     │
│       │                │                 │                 │     │
│  Stop:│           Stop:│           Start:│           Start:│     │
│  OFF  │           OFF  │           PAUSE │           PAUSE │     │
│       │                │                 │                 │     │
│       │           Start:│          Resume:│          Resume:│     │
│       │           PAUSE │          RUNNING│          RUNNING│     │
│       │                ↓                 ↓                 ↓     │
│       │           ┌──────────┐     ┌──────────┐     ┌─────────┐│
│       │           │  PULSE   │     │  TIMER   │     │  POMO   ││
│       │           │  PAUSED  │     │  PAUSED  │     │ PAUSED  ││
│       │           └────┬─────┘     └────┬─────┘     └────┬────┘│
│       │                │                 │                 │     │
│       │           Start:│           Start:│           Start:│     │
│       │           RESUME│           RESUME│           RESUME│     │
│       │                │                 │                 │     │
│       │           Stop: │           Stop: │           Stop: │     │
│       └───────────►OFF  │           OFF   │           OFF   │     │
│                   ◄─────┘           ◄─────┘           ◄─────┘     │
│                                                                   │
└─────────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────────┐
│                    MENU MODE - NAVIGATION FLOW                   │
├─────────────────────────────────────────────────────────────────┤
│                                                                   │
│  Enter Menu Mode (Start+Stop pressed)                            │
│         ↓                                                         │
│  ┌─────────────────┐                                            │
│  │  SELECT MODE    │  ← Rotary: scroll options                  │
│  │  Options:       │  ← Stop: confirm selection                 │
│  │  - Solid        │                                             │
│  │  - Pulse        │                                             │
│  │  - Timer        │                                             │
│  │  - Pomo         │                                             │
│  └────────┬────────┘                                            │
│           │ Stop pressed (confirm)                               │
│           ↓                                                       │
│  ┌─────────────────┐                                            │
│  │ MODE-SPECIFIC   │  ← Rotary: adjust value                    │
│  │    SETTINGS     │  ← Stop: confirm and advance               │
│  │   (see below)   │  ← Start: skip setting (use default)       │
│  └────────┬────────┘                                            │
│           │ All settings configured                              │
│           ↓                                                       │
│  ┌─────────────────┐                                            │
│  │  EXIT MENU      │                                             │
│  │  Apply config   │                                             │
│  │  Return to      │                                             │
│  │  Normal Mode    │                                             │
│  └─────────────────┘                                            │
│                                                                   │
└─────────────────────────────────────────────────────────────────┘
```

## Button Behavior by Mode

### Normal Operation Mode

| Display Mode | Start/Pause Button | Stop Button | Start+Stop (Simultaneous) |
|--------------|-------------------|-------------|---------------------------|
| **Solid**    | No action         | Turn OFF    | Enter Menu Mode           |
| **Pulse**    | PAUSE (freeze in place)<br>RESUME (continue) | Turn OFF | Enter Menu Mode |
| **Timer**    | START → PAUSE → RESUME | Turn OFF (reset to idle) | Enter Menu Mode |
| **Pomo**     | START → PAUSE → RESUME | Turn OFF (reset to idle) | Enter Menu Mode |
| **OFF/Idle** | No action         | No action   | Enter Menu Mode           |

### Menu Setup Mode

| Button | Function |
|--------|----------|
| **Rotary** | Scroll through available options for current setting |
| **Stop** | Confirm current selection and advance to next setting |
| **Start** | Skip current setting (use previous/default value) |
| **Start+Stop** | Cancel menu and return to Normal Mode (no changes) |

## Menu Configuration Flow

### 1. Mode Selection
**Setting**: Display Mode
**Options**: Solid, Pulse, Timer, Pomo
**Rotary**: Scroll through modes
**Stop**: Select mode and proceed to mode-specific settings

---

### 2. Solid Mode Settings

#### Setting 2a: Color Preset
**Options**:
- Red
- Green
- Blue
- Cyan
- Magenta
- Yellow
- White
- Custom (proceeds to RGB settings)

**Rotary**: Scroll through presets
**Stop**: Confirm selection
- If preset selected: Apply and exit menu
- If Custom selected: Proceed to RGB settings

#### Setting 2b: Custom Red (if Custom selected)
**Range**: 0-255
**Rotary**: Adjust red value
**Stop**: Confirm and proceed to green

#### Setting 2c: Custom Green (if Custom selected)
**Range**: 0-255
**Rotary**: Adjust green value
**Stop**: Confirm and proceed to blue

#### Setting 2d: Custom Blue (if Custom selected)
**Range**: 0-255
**Rotary**: Adjust blue value
**Stop**: Confirm, apply, and exit menu

---

### 3. Pulse Mode Settings

#### Setting 3a: Pulse Color
**Options**: Red, Green, Blue, Cyan, Magenta, Yellow, White, Custom
**Rotary**: Scroll through presets
**Stop**: Confirm (if Custom, proceed to RGB; else continue)

#### Setting 3b: Background Color
**Options**: Red, Green, Blue, Cyan, Magenta, Yellow, White, Off (Black), Custom
**Rotary**: Scroll through presets
**Stop**: Confirm (if Custom, proceed to RGB; else continue)

#### Setting 3c: Tail Length
**Range**: 1-30 (reasonable subset of 1-60)
**Rotary**: Adjust value (map pot to range)
**Stop**: Confirm and continue

#### Setting 3d: Speed
**Options**: Very Slow (100ms), Slow (50ms), Medium (30ms), Fast (15ms), Very Fast (10ms)
**Rotary**: Scroll through presets
**Stop**: Confirm, apply, and exit menu

---

### 4. Timer Mode Settings

#### Setting 4a: Duration
**Starting Value**: Current default (5 minutes initially)
**Rotary**: Adjust minutes up/down from starting value
**Range**: 1-120 minutes
**Display**: Show minutes as user adjusts
**Stop**: Confirm and continue

#### Setting 4b: Style
**Options**: Start, End, Edges, Center
**Rotary**: Scroll through styles
**Stop**: Confirm and continue

#### Setting 4c: Active Color
**Options**: Red, Green, Blue, Cyan, Magenta, Yellow, White, Custom
**Stop**: Confirm and continue

#### Setting 4d: Done Color
**Options**: Red, Green, Blue, Cyan, Magenta, Yellow, White, Custom
**Stop**: Confirm, apply, and exit menu

---

### 5. Pomo Mode Settings

#### Setting 5a: Active Duration
**Starting Value**: Current default (25 minutes initially)
**Rotary**: Adjust minutes up/down from starting value
**Range**: 1-120 minutes
**Display**: Show minutes as user adjusts
**Stop**: Confirm and continue

#### Setting 5b: Cooldown Duration
**Starting Value**: Current default (5 minutes initially)
**Rotary**: Adjust minutes up/down from starting value
**Range**: 1-120 minutes
**Display**: Show minutes as user adjusts
**Stop**: Confirm and continue

#### Setting 5c: Style
**Options**: Start, End, Edges, Center
**Stop**: Confirm and continue

#### Setting 5d: Active Color
**Options**: Red, Green, Blue, Cyan, Magenta, Yellow, White, Custom
**Stop**: Confirm and continue

#### Setting 5e: Cooldown Color
**Options**: Red, Green, Blue, Cyan, Magenta, Yellow, White, Custom
**Stop**: Confirm and continue

#### Setting 5f: Background Color
**Options**: Red, Green, Blue, Cyan, Magenta, Yellow, White, Custom
**Stop**: Confirm, apply, and exit menu

## Color Presets

```cpp
// Predefined color constants
#define COLOR_RED       CRGB(255, 0, 0)
#define COLOR_GREEN     CRGB(0, 255, 0)
#define COLOR_BLUE      CRGB(0, 0, 255)
#define COLOR_CYAN      CRGB(0, 255, 255)
#define COLOR_MAGENTA   CRGB(255, 0, 255)
#define COLOR_YELLOW    CRGB(255, 255, 0)
#define COLOR_WHITE     CRGB(255, 255, 255)
#define COLOR_OFF       CRGB(0, 0, 0)
```

## Phased Implementation Approach

### Phase 1: Hardware Test Sketch (`manual_control_test.ino`)
**Goal**: Validate hardware components work independently

Create minimal test sketch with:
- **Subphase 1a**: Test individual button reads with debouncing
  - Read Start button, display state on LCD
  - Read Stop button, display state on LCD
  - Verify debouncing eliminates bounce noise

- **Subphase 1b**: Test simultaneous button press detection
  - Detect when both buttons pressed within 200ms window
  - Display "BOTH PRESSED" on LCD
  - Ensure timing window feels natural

- **Subphase 1c**: Test rotary potentiometer
  - Read analog value (0-1023)
  - Display raw value on LCD
  - Test mapping to discrete options (e.g., 8 options)
  - Implement hysteresis to prevent jitter between values

- **Subphase 1d**: Test LED preview
  - Use rotary to select colors from preset list
  - Display color on LED strip as preview
  - Verify FastLED updates don't interfere with button reads

**Deliverable**: Working hardware test sketch proving all components functional

---

### Phase 2: Config Structure & Refactor (`desk_led.ino`)
**Goal**: Establish structured config foundation before building menu system

Refactor existing desk_led.ino to use structured configuration:
- **Subphase 2a**: Define config structures
  - Create `DeskLedConfig` struct containing all mode-specific parameters
  - Define unified `AnimationState` enum (replacing separate `pulseActive`, `timerState`, `pomoPhase`)
  - Define mode-specific sub-structs (SolidConfig, PulseConfig, TimerConfig, PomoConfig)
  - Include LCD label strings in config structure

- **Subphase 2b**: Refactor global variables
  - Replace scattered global variables with config struct instances
  - Create `config` (active configuration) and `tempConfig` (for menu editing later)
  - Migrate all hardcoded values into config structure

- **Subphase 2c**: Update serial command handlers
  - Modify `handleSolidCommand()` to populate config struct
  - Modify `handlePulseCommand()` to populate config struct
  - Modify `handleTimerCommand()` to populate config struct
  - Modify `handlePomoCommand()` to populate config struct
  - Ensure commands activate modes using config data

- **Subphase 2d**: Add factory defaults
  - Create `initializeDefaultConfig()` function
  - Set sensible default values for all modes
  - Call on startup to initialize config

- **Subphase 2e**: Verify and test
  - Test all existing serial commands still work
  - Verify no behavioral changes from refactor
  - Confirm unified state management works correctly

**Deliverable**: Refactored desk_led.ino using config structure with all serial commands functional

**Rationale**: Establishing config structure first allows menu system (Phase 3+) to be built as a "config editor" rather than "global variable setter," reducing total work and preventing dual refactoring.

---

### Phase 3: Menu Navigation Skeleton (`manual_control_test.ino` expansion)
**Goal**: Build menu state machine with config integration

Implement basic menu flow:
- **Subphase 3a**: Mode selection menu
  - Enter menu via Start+Stop
  - Rotary scrolls through 4 modes (Solid/Pulse/Timer/Pomo)
  - Stop button confirms, displays "MODE SELECTED: X"
  - Start+Stop cancels back to idle

- **Subphase 3b**: Single-mode settings flow
  - Implement Solid mode settings only (simpler, fewer steps)
  - Step through: Color preset → Custom RGB (if needed)
  - Test Stop to advance, Start to skip
  - Display current setting/value on LCD

- **Subphase 3c**: Setting navigation logic
  - Track current menu step with enum
  - Implement advance/skip/cancel logic
  - Test edge cases (skip all settings, cancel mid-flow)

**Deliverable**: Working menu that navigates through Solid mode configuration

---

### Phase 4: Full Menu Implementation (`manual_control_test.ino`)
**Goal**: Complete all mode configuration flows

Expand menu to all modes:
- **Subphase 4a**: Pulse mode settings (4 settings)
- **Subphase 4b**: Timer mode settings (4-5 settings)
- **Subphase 4c**: Pomo mode settings (6-7 settings)
- **Subphase 4d**: Custom minute input (rotary adjustment from default)
- **Subphase 4e**: Custom RGB input (3-step Red/Green/Blue entry)

Test each mode's complete configuration flow independently.

**Deliverable**: Complete menu system for all modes

---

### Phase 5: Menu-Config Binding (`manual_control_test.ino`)
**Goal**: Connect menu system to DeskLedConfig structure

Integrate menu with config (config structure already exists from Phase 2):
- Copy DeskLedConfig struct definition from desk_led.ino
- Menu modifies `tempConfig` during navigation
- On menu exit, commit `tempConfig` to active `config`
- Add live LED preview during menu (show selected color/animation)
- Implement config activation after menu completion

**Deliverable**: Menu system that edits and applies config structure

---

### Phase 6: Mode Activation & Animation (`manual_control_test.ino`)
**Goal**: Make modes actually work after menu exit

Implement activation functions:
- `activateSolidMode()` - Set LEDs to solid color from config
- `activatePulseMode()` - Start pulse animation using config parameters
- `activateTimerMode()` - Start timer countdown with config settings
- `activatePomoMode()` - Start pomo cycle with config durations/colors
- Add animation update logic to main loop
- Use unified `AnimationState` for all modes

**Deliverable**: Modes run after menu configuration

---

### Phase 7: Button Control in Normal Mode (`manual_control_test.ino`)
**Goal**: Add Start/Pause/Stop functionality during playback

Implement button behavior:
- Start/Pause button: pause/resume animations
- Stop button: stop and return to idle
- Handle state transitions (RUNNING → PAUSED → RUNNING, etc.)

**Deliverable**: Full button control during mode operation

---

### Phase 8: Integration into desk_led.ino
**Goal**: Merge manual control into full sketch

Integration tasks:
- Copy working menu code from manual_control_test.ino
- Integrate button handling with existing serial command infrastructure
- Ensure serial commands and manual controls coexist
- Test serial command → button control and vice versa
- Update LCD displays for all states
- Verify config structure consistency across both control methods

**Deliverable**: Full desk_led.ino with manual + serial control

---

### Phase 9: Polish & Optional Features
**Goal**: Refinements and enhancements

Optional additions:
- EEPROM persistence (save/restore config on power cycle)
- Menu timeout (return to normal mode after inactivity)
- Better LCD messaging (show more helpful prompts)
- LED animations during menu (e.g., pulse when editing colors)

**Deliverable**: Production-ready sketch

## LCD Display Examples

### Normal Mode - Solid
```
SOLID
RGB: 255 128 64
```

### Normal Mode - Timer Running
```
TIMER RUN
05:23
```

### Menu Mode - Mode Selection
```
SELECT MODE
> Pulse
```

### Menu Mode - Color Selection
```
PULSE COLOR
> Cyan
```

### Menu Mode - Custom RGB
```
CUSTOM RED
Value: 128
```

## Pin Assignment Proposal

Based on desk_led existing usage:
- **Pin 6**: LED data (already used)
- **A4, A5**: I²C for LCD (already used)
- **Pin 2**: Start/Pause button (interrupt-capable)
- **Pin 3**: Stop button (interrupt-capable)
- **A0**: Rotary potentiometer

## Debouncing Strategy

```cpp
const unsigned long DEBOUNCE_DELAY = 50; // milliseconds

// Track last state and timing
bool lastStartState = HIGH;
bool lastStopState = HIGH;
unsigned long lastStartDebounceTime = 0;
unsigned long lastStopDebounceTime = 0;

// Read debounced button state
bool startPressed = debouncedRead(PIN_START, lastStartState, lastStartDebounceTime);
bool stopPressed = debouncedRead(PIN_STOP, lastStopState, lastStopDebounceTime);

// Detect simultaneous press
bool bothPressed = startPressed && stopPressed;
```

## Rotary Mapping with Hysteresis

```cpp
// Map 0-1023 to N discrete options with hysteresis
int mapRotaryToOption(int rawValue, int numOptions, int currentOption) {
  int optionSize = 1024 / numOptions;
  int hysteresis = optionSize / 4; // 25% overlap

  int rawOption = rawValue / optionSize;

  // Apply hysteresis: only change if movement is significant
  if (abs(rawOption - currentOption) > 0) {
    int threshold = (rawOption > currentOption) ?
                    (currentOption * optionSize + optionSize + hysteresis) :
                    (currentOption * optionSize - hysteresis);

    if ((rawOption > currentOption && rawValue > threshold) ||
        (rawOption < currentOption && rawValue < threshold)) {
      return constrain(rawOption, 0, numOptions - 1);
    }
  }

  return currentOption;
}
```

## Scope Captured

### In Scope
✓ Two-button control (Start/Pause and Stop)
✓ Rotary potentiometer for scrolling/adjusting
✓ Menu mode accessed via simultaneous button press
✓ Mode selection: Solid, Pulse, Timer, Pomo
✓ Mode-specific settings with rotary navigation
✓ Color presets + custom RGB entry
✓ Duration/timing presets + custom values
✓ LCD feedback for all menu states
✓ Software debouncing
✓ Coexistence with serial commands

### Out of Scope (Future Enhancements)
- EEPROM persistence
- Rotary encoder (using potentiometer instead)
- Additional buttons
- Multi-level undo/back navigation
- Preset save/recall slots

## Open Questions

1. **Simultaneous Press Detection**: Should there be a time window (e.g., both pressed within 200ms) or require exact simultaneity?
   - **Recommendation**: 200ms window is more user-friendly

2. **Menu Timeout**: Should menu mode auto-exit after inactivity?
   - **Recommendation**: No timeout initially; explicit cancel via Start+Stop

3. **Visual Feedback**: Should LEDs show preview of selected color in menu?
   - **Recommendation**: Yes, live preview enhances UX

4. **Custom RGB Input**: Should rotary provide 0-255 granularity or coarser steps (e.g., 0-25)?
   - **Recommendation**: Coarser steps (0-255 in steps of 5 or 10) for easier dialing

5. **Default Values**: When skipping a setting with Start, what default should apply?
   - **Recommendation**: Use last-used value or sensible preset (Blue for colors, Medium for speed)

## Configuration Data Structure

### Core Insight: State Machine + Configuration
The desk LED system is a state machine that operates on configuration parameters. The menu editor modifies these configuration "defaults," which the main loop then executes. When a mode is activated (via menu or serial), it loads the appropriate config and runs.

### Unified Animation State
Currently the sketch uses three separate state variables (`timerState`, `pomoPhase`, `pulseActive`). These should be unified into a single animation state enum since only one animation runs at a time:

```cpp
enum AnimationState {
  ANIM_IDLE,
  ANIM_RUNNING,
  ANIM_PAUSED,
  ANIM_DONE
};
```

This simplifies the state machine and makes the button logic cleaner - there's only one animation state to check/modify regardless of which display mode is active.

### Configuration Structure Overview

**DeskLedConfig** struct contains:
- Active display mode (OFF, SOLID, PULSE, TIMER, POMO)
- Mode-specific configuration (colors, durations, styles, labels)
- All parameters the menu editor modifies

**Factory defaults** function initializes sensible starting values for all modes.

**Menu workflow**:
1. Enter menu: Copy current config to temporary `tempConfig`
2. Navigate: User modifies `tempConfig` via rotary/buttons
3. Exit menu: Commit `tempConfig` to active `config`, activate mode

**Serial commands** modify the same config structure, ensuring consistency between manual and serial control.

### Config Summary Table

| Mode | Parameters | Default Values |
|------|-----------|----------------|
| **Solid** | color, label1, label2 | White, "SOLID", "" |
| **Pulse** | pulseColor, backgroundColor, tailLength, speedMs, label1, label2 | White/Blue, 10, 30ms, "PULSE", "Active" |
| **Timer** | durationSec, style, activeColor, doneColor, label | 300s, START, White/Blue, "TIMER" |
| **Pomo** | activeSec, cooldownSec, style, activeColor, cooldownColor, backgroundColor, activeLabel, cooldownLabel | 1500s/300s, START, Blue/Yellow/White, "POMO ACTIVE", "POMO COOL" |

### Key Benefits of This Structure

1. **Single Source of Truth**: All configuration in one place
2. **Menu Editor Clarity**: Menu modifies `tempConfig`, commits on exit
3. **Serial Compatibility**: Serial commands modify same config structure
4. **EEPROM Ready**: Single struct can be saved/loaded easily
5. **Testability**: Can initialize with different configs for testing
6. **State Machine Simplicity**: One animation state, one active mode

## Next Steps

1. **Phase 1 (COMPLETED)**: Hardware test sketch validated all components
2. **Phase 2 (NEXT)**: Refactor desk_led.ino to use structured config approach
3. **Phases 3-9**: Build menu system, integrate controls, polish features
4. **Final integration**: Full desk_led.ino with manual + serial control

## Notes

- All implementation should preserve existing serial command functionality
- LCD updates should be clear and responsive (update on every menu navigation)
- Button logic should be non-blocking (no `delay()` calls in main loop)
- Consider using enums extensively for readability and maintainability
