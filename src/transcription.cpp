#include "transcription.h"
#include <iostream>
#include <algorithm>
#include <thread>

TranscriptionEngine::TranscriptionEngine() : m_ctx(nullptr), m_n_threads(std::min(4, (int)std::thread::hardware_concurrency())) {
}

TranscriptionEngine::~TranscriptionEngine() {
    if (m_ctx) {
        whisper_free(m_ctx);
        m_ctx = nullptr;
    }
}

bool TranscriptionEngine::init(const std::string& model_path, bool use_gpu) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (m_ctx) {
        whisper_free(m_ctx);
        m_ctx = nullptr;
    }
    
    struct whisper_context_params cparams = whisper_context_default_params();
    cparams.use_gpu = use_gpu;
    
    m_ctx = whisper_init_from_file_with_params(model_path.c_str(), cparams);
    
    if (m_ctx == nullptr) {
        std::cerr << "Failed to initialize whisper context from: " << model_path << "\n";
        return false;
    }
    
    return true;
}

std::string TranscriptionEngine::transcribe(const std::vector<float>& pcmf32, const std::string& language) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (!m_ctx || pcmf32.empty()) {
        return "";
    }
    
    struct whisper_full_params params = whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
    
    params.print_progress   = false;
    params.print_special    = false;
    params.print_realtime   = false;
    params.print_timestamps = false;
    params.translate        = false;
    params.single_segment   = true;
    params.max_tokens       = 0;
    params.language         = language.c_str();
    params.n_threads        = m_n_threads;
    params.no_context       = true;
    params.no_timestamps    = true;
    
    int result = whisper_full(m_ctx, params, pcmf32.data(), pcmf32.size());
    
    if (result != 0) {
        std::cerr << "Whisper transcription failed\n";
        return "";
    }
    
    std::string text;
    const int n_segments = whisper_full_n_segments(m_ctx);
    
    for (int i = 0; i < n_segments; ++i) {
        const char* segment_text = whisper_full_get_segment_text(m_ctx, i);
        if (segment_text) {
            text += segment_text;
        }
    }
    
    // Trim whitespace
    size_t start = text.find_first_not_of(" \t\n\r");
    if (start != std::string::npos) {
        text.erase(0, start);
    } else {
        text.clear();
    }
    size_t end = text.find_last_not_of(" \t\n\r");
    if (end != std::string::npos) {
        text.erase(end + 1);
    }
    
    return text;
}
