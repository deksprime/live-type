# Quick Start Guide

## Prerequisites

Ensure whisper.cpp is located as a sibling directory to live-type. You can clone both repositories into any directory:

```bash
# Example: Clone both repositories
mkdir -p ~/projects/voice-ai
cd ~/projects/voice-ai
git clone https://github.com/ggerganov/whisper.cpp.git
git clone <your-live-type-repo-url> live-type
```

Directory structure:
```
voice-ai/              # or any directory name
├── whisper.cpp/       # whisper.cpp repository
└── live-type/         # This repository
```

## 1. Download a Model

Download a whisper model from the whisper.cpp repository:

```bash
cd ../whisper.cpp/models
./download-ggml-model.sh base.en
```

## 2. Build the Application

```bash
cd ../live-type
cmake -B build
cmake --build build -j
```

## 3. Run the Application

```bash
./build/bin/live-type -m ../whisper.cpp/models/ggml-base.en.bin
```

## 4. Use It

1. **Start recording**: Press `Ctrl+Shift+V`
2. **Speak**: The app will transcribe and type your speech
3. **Stop recording**: Press `Ctrl+Shift+V` again
4. **Exit**: Press `Ctrl+C`

## Example Workflow

1. Open a text editor or browser
2. Click where you want text to appear
3. Run: `./build/bin/live-type -m ../whisper.cpp/models/ggml-base.en.bin`
4. Press `Ctrl+Shift+V` to start
5. Speak: "Hello world, this is a test"
6. Watch the text appear at your cursor!
7. Press `Ctrl+Shift+V` to stop

## Troubleshooting

### If text doesn't type:

**On X11 (most Linux systems):**
- Make sure `libxtst-dev` is installed: `sudo apt install libxtst-dev`

**On Wayland:**
- Install ydotool: `sudo apt install ydotool`
- Start daemon: `sudo ydotool daemon`
- Or install wtype: `sudo apt install wtype`

### If audio doesn't work:

- Check microphone permissions
- List devices: The app shows available devices on startup
- Test with whisper.cpp examples to verify SDL2 audio setup

### If build fails:

- Ensure whisper.cpp is a sibling directory
- Check that SDL2 is installed: `sudo apt install libsdl2-dev`
- Verify whisper.cpp can be built with SDL2 support

## Tips

- Use `tiny.en` model for faster transcription (lower accuracy)
- Use `base.en` for best balance (recommended)
- Speak clearly and minimize background noise
- There's a 1-3 second delay between speech and typing (normal)
