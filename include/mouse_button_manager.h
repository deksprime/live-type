#pragma once

#include <functional>
#include <thread>
#include <atomic>
#include <memory>
#include <string>

class MouseButtonManager {
public:
    MouseButtonManager();
    ~MouseButtonManager();
    
    // Register a toggle mouse button (click once to start, click again to stop)
    bool registerMouseButton(const std::string& button, std::function<void()> callback);
    
    // Register a push-to-talk mouse button (press and hold to record, release to stop)
    bool registerPushToTalkButton(
        const std::string& button,
        std::function<void()> onPress,    // Called when button is pressed
        std::function<void()> onRelease   // Called when button is released
    );
    
    // Start listening for mouse button events
    bool start();
    
    // Stop listening
    void stop();
    
    // Check if running
    bool isRunning() const { return m_running; }
    
    // Check if button is currently pressed (for push-to-talk mode)
    bool isButtonPressed() const { return m_buttonPressed; }
    
private:
    void monitorThread();
    bool findMouseDevice();
    unsigned int parseButtonCode(const std::string& button);
    
    std::atomic<bool> m_running;
    std::atomic<bool> m_buttonPressed;
    std::unique_ptr<std::thread> m_thread;
    std::function<void()> m_callback;      // For toggle mode
    std::function<void()> m_onPress;       // For push-to-talk mode
    std::function<void()> m_onRelease;     // For push-to-talk mode
    bool m_pushToTalkMode;
    std::string m_buttonName;
    unsigned int m_buttonCode;
    
    // Linux evdev specific
    #ifdef __linux__
    int m_fd;  // File descriptor for /dev/input/eventX
    std::string m_devicePath;
    #endif
};
