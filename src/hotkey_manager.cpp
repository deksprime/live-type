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

HotkeyManager::HotkeyManager() : m_running(false), m_display(nullptr) {
}

HotkeyManager::~HotkeyManager() {
    stop();
}

bool HotkeyManager::registerHotkey(const std::string& modifiers, const std::string& key, std::function<void()> callback) {
    m_modifiers = modifiers;
    m_key = key;
    m_callback = callback;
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
        return false;
    }
    
    m_display = display;
    
    // Grab the key combination
    unsigned int modifiers = parseModifiers(m_modifiers);
    unsigned int keycode = parseKey(m_key);
    
    if (keycode == 0) {
        XCloseDisplay(display);
        m_display = nullptr;
        return false;
    }
    
    Window root = DefaultRootWindow(display);
    XGrabKey(display, keycode, modifiers, root, False, GrabModeAsync, GrabModeAsync);
    XGrabKey(display, keycode, modifiers | Mod2Mask, root, False, GrabModeAsync, GrabModeAsync); // NumLock
    XGrabKey(display, keycode, modifiers | Mod4Mask, root, False, GrabModeAsync, GrabModeAsync); // Super
    
    XSelectInput(display, root, KeyPressMask);
    XSync(display, False);
    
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
                
                if (keyEvent->keycode == keycode && (pressed_modifiers & modifiers) == modifiers) {
                    if (m_callback) {
                        m_callback();
                    }
                }
            }
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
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
    
    KeySym keysym = XStringToKeysym(upper.c_str());
    if (keysym == NoSymbol) {
        // Try with XK_ prefix
        std::string prefixed = "XK_" + upper;
        keysym = XStringToKeysym(prefixed.c_str());
    }
    
    if (keysym == NoSymbol) {
        return 0;
    }
    
    return XKeysymToKeycode(display, keysym);
}
#endif
