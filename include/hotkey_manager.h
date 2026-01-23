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
    
    // Register a toggle hotkey (modifiers: "Ctrl", "Shift", "Alt", key: "V", "F1", etc.)
    // Press once to start, press again to stop
    bool registerHotkey(const std::string& modifiers, const std::string& key, std::function<void()> callback);
    
    // Register a push-to-talk hotkey with separate press/release callbacks
    // Press and hold to record, release to stop
    bool registerPushToTalkHotkey(
        const std::string& modifiers, 
        const std::string& key,
        std::function<void()> onPress,    // Called when key is pressed
        std::function<void()> onRelease   // Called when key is released
    );
    
    // Start listening for hotkeys
    bool start();
    
    // Stop listening
    void stop();
    
    // Check if running
    bool isRunning() const { return m_running; }
    
    // Check if key is currently pressed (for push-to-talk mode)
    bool isKeyPressed() const { return m_keyPressed; }
    
private:
    void hotkeyThread();
    
    std::atomic<bool> m_running;
    std::atomic<bool> m_keyPressed;
    std::unique_ptr<std::thread> m_thread;
    std::function<void()> m_callback;      // For toggle mode
    std::function<void()> m_onPress;       // For push-to-talk mode
    std::function<void()> m_onRelease;    // For push-to-talk mode
    bool m_pushToTalkMode;
    std::string m_modifiers;
    std::string m_key;
    
    // X11 specific
    #ifdef __linux__
    bool initX11();
    void pollX11();
    unsigned int parseModifiers(const std::string& mods);
    unsigned int parseKey(const std::string& key);
    void* m_display;
    unsigned long m_lastPressTime;  // Track last key press time to detect auto-repeat
    #endif
};
