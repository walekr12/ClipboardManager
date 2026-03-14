cmake_minimum_required(VERSION 3.15)
project(ClipboardManager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Source files
set(SOURCES
    main.cpp
    clipboard_manager.cpp
    ui.cpp
)

set(HEADERS
    clipboard_manager.h
    ui.h
    resource.h
)

# Create Windows GUI application (WIN32 = no console window)
add_executable(ClipboardManager WIN32 ${SOURCES} ${HEADERS})

# Link required Windows libraries
target_link_libraries(ClipboardManager PRIVATE
    user32
    gdi32
    shell32
    comctl32
    ole32
)

# MSVC specific: use Unicode and suppress warnings
if(MSVC)
    target_compile_definitions(ClipboardManager PRIVATE
        UNICODE _UNICODE
        _CRT_SECURE_NO_WARNINGS
        NOMINMAX
        WIN32_LEAN_AND_MEAN
    )
    target_compile_options(ClipboardManager PRIVATE /W3 /utf-8)
endif()

# MinGW specific
if(MINGW)
    target_compile_definitions(ClipboardManager PRIVATE
        UNICODE _UNICODE
        NOMINMAX
        WIN32_LEAN_AND_MEAN
    )
    target_link_options(ClipboardManager PRIVATE -mwindows)
endif()
