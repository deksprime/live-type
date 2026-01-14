#include "live_type_app.h"
#include <iostream>
#include <string>
#include <csignal>
#include <cstdlib>
#include <thread>
#include <chrono>

static LiveTypeApp* g_app = nullptr;

void signalHandler(int signal) {
    if (g_app) {
        std::cout << "\nReceived signal " << signal << ", shutting down...\n";
        g_app->shutdown();
        // Note: exit() is acceptable here as we've already cleaned up
        // Using exit() ensures immediate termination after cleanup
        std::exit(0);
    }
}

void printUsage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [options]\n";
    std::cout << "Options:\n";
    std::cout << "  -m, --model PATH      Path to whisper model (required)\n";
    std::cout << "  -l, --language LANG  Language code (default: en)\n";
    std::cout << "  -t, --threads N      Number of threads (default: auto)\n";
    std::cout << "  -h, --help           Show this help\n";
    std::cout << "\n";
    std::cout << "Controls:\n";
    std::cout << "  Press Ctrl+Shift+V to start/stop recording\n";
    std::cout << "  Or use the GUI controls\n";
}

int main(int argc, char** argv) {
    std::string model_path = "";  // No default - user must specify
    std::string language = "en";
    int n_threads = 0;
    
    // Parse arguments
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        } else if (arg == "-m" || arg == "--model") {
            if (i + 1 < argc) {
                model_path = argv[++i];
            } else {
                std::cerr << "Error: --model requires a path\n";
                return 1;
            }
        } else if (arg == "-l" || arg == "--language") {
            if (i + 1 < argc) {
                language = argv[++i];
            } else {
                std::cerr << "Error: --language requires a language code\n";
                return 1;
            }
        } else if (arg == "-t" || arg == "--threads") {
            if (i + 1 < argc) {
                try {
                    n_threads = std::stoi(argv[++i]);
                    if (n_threads < 0) {
                        std::cerr << "Error: Thread count must be non-negative\n";
                        return 1;
                    }
                } catch (const std::exception& e) {
                    std::cerr << "Error: Invalid thread count: " << argv[i] << "\n";
                    return 1;
                }
            } else {
                std::cerr << "Error: --threads requires a number\n";
                return 1;
            }
        }
    }
    
    // Check if model path was provided
    if (model_path.empty()) {
        std::cerr << "Error: Model path is required. Use -m or --model to specify.\n";
        printUsage(argv[0]);
        return 1;
    }
    
    // Register signal handlers
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    // Create application
    LiveTypeApp app;
    g_app = &app;
    
    // Initialize
    std::cout << "Initializing Live Type application...\n";
    std::cout << "Model: " << model_path << "\n";
    std::cout << "Language: " << language << "\n";
    
    if (!app.init(model_path, language)) {
        std::cerr << "Failed to initialize application\n";
        return 1;
    }
    
    std::cout << "\n=== Live Type Application Ready ===\n";
    std::cout << "Press Ctrl+Shift+V to start/stop recording\n";
    std::cout << "Press Ctrl+C to exit\n\n";
    
    // Main loop
    while (true) {
        app.process();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    return 0;
}
