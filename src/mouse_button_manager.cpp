#include "mouse_button_manager.h"
#include <iostream>
#include <cstring>
#include <thread>
#include <chrono>
#include <map>

#ifdef __linux__
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#include <dirent.h>
#include <sys/ioctl.h>

// Bit manipulation macros for input event handling
#define BITS_PER_LONG (sizeof(long) * 8)
#define NBITS(x) ((((x)-1)/BITS_PER_LONG)+1)
#define OFF(x)  ((x)%BITS_PER_LONG)
#define BIT(x)  (1UL<<OFF(x))
#define LONG(x) ((x)/BITS_PER_LONG)
#define test_bit(bit, array) ((array[LONG(bit)] >> OFF(bit)) & 1)
#endif

MouseButtonManager::MouseButtonManager()
    : m_running(false)
    , m_buttonPressed(false)
    , m_pushToTalkMode(false)
    , m_buttonCode(0)
    #ifdef __linux__
    , m_fd(-1)
    #endif
{
}

MouseButtonManager::~MouseButtonManager() {
    stop();
}

bool MouseButtonManager::registerMouseButton(const std::string& button, std::function<void()> callback) {
    m_buttonName = button;
    m_buttonCode = parseButtonCode(button);
    m_callback = callback;
    m_pushToTalkMode = false;
    m_onPress = nullptr;
    m_onRelease = nullptr;
    
    if (m_buttonCode == 0) {
        std::cerr << "Invalid button name: " << button << "\n";
        std::cerr << "Valid buttons: BTN_LEFT, BTN_RIGHT, BTN_MIDDLE, BTN_SIDE, BTN_EXTRA, BTN_FORWARD, BTN_BACK, BTN_TASK\n";
        return false;
    }
    
    return true;
}

bool MouseButtonManager::registerPushToTalkButton(
    const std::string& button,
    std::function<void()> onPress,
    std::function<void()> onRelease) {
    
    m_buttonName = button;
    m_buttonCode = parseButtonCode(button);
    m_onPress = onPress;
    m_onRelease = onRelease;
    m_pushToTalkMode = true;
    m_callback = nullptr;
    m_buttonPressed = false;
    
    if (m_buttonCode == 0) {
        std::cerr << "Invalid button name: " << button << "\n";
        std::cerr << "Valid buttons: BTN_LEFT, BTN_RIGHT, BTN_MIDDLE, BTN_SIDE, BTN_EXTRA, BTN_FORWARD, BTN_BACK, BTN_TASK\n";
        return false;
    }
    
    return true;
}

bool MouseButtonManager::start() {
    if (m_running) {
        return true;
    }
    
    #ifdef __linux__
    if (!findMouseDevice()) {
        std::cerr << "Failed to find mouse device. Make sure you have permission to read /dev/input/event* files.\n";
        std::cerr << "You may need to add yourself to the 'input' group:\n";
        std::cerr << "  sudo usermod -a -G input $USER\n";
        std::cerr << "  Then log out and log back in.\n";
        return false;
    }
    
    // Open the device
    m_fd = open(m_devicePath.c_str(), O_RDONLY | O_NONBLOCK);
    if (m_fd < 0) {
        std::cerr << "Failed to open mouse device: " << m_devicePath << "\n";
        std::cerr << "Error: " << strerror(errno) << "\n";
        return false;
    }
    
    std::cout << "Mouse button monitoring started on: " << m_devicePath << "\n";
    std::cout << "Monitoring button: " << m_buttonName << " (code: " << m_buttonCode << ")\n";
    if (m_pushToTalkMode) {
        std::cout << "Mode: Push-to-talk (hold button to record)\n";
    } else {
        std::cout << "Mode: Toggle (click to start/stop)\n";
    }
    #endif
    
    m_running = true;
    m_thread = std::make_unique<std::thread>(&MouseButtonManager::monitorThread, this);
    return true;
}

void MouseButtonManager::stop() {
    if (!m_running) {
        return;
    }
    
    m_running = false;
    if (m_thread && m_thread->joinable()) {
        m_thread->join();
    }
    m_thread.reset();
    
    // If shutting down while button is pressed in push-to-talk mode, simulate release
    if (m_pushToTalkMode && m_buttonPressed && m_onRelease) {
        m_buttonPressed = false;
        m_onRelease();
    }
    
    #ifdef __linux__
    if (m_fd >= 0) {
        close(m_fd);
        m_fd = -1;
    }
    #endif
}

