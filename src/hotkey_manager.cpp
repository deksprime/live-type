#include "hotkey_manager.h"
#include <iostream>
#include <cstring>
#include <algorithm>
#include <thread>
#include <chrono>

#ifdef __linux__
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/extensions/XTest.h>
#include <unistd.h>
#endif

HotkeyManager::HotkeyManager() 
    : m_running(false)
    , m_keyPressed(false)
    , m_pushToTalkMode(false)
    , m_display(nullptr)
    #ifdef __linux__
    , m_lastPressTime(0UL)
    #endif
{
}

HotkeyManager::~HotkeyManager() {
    stop();
}

bool HotkeyManager::registerHotkey(const std::string& modifiers, const std::string& key, std::function<void()> callback) {
    m_modifiers = modifiers;
    m_key = key;
    m_callback = callback;
    m_pushToTalkMode = false;
    m_onPress = nullptr;
    m_onRelease = nullptr;
    return true;
}

bool HotkeyManager::registerPushToTalkHotkey(
    const std::string& modifiers, 
    const std::string& key,
    std::function<void()> onPress,
    std::function<void()> onRelease) {
    m_modifiers = modifiers;
    m_key = key;
    m_onPress = onPress;
    m_onRelease = onRelease;
    m_pushToTalkMode = true;
    m_callback = nullptr;
    m_keyPressed = false;
    return true;
}

bool HotkeyManager::start() {
    if (m_running) {
        return true;
    }
    
    #ifdef __linux__
    if (!initX11()) {
        std::cerr << "Failed to initialize X11 for hotkey detection\n";
        return false;
    }
    #endif
    
    m_running = true;
    m_thread = std::make_unique<std::thread>(&HotkeyManager::hotkeyThread, this);
    return true;
}

void HotkeyManager::stop() {
    if (!m_running) {
        return;
    }
    
    m_running = false;
    if (m_thread && m_thread->joinable()) {
        m_thread->join();
    }
    m_thread.reset();
    
    // If shutting down while key is pressed in push-to-talk mode, simulate release
    if (m_pushToTalkMode && m_keyPressed && m_onRelease) {
        m_keyPressed = false;
        m_onRelease();
    }
    
    #ifdef __linux__
    if (m_display) {
        XCloseDisplay((Display*)m_display);
        m_display = nullptr;
    }
    #endif
}

void HotkeyManager::hotkeyThread() {
    #ifdef __linux__
    pollX11();
    #else
    // Fallback: simple polling (not ideal, but works)
    while (m_running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        // On non-Linux systems, hotkey detection would need platform-specific implementation
    }
    #endif
}

#ifdef __linux__
bool HotkeyManager::initX11() {
    Display* display = XOpenDisplay(nullptr);
    if (!display) {
        std::cerr << "Failed to open X11 display\n";
        return false;
    }
    
    m_display = display;
    
    // Grab the key combination
    unsigned int modifiers = parseModifiers(m_modifiers);
    unsigned int keycode = parseKey(m_key);
    
    if (keycode == 0) {
        std::cerr << "Failed to parse key: " << m_key << "\n";
        XCloseDisplay(display);
        m_display = nullptr;
        return false;
    }
    
    Window root = DefaultRootWindow(display);
    
    // Grab key with different modifier combinations
    int grab_result = XGrabKey(display, keycode, modifiers, root, False, GrabModeAsync, GrabModeAsync);
    if (grab_result != GrabSuccess) {
        std::cerr << "Warning: Failed to grab key combination (code: " << grab_result << ")\n";
    }
    
    XGrabKey(display, keycode, modifiers | Mod2Mask, root, False, GrabModeAsync, GrabModeAsync); // NumLock
    XGrabKey(display, keycode, modifiers | Mod4Mask, root, False, GrabModeAsync, GrabModeAsync); // Super
    
    // For push-to-talk mode, we need to listen for both press and release events
    long event_mask = m_pushToTalkMode ? (KeyPressMask | KeyReleaseMask) : KeyPressMask;
    XSelectInput(display, root, event_mask);
    XSync(display, False);
    
    std::cout << "Hotkey registered: " << m_modifiers << "+" << m_key 
              << " (mode: " << (m_pushToTalkMode ? "push-to-talk" : "toggle") << ")\n";
    
    return true;
}

