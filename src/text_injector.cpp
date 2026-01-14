#include "text_injector.h"
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <fstream>
#include <sstream>
#include <cctype>
#include <unistd.h>

#ifdef __linux__
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/extensions/XTest.h>
#include <X11/Xatom.h>
#include <unistd.h>
#endif

TextInjector::TextInjector() : m_available(false), m_is_wayland(false) {
}

TextInjector::~TextInjector() {
}

bool TextInjector::init() {
    // Check if running on Wayland
    const char* wayland_display = std::getenv("WAYLAND_DISPLAY");
    const char* xdg_session_type = std::getenv("XDG_SESSION_TYPE");
    
    if (wayland_display || (xdg_session_type && std::strcmp(xdg_session_type, "wayland") == 0)) {
        m_is_wayland = true;
        return initWayland();
    } else {
        m_is_wayland = false;
        return initX11();
    }
}

bool TextInjector::initX11() {
#ifdef __linux__
    Display* display = XOpenDisplay(nullptr);
    if (!display) {
        std::cerr << "Failed to open X11 display\n";
        return false;
    }
    
    // Check for XTest extension
    int event_base, error_base, major, minor;
    if (!XTestQueryExtension(display, &event_base, &error_base, &major, &minor)) {
        std::cerr << "XTest extension not available\n";
        XCloseDisplay(display);
        return false;
    }
    
    XCloseDisplay(display);
    m_available = true;
    return true;
#else
    return false;
#endif
}

bool TextInjector::initWayland() {
    // Check if ydotool or wtype is available
    // Note: Using std::system() here is acceptable as we're only checking for
    // external tool availability, not executing user-provided input
    int ret1 = std::system("which ydotool > /dev/null 2>&1");
    int ret2 = std::system("which wtype > /dev/null 2>&1");
    
    if (ret1 == 0 || ret2 == 0) {
        m_available = true;
        return true;
    }
    
    std::cerr << "Warning: Neither ydotool nor wtype found. Text injection may not work on Wayland.\n";
    m_available = false;
    return false;
}

bool TextInjector::typeText(const std::string& text) {
    // For now, prefer clipboard method to avoid keyboard layout issues
    // This ensures the exact text is typed regardless of current keyboard layout
    return typeTextFallback(text);
    
    // Original direct typing (commented out due to keyboard layout issues):
    // if (!m_available) {
    //     return typeTextFallback(text);
    // }
    // 
    // if (m_is_wayland) {
    //     return typeTextWayland(text);
    // } else {
    //     return typeTextX11(text);
    // }
}

bool TextInjector::typeTextX11(const std::string& text) {
#ifdef __linux__
    Display* display = XOpenDisplay(nullptr);
    if (!display) {
        return typeTextFallback(text);
    }
    
    Window root = DefaultRootWindow(display);
    
    // Small delay to ensure focus
    usleep(100000); // 100ms
    
    for (size_t i = 0; i < text.length(); i++) {
        char c = text[i];
        
        if (c == '\n') {
            // Press Enter
            XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_Return), True, 0);
            XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_Return), False, 0);
        } else if (c == '\t') {
            // Press Tab
            XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_Tab), True, 0);
            XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_Tab), False, 0);
        } else if (c == ' ') {
            // Space character - handle explicitly
            KeyCode space_keycode = XKeysymToKeycode(display, XK_space);
            if (space_keycode != 0) {
                XTestFakeKeyEvent(display, space_keycode, True, 0);
                XTestFakeKeyEvent(display, space_keycode, False, 0);
            }
        } else if (c >= 33 && c <= 126) {
            // Printable ASCII character (excluding space which is handled above)
            KeySym keysym = XStringToKeysym(std::string(1, c).c_str());
            if (keysym == NoSymbol) {
                // Try lowercase
                keysym = XStringToKeysym(std::string(1, std::tolower(c)).c_str());
            }
            
            if (keysym != NoSymbol) {
                KeyCode keycode = XKeysymToKeycode(display, keysym);
                
                if (keycode != 0) {
                    // Handle shift for uppercase
                    if (std::isupper(c)) {
                        XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_Shift_L), True, 0);
                    }
                    
                    XTestFakeKeyEvent(display, keycode, True, 0);
                    XTestFakeKeyEvent(display, keycode, False, 0);
                    
                    if (std::isupper(c)) {
                        XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_Shift_L), False, 0);
                    }
                }
            }
        }
        
        XFlush(display);
        usleep(10000); // 10ms delay between keystrokes
    }
    
    XCloseDisplay(display);
    return true;
#else
    return typeTextFallback(text);
#endif
}

bool TextInjector::typeTextWayland(const std::string& text) {
    // Try ydotool first
    int ret = std::system("which ydotool > /dev/null 2>&1");
    if (ret == 0) {
        // Escape text for shell
        std::string escaped;
        for (char c : text) {
            if (c == '\'') {
                escaped += "'\\''";
            } else {
                escaped += c;
            }
        }
        
        std::string cmd = "ydotool type '" + escaped + "'";
        int result = std::system(cmd.c_str());
        return result == 0;
    }
    
    // Try wtype
    ret = std::system("which wtype > /dev/null 2>&1");
    if (ret == 0) {
        std::string escaped;
        for (char c : text) {
            if (c == '\'') {
                escaped += "'\\''";
            } else {
                escaped += c;
            }
        }
        
        std::string cmd = "wtype '" + escaped + "'";
        int result = std::system(cmd.c_str());
        return result == 0;
    }
    
    return typeTextFallback(text);
}

