# Mouse Button Setup Guide

This guide explains how to set up and use mouse buttons for voice-to-text recording in live-type.

## Quick Start

### 1. Identify Your Mouse Buttons

First, find out which button names correspond to your physical mouse buttons:

```bash
cd live-type  # Or wherever you cloned the repo
./test_mouse_buttons.sh
```

Press each button on your mouse and note the button names (e.g., `BTN_SIDE`, `BTN_EXTRA`, `BTN_FORWARD`, `BTN_BACK`).

Press **Ctrl+C** when done.

### 2. Grant Permissions (Choose One Method)

To access mouse button events, you need permission to read the mouse device files.

#### **Option A: Device-Specific udev Rule (RECOMMENDED - More Secure)**

This grants access **only** to your G502 X mouse, not all input devices:

```bash
cd live-type  # Or wherever you cloned the repo
sudo cp 99-logitech-g502x-mouse-button.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
sudo udevadm trigger
```

Then replug your mouse or reboot.

#### **Option B: Input Group (NOT Secure - Not Recommended, DON'T DO IT ON OWN DEVICE, ONLY SANDBOXED USAGE)**

⚠️ **Security Warning**: This grants access to **ALL** input devices system-wide, which could allow keylogging.

```bash
sudo usermod -a -G input $USER
```

**Important:** Log out and log back in for the group change to take effect.

### 3. Build live-type

```bash
cd live-type  # Or wherever you cloned the repo
cmake -B build
cmake --build build -j
```

### 4. Run with Mouse Button

**Toggle Mode** (click to start/stop):
```bash
./build/bin/live-type -m ../whisper.cpp/models/ggml-base.en.bin --mouse-button BTN_SIDE
```

**Push-to-Talk Mode** (hold to record):
```bash
./build/bin/live-type -m ../whisper.cpp/models/ggml-base.en.bin --mouse-ptt BTN_EXTRA
```

**Combined with Keyboard**:
```bash
./build/bin/live-type -m ../whisper.cpp/models/ggml-base.en.bin \
    --push-to-talk "Ctrl+Shift" Insert \
    --mouse-ptt BTN_SIDE
```

## Common Mouse Buttons

| Button Name | Typical Location | Common Use |
|------------|------------------|------------|
| `BTN_LEFT` | Left click | Primary button (not recommended for recording) |
| `BTN_RIGHT` | Right click | Context menu (not recommended for recording) |
| `BTN_MIDDLE` | Scroll wheel click | Middle button |
| `BTN_SIDE` | Thumb button (back) | **Recommended for recording** |
| `BTN_EXTRA` | Thumb button (forward) | **Recommended for recording** |
| `BTN_FORWARD` | Forward button | Navigation |
| `BTN_BACK` | Back button | Navigation |
| `BTN_TASK` | DPI button | DPI switching |

## Recommended Buttons

For the **Logitech G502 X PLUS**, we recommend:
- **BTN_SIDE** - Usually the back thumb button
- **BTN_EXTRA** - Usually the forward thumb button

These buttons are:
- Easy to reach while using the mouse normally
- Don't interfere with regular mouse operations
- Can be held comfortably for push-to-talk mode

## Security Considerations

### Why Device-Specific Rules are Safer

**Input Group Method** (`sudo usermod -a -G input $USER`):
- ❌ Grants access to **ALL** input devices (keyboard, mouse, touchpad, etc.)
- ❌ Any program you run can read **all keystrokes** (passwords, credit cards, etc.)
- ❌ Background processes can monitor **all mouse activity**
- ❌ Basically enables keylogging for any malicious software
- ✅ Easy to set up (one command)

**Device-Specific udev Rule** (recommended):
- ✅ Grants access to **ONLY** your specific mouse
- ✅ Cannot read keyboard input
- ✅ Cannot read other mice or input devices
- ✅ Minimal security impact
- ✅ Follows principle of least privilege
- ⚠️ Requires udev rule installation

### Recommendation

Unless you fully trust every program you run, **use the device-specific udev rule**. The convenience of the input group method is not worth the security risk.

## Troubleshooting

### "Failed to find mouse device"

1. Check if you're in the `input` group:
   ```bash
   groups
   ```
   You should see `input` in the list.

2. If not, add yourself and **log out/log back in**:
   ```bash
   sudo usermod -a -G input $USER
   ```

3. Verify the mouse is connected:
   ```bash
   lsusb | grep -i logitech
   ```

### "Permission denied" errors

Run the test script to check permissions:
```bash
ls -la /dev/input/event*
```

The files should show `crw-rw-r--+` with group `input`.

### Button not responding

1. Make sure you're using the correct button name from `test_mouse_buttons.sh`
2. Try a different button to verify the system is working
3. Check that no other application is capturing the button

### Mouse button triggers even when not recording

This is expected behavior - the application monitors the button continuously. The button will only trigger recording actions, not interfere with normal mouse usage.

## Advanced Usage

### Using Multiple Buttons

You can configure different buttons for different purposes by running multiple instances or modifying the code to support multiple button bindings.

### Integration with Other Tools

Mouse button monitoring works independently of keyboard hotkeys, so you can use both simultaneously for redundancy or different workflows.

## Technical Details

### How It Works

The `MouseButtonManager` class:
1. Scans `/dev/input/event*` devices for your mouse
2. Opens the device file in non-blocking read mode
3. Monitors for button press/release events in a separate thread
4. Triggers callbacks when the configured button is pressed/released

### No External Dependencies

Mouse button support uses the Linux input subsystem directly - no additional libraries like `libevdev` are required. This keeps the build simple and dependencies minimal.

### Performance

Mouse button monitoring has minimal CPU overhead:
- Runs in a separate thread
- Uses non-blocking I/O
- Sleeps 10ms between polls
- Only processes events for the configured button

## Examples

### Example 1: Side Button Toggle
```bash
./build/bin/live-type -m model.bin --mouse-button BTN_SIDE
# Click side button once to start recording
# Click again to stop
```

### Example 2: Extra Button Push-to-Talk
```bash
./build/bin/live-type -m model.bin --mouse-ptt BTN_EXTRA
# Hold extra button to record
# Release to stop and transcribe
```

### Example 3: Keyboard + Mouse Redundancy
```bash
./build/bin/live-type -m model.bin \
    --toggle-key "Ctrl+Shift" V \
    --mouse-button BTN_SIDE
# Use either Ctrl+Shift+V OR side button to toggle
```

### Example 4: Different Modes
```bash
./build/bin/live-type -m model.bin \
    --push-to-talk "Ctrl+Shift" Insert \
    --mouse-button BTN_SIDE
# Keyboard: push-to-talk (hold Ctrl+Shift+Insert)
# Mouse: toggle (click BTN_SIDE)
```

## See Also

- [Main README](../README.md) - General usage and installation
- [Quick Start Guide](QUICKSTART.md) - Getting started with live-type
- [test_mouse_buttons.sh](../test_mouse_buttons.sh) - Button identification tool
