#pragma once

#include <functional>
#include <thread>
#include <atomic>
#include <memory>
#include <string>

class HotkeyManager {
public:
    HotkeyManager();
    ~HotkeyManager();
    
    // Register a hotkey (modifiers: "Ctrl", "Shift", "Alt", key: "V", "F1", etc.)
    bool registerHotkey(const std::string& modifiers, const std::string& key, std::function<void()> callback);
    
    // Start listening for hotkeys
    bool start();
    
    // Stop listening
    void stop();
    
    // Check if running
    bool isRunning() const { return m_running; }
    
private:
    void hotkeyThread();
    
    std::atomic<bool> m_running;
    std::unique_ptr<std::thread> m_thread;
    std::function<void()> m_callback;
    std::string m_modifiers;
    std::string m_key;
    
    // X11 specific
    #ifdef __linux__
    bool initX11();
    void pollX11();
    unsigned int parseModifiers(const std::string& mods);
    unsigned int parseKey(const std::string& key);
    // Using void* to avoid including X11 headers in header file
    // Cast to Display* in implementation
    void* m_display;
    #endif
};
