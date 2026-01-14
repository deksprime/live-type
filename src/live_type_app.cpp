#include "live_type_app.h"
#include "common.h"
#include <iostream>
#include <chrono>
#include <algorithm>
#include <thread>
#include <cmath>

LiveTypeApp::LiveTypeApp() 
    : m_recording(false)
    , m_running(true)
    , m_step_ms(5000)  // Process every 5 seconds (longer = more complete sentences)
    , m_length_ms(8000)  // 8 second buffer to capture complete sentences
    , m_n_threads(std::min(4, (int)std::thread::hardware_concurrency()))
    , m_language("en")
{
}

LiveTypeApp::~LiveTypeApp() {
    shutdown();
}

bool LiveTypeApp::init(const std::string& model_path, const std::string& language) {
    m_language = language;
    
    // Initialize transcription engine
    if (!m_transcription.init(model_path, true)) {
        std::cerr << "Failed to initialize transcription engine\n";
        return false;
    }
    
    m_transcription.setThreads(m_n_threads);
    
    // Initialize text injector
    if (!m_textInjector.init()) {
        std::cerr << "Warning: Text injector initialization failed. Text typing may not work.\n";
    }
    
    // Initialize audio capture
    m_audio = std::make_unique<audio_async>(m_length_ms);
    if (!m_audio->init(-1, 16000)) {
        std::cerr << "Failed to initialize audio capture\n";
        return false;
    }
    
    // Register hotkey callback
    m_hotkeyManager.registerHotkey("Ctrl+Shift", "V", [this]() {
        if (m_recording) {
            stopRecording();
        } else {
            startRecording();
        }
    });
    
    // Start hotkey manager
    if (!m_hotkeyManager.start()) {
        std::cerr << "Warning: Failed to start hotkey manager. Hotkey may not work.\n";
    }
    
    // Start transcription thread
    m_transcription_thread = std::make_unique<std::thread>(&LiveTypeApp::transcriptionThread, this);
    
    return true;
}

void LiveTypeApp::startRecording() {
    if (m_recording) {
        return;
    }
    
    std::cout << "Starting recording...\n";
    m_recording = true;
    m_audio->clear();
    m_audio->resume();
}

void LiveTypeApp::stopRecording() {
    if (!m_recording) {
        return;
    }
    
    std::cout << "Stopping recording...\n";
    m_recording = false;
    m_audio->pause();
}

void LiveTypeApp::setHotkey(const std::string& modifiers, const std::string& key) {
    m_hotkeyManager.stop();
    m_hotkeyManager.registerHotkey(modifiers, key, [this]() {
        if (m_recording) {
            stopRecording();
        } else {
            startRecording();
        }
    });
    m_hotkeyManager.start();
}

void LiveTypeApp::process() {
    // Main loop processes audio and handles GUI events
    // Audio processing happens in transcription thread
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

void LiveTypeApp::transcriptionThread() {
    std::vector<float> pcmf32_new;
    std::vector<float> pcmf32;
    
    // Calculate number of samples per step (16kHz sample rate)
    const int sample_rate = 16000;
    const int n_samples_step = static_cast<int>((m_step_ms / 1000.0) * sample_rate);
    
    while (m_running) {
        if (!m_recording) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }
        
        // Get audio chunk - wait for enough audio to accumulate
        m_audio->get(m_step_ms, pcmf32_new);
        
        if (pcmf32_new.size() < n_samples_step) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            continue;
        }
        
        // Use the accumulated audio for transcription
        pcmf32 = pcmf32_new;
        
        // Optional: Use VAD to check if there's actual speech before transcribing
        // This helps avoid transcribing silence
        // Note: VAD check is currently disabled, but could be enabled to skip silent segments
        // Example: bool has_speech = ::vad_simple(pcmf32, 16000, 1000, 0.5f, 100.0f, false);
        
        // Transcribe
        std::string text = m_transcription.transcribe(pcmf32, m_language);
        
        // Filter out blank audio and other unwanted text
        if (!text.empty()) {
            // Remove [BLANK_AUDIO] and similar markers
            std::string filtered_text = text;
            size_t pos;
            while ((pos = filtered_text.find("[BLANK_AUDIO]")) != std::string::npos) {
                filtered_text.erase(pos, 14); // 14 = length of "[BLANK_AUDIO]"
            }
            // Remove any double spaces
            while ((pos = filtered_text.find("  ")) != std::string::npos) {
                filtered_text.replace(pos, 2, " ");
            }
            // Trim whitespace
            size_t start = filtered_text.find_first_not_of(" \t\n\r");
            if (start != std::string::npos) {
                filtered_text.erase(0, start);
            } else {
                filtered_text.clear();
            }
            size_t end = filtered_text.find_last_not_of(" \t\n\r");
            if (end != std::string::npos) {
                filtered_text.erase(end + 1);
            }
            
            // Only type if we have meaningful text (more than 1 character)
            if (!filtered_text.empty() && filtered_text.length() > 1) {
                std::cout << "Transcribed: " << filtered_text << "\n";
                
                // Type the text
                if (m_textInjector.isAvailable()) {
                    if (!m_textInjector.typeText(filtered_text + " ")) {
                        std::cerr << "Failed to type text\n";
                    }
                } else {
                    std::cerr << "Text injector not available, skipping: " << filtered_text << "\n";
                }
            } else if (!filtered_text.empty()) {
                // Very short text, probably noise - skip it
                std::cout << "Skipping short text: '" << filtered_text << "'\n";
            }
        }
        
        // Clear audio buffer to avoid processing same audio twice
        m_audio->clear();
        
        // Small delay to avoid CPU spinning
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

void LiveTypeApp::shutdown() {
    m_running = false;
    stopRecording();
    
    if (m_transcription_thread && m_transcription_thread->joinable()) {
        m_transcription_thread->join();
    }
    
    m_hotkeyManager.stop();
    
    if (m_audio) {
        m_audio->pause();
    }
}
