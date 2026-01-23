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
        exit(0);
    }
}

void printUsage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [options]\n";
    std::cout << "Options:\n";
    std::cout << "  -m, --model PATH           Path to whisper model (required)\n";
    std::cout << "  -l, --language LANG        Language code (default: en)\n";
    std::cout << "  -t, --threads N            Number of threads (default: auto)\n";
    std::cout << "  --toggle-key MODS KEY      Toggle hotkey (default: Ctrl+Shift V)\n";
    std::cout << "                             Example: --toggle-key \"Ctrl+Shift\" V\n";
    std::cout << "  --push-to-talk MODS KEY    Push-to-talk hotkey (press and hold)\n";
    std::cout << "                             Example: --push-to-talk \"Ctrl+Shift\" Insert\n";
    std::cout << "                             Recommended: Ctrl+Shift+Insert or Ctrl+Alt+Grave\n";
    std::cout << "  -h, --help                 Show this help\n";
    std::cout << "\n";
    std::cout << "Controls:\n";
    std::cout << "  Toggle mode: Press Ctrl+Shift+V to start/stop recording\n";
    std::cout << "  Push-to-talk: Press and hold the configured key to record\n";
}

int main(int argc, char** argv) {
    std::string model_path = "";  // No default - user must specify
    std::string language = "en";
    int n_threads = 0;
    
    // Hotkey configuration
    std::string toggle_modifiers = "";
    std::string toggle_key = "";
    std::string push_to_talk_modifiers = "";
    std::string push_to_talk_key = "";
    bool use_push_to_talk = false;
    bool custom_toggle_key = false;
    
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
        } else if (arg == "--toggle-key") {
            if (i + 2 < argc) {
                toggle_modifiers = argv[++i];
                toggle_key = argv[++i];
                custom_toggle_key = true;
            } else {
                std::cerr << "Error: --toggle-key requires modifiers and key\n";
                return 1;
            }
        } else if (arg == "--push-to-talk") {
            if (i + 2 < argc) {
                push_to_talk_modifiers = argv[++i];
                push_to_talk_key = argv[++i];
                use_push_to_talk = true;
            } else {
                std::cerr << "Error: --push-to-talk requires modifiers and key\n";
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
    
    // Configure hotkeys
    if (use_push_to_talk) {
        app.setPushToTalkHotkey(push_to_talk_modifiers, push_to_talk_key);
        std::cout << "\n=== Live Type Application Ready ===\n";
        std::cout << "Push-to-talk mode: Press and hold " << push_to_talk_modifiers 
                  << "+" << push_to_talk_key << " to record\n";
    } else {
        // Use default toggle hotkey (set in init) or user-specified
        if (custom_toggle_key) {
            app.setHotkey(toggle_modifiers, toggle_key);
            std::cout << "\n=== Live Type Application Ready ===\n";
            std::cout << "Toggle mode: Press " << toggle_modifiers << "+" << toggle_key 
                      << " to start/stop recording\n";
        } else {
            // Default hotkey already set in init()
            std::cout << "\n=== Live Type Application Ready ===\n";
            std::cout << "Toggle mode: Press Ctrl+Shift+V to start/stop recording\n";
        }
    }
    std::cout << "Press Ctrl+C to exit\n\n";
    
    // Main loop
    while (true) {
        app.process();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    return 0;
}
