cmake_minimum_required(VERSION 3.31.5)

project(Wazzapp
        VERSION 1.1.0
        DESCRIPTION "Fix WhatsApp jpeg images for Photoshop"
        HOMEPAGE_URL "https://github.com/ItaiShek/Wazzapp"
        LANGUAGES C CXX)

# source
add_library(wazzapp_lib STATIC "src/wazzapp/wazzapp.cpp" "src/wazzapp/arguments.cpp" "src/wazzapp/report.cpp")
target_include_directories(wazzapp_lib PUBLIC "include/wazzapp/")
target_include_directories(wazzapp_lib PRIVATE "src/wazzapp/")
target_compile_features(wazzapp_lib PUBLIC cxx_std_17)

if(WIN32)
    configure_file(version.h.in "${CMAKE_CURRENT_BINARY_DIR}/version.h" @ONLY)
    add_executable(Wazzapp "src/main/main.cpp" app.rc)
    target_include_directories(Wazzapp PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
else()
    add_executable(Wazzapp "src/main/main.cpp")
endif()


target_link_libraries(Wazzapp PUBLIC wazzapp_lib)

if(WIN32)
    # NOMINMAX: <Windows.h> otherwise defines min/max macros that break std::min/std::max.
    target_compile_definitions(wazzapp_lib PUBLIC UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
endif()

if(MSVC)
    set(WAZZAPP_MSVC_OPTIONS /W4 /WX /permissive- /utf-8)
    target_compile_options(wazzapp_lib PRIVATE ${WAZZAPP_MSVC_OPTIONS})
    target_compile_options(Wazzapp PRIVATE ${WAZZAPP_MSVC_OPTIONS})
endif()