#pragma once

#include "whisper.h"
#include <string>
#include <vector>
#include <memory>
#include <mutex>
#include <atomic>

class TranscriptionEngine {
public:
    TranscriptionEngine();
    ~TranscriptionEngine();
    
    // Initialize with model path
    bool init(const std::string& model_path, bool use_gpu = true);
    
    // Process audio and return transcribed text
    std::string transcribe(const std::vector<float>& pcmf32, const std::string& language = "en");
    
    // Check if initialized
    bool isInitialized() const { return m_ctx != nullptr; }
    
    // Set number of threads
    void setThreads(int n_threads) { m_n_threads = n_threads; }
    
private:
    struct whisper_context* m_ctx;
    int m_n_threads;
    std::mutex m_mutex;
};