void MouseButtonManager::monitorThread() {
    #ifdef __linux__
    struct input_event ev;
    
    while (m_running) {
        ssize_t n = read(m_fd, &ev, sizeof(ev));
        
        if (n == sizeof(ev)) {
            // We only care about button events (EV_KEY)
            if (ev.type == EV_KEY && ev.code == m_buttonCode) {
                if (ev.value == 1) {
                    // Button pressed
                    if (m_pushToTalkMode) {
                        if (!m_buttonPressed && m_onPress) {
                            m_buttonPressed = true;
                            std::cout << "Mouse button pressed - starting recording\n";
                            m_onPress();
                        }
                    } else {
                        // Toggle mode - trigger on press only
                        if (m_callback) {
                            std::cout << "Mouse button clicked - toggling recording\n";
                            m_callback();
                        }
                    }
                } else if (ev.value == 0) {
                    // Button released
                    if (m_pushToTalkMode && m_buttonPressed) {
                        m_buttonPressed = false;
                        if (m_onRelease) {
                            std::cout << "Mouse button released - stopping recording\n";
                            m_onRelease();
                        }
                    }
                }
            }
        } else if (n < 0 && errno != EAGAIN) {
            std::cerr << "Error reading from mouse device: " << strerror(errno) << "\n";
            break;
        }
        
        // Small sleep to prevent busy-waiting
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    #endif
}

bool MouseButtonManager::findMouseDevice() {
    #ifdef __linux__
    DIR* dir = opendir("/dev/input");
    if (!dir) {
        std::cerr << "Failed to open /dev/input directory\n";
        return false;
    }
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (strncmp(entry->d_name, "event", 5) != 0) {
            continue;
        }
        
        std::string path = std::string("/dev/input/") + entry->d_name;
        int fd = open(path.c_str(), O_RDONLY);
        if (fd < 0) {
            continue;
        }
        
        // Get device name
        char name[256] = "Unknown";
        ioctl(fd, EVIOCGNAME(sizeof(name)), name);
        
        // Check if this device has the button we're looking for
        unsigned long keybit[NBITS(KEY_MAX)] = {0};
        ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keybit)), keybit);
        
        bool hasButton = test_bit(m_buttonCode, keybit);
        bool isMouseDevice = (strstr(name, "Mouse") != nullptr || 
                             strstr(name, "mouse") != nullptr ||
                             strstr(name, "Receiver") != nullptr);
        
        close(fd);
        
        if (hasButton && isMouseDevice) {
            m_devicePath = path;
            std::cout << "Found mouse device: " << name << " at " << path << "\n";
            closedir(dir);
            return true;
        }
    }
    
    closedir(dir);
    std::cerr << "Could not find a mouse device with button " << m_buttonName << "\n";
    return false;
    #else
    return false;
    #endif
}

unsigned int MouseButtonManager::parseButtonCode(const std::string& button) {
    static const std::map<std::string, unsigned int> buttonMap = {
        {"BTN_LEFT", BTN_LEFT},
        {"BTN_RIGHT", BTN_RIGHT},
        {"BTN_MIDDLE", BTN_MIDDLE},
        {"BTN_SIDE", BTN_SIDE},
        {"BTN_EXTRA", BTN_EXTRA},
        {"BTN_FORWARD", BTN_FORWARD},
        {"BTN_BACK", BTN_BACK},
        {"BTN_TASK", BTN_TASK},
        {"BTN_0", BTN_0},
        {"BTN_1", BTN_1},
        {"BTN_2", BTN_2},
        {"BTN_3", BTN_3},
        {"BTN_4", BTN_4},
        {"BTN_5", BTN_5},
        {"BTN_6", BTN_6},
        {"BTN_7", BTN_7},
        {"BTN_8", BTN_8},
        {"BTN_9", BTN_9}
    };
    
    auto it = buttonMap.find(button);
    if (it != buttonMap.end()) {
        return it->second;
    }
    
    return 0;  // Invalid
}