bool TextInjector::typeTextFallback(const std::string& text) {
    // Try multiple methods in order of preference:
    // 1. xdotool (types directly, handles spaces)
    // 2. xclip/xsel (clipboard method)
    // 3. X11 direct (complex, last resort)
    
    #ifdef __linux__
    // Try xdotool first - it types directly and handles spaces properly
    int ret = std::system("which xdotool > /dev/null 2>&1");
    if (ret == 0) {
        const char* tmpfile = "/tmp/whisper-live-type-xdotool.txt";
        std::ofstream file(tmpfile);
        if (file.is_open()) {
            file << text;
            file.close();
            
            // xdotool can type from file - this handles spaces correctly
            std::string cmd = "xdotool type --file " + std::string(tmpfile) + " 2>/dev/null";
            int result = std::system(cmd.c_str());
            std::remove(tmpfile);
            
            if (result == 0) {
                return true;
            }
        }
    }
    #endif
    
    // Try clipboard method (xclip/xsel)
    if (typeTextFallbackExternal(text)) {
        return true;
    }
    
    // Last resort: try X11 direct (may not work reliably)
    #ifdef __linux__
    Display* display = XOpenDisplay(nullptr);
    if (display) {
        // Simple approach: try to use xclip via system even if which failed
        const char* tmpfile = "/tmp/whisper-live-type-clipboard.txt";
        std::ofstream file(tmpfile);
        if (file.is_open()) {
            file << text;
            file.close();
            
            // Try xclip directly (might be in PATH even if which failed)
            std::string cmd = "xclip -selection clipboard -quiet < " + std::string(tmpfile) + " 2>/dev/null";
            int result = std::system(cmd.c_str());
            if (result == 0) {
                usleep(100000); // 100ms delay
                XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_Control_L), True, 0);
                XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_v), True, 0);
                XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_v), False, 0);
                XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_Control_L), False, 0);
                XFlush(display);
                XCloseDisplay(display);
                std::remove(tmpfile);
                return true;
            }
            std::remove(tmpfile);
        }
        XCloseDisplay(display);
    }
    #endif
    
    return false;
}

bool TextInjector::typeTextFallbackExternal(const std::string& text) {
    // Fallback to external tools (xclip/xsel) if X11 direct method fails
    // Write text to temporary file to avoid shell escaping issues
    const char* tmpfile = "/tmp/whisper-live-type-clipboard.txt";
    std::ofstream file(tmpfile);
    if (!file.is_open()) {
        std::cerr << "Failed to create temp file for clipboard\n";
        return false;
    }
    file << text;
    file.close();
    
    // Try xclip first
    int ret = std::system("which xclip > /dev/null 2>&1");
    if (ret == 0) {
        std::string cmd = "xclip -selection clipboard -quiet < " + std::string(tmpfile) + " 2>/dev/null";
        int result = std::system(cmd.c_str());
        if (result == 0) {
            // Small delay to ensure clipboard is updated
            usleep(50000); // 50ms
            
            // Simulate Ctrl+V
            #ifdef __linux__
            Display* display = XOpenDisplay(nullptr);
            if (display) {
                XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_Control_L), True, 0);
                XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_v), True, 0);
                XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_v), False, 0);
                XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_Control_L), False, 0);
                XFlush(display);
                XCloseDisplay(display);
                // Clean up temp file
                std::remove(tmpfile);
                return true;
            }
            #endif
        }
    }
    
    // Try xsel
    ret = std::system("which xsel > /dev/null 2>&1");
    if (ret == 0) {
        std::string cmd = "xsel --clipboard --input < " + std::string(tmpfile) + " 2>/dev/null";
        int result = std::system(cmd.c_str());
        if (result == 0) {
            // Small delay to ensure clipboard is updated
            usleep(50000); // 50ms
            
            // Simulate Ctrl+V
            #ifdef __linux__
            Display* display = XOpenDisplay(nullptr);
            if (display) {
                XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_Control_L), True, 0);
                XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_v), True, 0);
                XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_v), False, 0);
                XTestFakeKeyEvent(display, XKeysymToKeycode(display, XK_Control_L), False, 0);
                XFlush(display);
                XCloseDisplay(display);
                // Clean up temp file
                std::remove(tmpfile);
                return true;
            }
            #endif
        }
    }
    
    // Clean up temp file
    std::remove(tmpfile);
    std::cerr << "Warning: No text injection method available. Text: " << text << "\n";
    return false;
}

unsigned int TextInjector::charToKeycode(char c) {
    // This is a placeholder - actual implementation would map chars to keycodes
    return static_cast<unsigned int>(c);
}
