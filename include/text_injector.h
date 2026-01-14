#pragma once

#include <string>

class TextInjector {
public:
    TextInjector();
    ~TextInjector();
    
    // Initialize the text injector (detect display server)
    bool init();
    
    // Type text at current cursor position
    bool typeText(const std::string& text);
    
    // Check if initialization was successful
    bool isAvailable() const { return m_available; }
    
private:
    bool m_available;
    bool m_is_wayland;
    
    // X11 methods
    bool initX11();
    bool typeTextX11(const std::string& text);
    
    // Wayland methods
    bool initWayland();
    bool typeTextWayland(const std::string& text);
    
    // Fallback: clipboard + paste (X11 direct)
    bool typeTextFallback(const std::string& text);
    
    // Fallback: clipboard + paste (external tools)
    bool typeTextFallbackExternal(const std::string& text);
    
    // Helper: convert char to keycode
    unsigned int charToKeycode(char c);
};
