#!/bin/bash

echo "=== G502 X PLUS Button Tester ==="
echo ""
echo "This script will show you which button you're pressing and whether you held it."
echo "Press buttons on your mouse and see what they're mapped to."
echo "Press Ctrl+C to exit."
echo ""

# Find the mouse device
MOUSE_DEVICE="/dev/input/by-id/usb-Logitech_USB_Receiver-event-mouse"

if [ ! -e "$MOUSE_DEVICE" ]; then
    echo "Error: Mouse device not found at $MOUSE_DEVICE"
    echo ""
    echo "Available input devices:"
    ls -la /dev/input/by-id/ | grep -i logitech
    exit 1
fi

echo "Monitoring mouse: $MOUSE_DEVICE"
echo ""
echo "Button mapping reference:"
echo "  BTN_LEFT = Left Click"
echo "  BTN_RIGHT = Right Click"
echo "  BTN_MIDDLE = Middle Click (scroll wheel)"
echo "  BTN_SIDE = Side Button (usually back)"
echo "  BTN_EXTRA = Extra Side Button (usually forward)"
echo "  BTN_FORWARD = Forward Button"
echo "  BTN_BACK = Back Button"
echo "  BTN_TASK = DPI Button"
echo "  BTN_0 through BTN_9 = Additional programmable buttons"
echo ""
echo "Waiting for button presses..."
echo "=========================================="
echo ""

# Check if evtest is available
if ! command -v evtest &> /dev/null; then
    echo "evtest not found. Installing..."
    sudo apt-get install -y evtest
    
    if [ $? -ne 0 ]; then
        echo "Failed to install evtest. Please install manually:"
        echo "  sudo apt-get install evtest"
        exit 1
    fi
    echo ""
fi

# Temporary file to track button press times
TMPDIR=$(mktemp -d)
trap "rm -rf $TMPDIR" EXIT

# Monitor button events
sudo evtest "$MOUSE_DEVICE" | grep --line-buffered "BTN_" | while read line; do
    BUTTON=$(echo "$line" | grep -oP 'BTN_\w+')
    VALUE=$(echo "$line" | grep -oP 'value \K\d+')
    TIMESTAMP=$(date '+%s%N')  # nanoseconds since epoch
    TIME_DISPLAY=$(date '+%H:%M:%S')
    
    if [ "$VALUE" = "1" ]; then
        # Button pressed - record the time
        echo "$TIMESTAMP" > "$TMPDIR/$BUTTON"
        echo "[$TIME_DISPLAY] 🖱️  PRESSED: $BUTTON"
        
    elif [ "$VALUE" = "0" ]; then
        # Button released - calculate hold time
        if [ -f "$TMPDIR/$BUTTON" ]; then
            PRESS_TIME=$(cat "$TMPDIR/$BUTTON")
            DURATION_NS=$((TIMESTAMP - PRESS_TIME))
            DURATION_MS=$((DURATION_NS / 1000000))
            
            if [ $DURATION_MS -gt 300 ]; then
                echo "[$TIME_DISPLAY] 🔒 HELD:    $BUTTON (held for ${DURATION_MS}ms) ⏱️"
            else
                echo "[$TIME_DISPLAY] 👆 RELEASED: $BUTTON (quick press: ${DURATION_MS}ms)"
            fi
            
            rm -f "$TMPDIR/$BUTTON"
        fi
    fi
done
