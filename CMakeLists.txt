cmake_minimum_required(VERSION 3.21)
project(clipshot VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Unicode Win32 build.
add_compile_definitions(UNICODE _UNICODE)

if(MSVC)
  add_compile_options(/W4)
endif()

# --- application: WIN32 => /SUBSYSTEM:WINDOWS, no console window ---
add_executable(clipshot WIN32
  src/main.cpp
  src/config.cpp
  src/hotkey.cpp
  src/clipboard_image.cpp
  src/png_writer.cpp
  src/filename.cpp
  src/paste.cpp
  src/tray.cpp
  src/autostart.cpp
  src/settings_dialog.cpp
  src/settings.rc
)
target_link_libraries(clipshot PRIVATE
  gdiplus shell32 user32 gdi32 ole32 comctl32 advapi32)

# --- unit tests: pure filename logic only (console executable) ---
enable_testing()
add_executable(clipshot_tests
  tests/test_filename.cpp
  src/filename.cpp
)
add_test(NAME clipshot_tests COMMAND clipshot_tests)
