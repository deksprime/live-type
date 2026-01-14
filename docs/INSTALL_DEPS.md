# Installing Dependencies for Text Injection

The live-type application needs one of these tools to type text:

## Option 1: Install xdotool (Recommended)

```bash
sudo apt-get install xdotool
```

**Why**: `xdotool` types text directly and handles spaces perfectly. It's the most reliable method.

## Option 2: Install xclip

```bash
sudo apt-get install xclip
```

**Why**: `xclip` copies text to clipboard, then the app pastes it with Ctrl+V.

## Option 3: Install xsel

```bash
sudo apt-get install xsel
```

**Why**: Alternative to `xclip`, same functionality.

## Check what's installed

```bash
which xdotool xclip xsel
```

The app will try methods in this order:
1. `xdotool` (if available) - types directly
2. `xclip` or `xsel` (if available) - clipboard method
3. X11 direct (may not work reliably)

## Quick Install (all options)

```bash
sudo apt-get install xdotool xclip xsel
```

Having multiple options ensures the app will work even if one tool fails.
