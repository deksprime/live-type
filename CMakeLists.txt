cmake_minimum_required(VERSION 3.5)
project(live-type CXX)

# Set C++ standard (C++14 required for std::make_unique)
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(Threads REQUIRED)

# Find SDL2 first (required for whisper.cpp SDL2 support)
find_package(SDL2 REQUIRED)
if (NOT SDL2_FOUND)
    message(FATAL_ERROR "SDL2 not found. Please install libsdl2-dev")
endif()

# Add whisper.cpp as a dependency
# Assuming whisper.cpp is a sibling directory
set(WHISPER_CPP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../whisper.cpp")
if (NOT EXISTS "${WHISPER_CPP_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "whisper.cpp not found at ${WHISPER_CPP_DIR}. Please ensure whisper.cpp is a sibling directory.")
endif()

# Set whisper.cpp options before adding subdirectory
# We need to enable SDL2 support in whisper.cpp
# Note: WHISPER_BUILD_EXAMPLES must be ON to build common and common-sdl libraries
set(WHISPER_SDL2 ON CACHE BOOL "Enable SDL2 support in whisper.cpp" FORCE)
set(WHISPER_BUILD_EXAMPLES ON CACHE BOOL "Build whisper.cpp examples (needed for common libraries)" FORCE)

# Add whisper.cpp subdirectory
# This will configure whisper.cpp with SDL2 support
add_subdirectory(${WHISPER_CPP_DIR} whisper-cpp)

# Find X11 libraries for text injection and hotkeys (Linux only)
if (UNIX AND NOT APPLE)
    find_package(X11)
    if (NOT X11_FOUND)
        message(WARNING "X11 not found. Text injection and hotkeys may not work.")
    endif()
endif()

# Verify that whisper.cpp was built with SDL2 support
if (NOT TARGET common-sdl)
    message(FATAL_ERROR "whisper.cpp was not built with SDL2 support. The common-sdl target is missing.")
endif()

# Verify other required targets exist
if (NOT TARGET common)
    message(FATAL_ERROR "whisper.cpp common target not found.")
endif()

if (NOT TARGET whisper)
    message(FATAL_ERROR "whisper.cpp whisper target not found.")
endif()

# Create the executable
set(TARGET live-type)
add_executable(${TARGET}
    src/main.cpp
    src/live_type_app.cpp
    src/transcription.cpp
    src/text_injector.cpp
    src/hotkey_manager.cpp
    src/mouse_button_manager.cpp
)

# Set output directory
set_target_properties(${TARGET}
    PROPERTIES
        EXPORT_COMPILE_COMMANDS ON
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# Add include directories
# - Our project headers
# - whisper.cpp headers (whisper target exposes its include directory, but we need examples directory for common.h and common-sdl.h)
target_include_directories(${TARGET} PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${WHISPER_CPP_DIR}/examples
)

# Link libraries
target_link_libraries(${TARGET} PRIVATE 
    common 
    common-sdl 
    whisper 
    ${CMAKE_THREAD_LIBS_INIT}
    m  # For math functions (sqrt, etc.)
)

# Link SDL2
target_include_directories(${TARGET} PRIVATE ${SDL2_INCLUDE_DIRS})
target_link_libraries(${TARGET} PRIVATE ${SDL2_LIBRARIES})

# Link X11 libraries for text injection and hotkeys
if (UNIX AND NOT APPLE AND X11_FOUND)
    target_include_directories(${TARGET} PRIVATE ${X11_INCLUDE_DIR})
    target_link_libraries(${TARGET} PRIVATE ${X11_LIBRARIES})
    # Find Xtst library
    find_library(X11_XTEST_LIB Xtst)
    if (X11_XTEST_LIB)
        target_link_libraries(${TARGET} PRIVATE ${X11_XTEST_LIB})
    endif()
endif()

# Note: Mouse button support uses Linux input subsystem (no extra libraries needed)
# The user needs to be in the 'input' group or run with appropriate permissions
# to access /dev/input/event* devices

# Install target
install(TARGETS ${TARGET} RUNTIME DESTINATION bin)
