#pragma once

#include "transcription.h"
#include "text_injector.h"
#include "hotkey_manager.h"
#include "mouse_button_manager.h"
#include "common-sdl.h"
#include <string>
#include <atomic>
#include <thread>
#include <memory>
#include <mutex>

class LiveTypeApp {
public:
    LiveTypeApp();
    ~LiveTypeApp();
    
    // Initialize the application
    bool init(const std::string& model_path, const std::string& language = "en");
    
    // Start/stop recording
    void startRecording();
    void stopRecording();
    bool isRecording() const { return m_recording; }
    
    // Set toggle hotkey (press once to start, press again to stop)
    void setHotkey(const std::string& modifiers, const std::string& key);
    
    // Set push-to-talk hotkey (press and hold to record, release to stop)
    void setPushToTalkHotkey(const std::string& modifiers, const std::string& key);
    
    // Set toggle mouse button (click once to start, click again to stop)
    void setMouseButton(const std::string& button);
    
    // Set push-to-talk mouse button (press and hold to record, release to stop)
    void setPushToTalkMouseButton(const std::string& button);
    
    // Main processing loop (call from main thread)
    void process();
    
    // Cleanup
    void shutdown();
    
private:
    void transcriptionThread();
    
    TranscriptionEngine m_transcription;
    TextInjector m_textInjector;
    HotkeyManager m_hotkeyManager;
    MouseButtonManager m_mouseButtonManager;
    
    std::unique_ptr<audio_async> m_audio;
    
    std::atomic<bool> m_recording;
    std::atomic<bool> m_running;
    std::unique_ptr<std::thread> m_transcription_thread;
    
    std::string m_language;
    int m_step_ms;
    int m_length_ms;
    int m_n_threads;
};