void HotkeyManager::pollX11() {
    Display* display = (Display*)m_display;
    if (!display) {
        return;
    }
    
    unsigned int modifiers = parseModifiers(m_modifiers);
    unsigned int keycode = parseKey(m_key);
    
    XEvent event;
    while (m_running) {
        if (XPending(display)) {
            XNextEvent(display, &event);
            
            if (event.type == KeyPress) {
                XKeyEvent* keyEvent = &event.xkey;
                unsigned int pressed_modifiers = keyEvent->state & (ShiftMask | ControlMask | Mod1Mask | Mod4Mask);
                
                // Check if this is our key combination
                // Note: We check if all required modifiers are present, but allow extra modifiers
                bool modifiers_match = (pressed_modifiers & modifiers) == modifiers;
                bool keycode_match = keyEvent->keycode == keycode;
                
                if (keycode_match && modifiers_match) {
                    if (m_pushToTalkMode) {
                        // Push-to-talk mode: only trigger on FIRST press (not auto-repeat)
                        // Check if this is a real press or auto-repeat by checking the time
                        // Auto-repeat events come very quickly after the initial press
                        unsigned long currentTime = keyEvent->time;
                        
                        // If key wasn't pressed before, it's definitely a real press
                        // Or if more than 200ms since last press, it's a new press (not auto-repeat)
                        if (!m_keyPressed) {
                            // First press - start recording
                            m_keyPressed = true;
                            m_lastPressTime = currentTime;
                            std::cout << "Push-to-talk: Key pressed and held, recording...\n";
                            if (m_onPress) {
                                m_onPress();
                            }
                        } else {
                            // Key is already pressed - this might be auto-repeat
                            // Update time but don't trigger callback again
                            // Recording should continue while key is held
                            m_lastPressTime = currentTime;
                        }
                    } else {
                        // Toggle mode: call callback on each press
                        if (m_callback) {
                            m_callback();
                        }
                    }
                }
            } else if (event.type == KeyRelease) {
                XKeyEvent* keyEvent = &event.xkey;
                // For KeyRelease, we check if the keycode matches
                // Modifiers might not match exactly on release, so we only check keycode
                if (keyEvent->keycode == keycode) {
                    if (m_pushToTalkMode && m_keyPressed) {
                        m_keyPressed = false;
                        std::cout << "Push-to-talk: Key released, stopping recording...\n";
                        if (m_onRelease) {
                            m_onRelease();
                        }
                    }
                }
            }
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
    
    // If shutting down while key is pressed, simulate release
    if (m_pushToTalkMode && m_keyPressed && m_onRelease) {
        m_keyPressed = false;
        m_onRelease();
    }
}

unsigned int HotkeyManager::parseModifiers(const std::string& mods) {
    unsigned int result = 0;
    std::string lower = mods;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    
    if (lower.find("ctrl") != std::string::npos || lower.find("control") != std::string::npos) {
        result |= ControlMask;
    }
    if (lower.find("shift") != std::string::npos) {
        result |= ShiftMask;
    }
    if (lower.find("alt") != std::string::npos) {
        result |= Mod1Mask;
    }
    if (lower.find("super") != std::string::npos || lower.find("win") != std::string::npos) {
        result |= Mod4Mask;
    }
    
    return result;
}

unsigned int HotkeyManager::parseKey(const std::string& key) {
    Display* display = (Display*)m_display;
    if (!display) {
        return 0;
    }
    
    std::string upper = key;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);
    
    // Handle special keys
    KeySym keysym = NoSymbol;
    if (upper == "SPACE" || upper == "SPACEBAR") {
        keysym = XK_space;
    } else if (upper == "GRAVE" || upper == "BACKTICK" || upper == "`") {
        keysym = XK_grave;
    } else if (upper == "INSERT") {
        keysym = XK_Insert;
    } else if (upper == "BACKSLASH" || upper == "\\") {
        keysym = XK_backslash;
    } else {
        keysym = XStringToKeysym(upper.c_str());
        if (keysym == NoSymbol) {
            // Try with XK_ prefix
            std::string prefixed = "XK_" + upper;
            keysym = XStringToKeysym(prefixed.c_str());
        }
    }
    
    if (keysym == NoSymbol) {
        std::cerr << "Warning: Could not parse key: " << key << "\n";
        return 0;
    }
    
    KeyCode keycode = XKeysymToKeycode(display, keysym);
    if (keycode == 0) {
        std::cerr << "Warning: Could not get keycode for key: " << key << "\n";
    }
    
    return keycode;
}
#endif
