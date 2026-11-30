cmake_minimum_required(VERSION 3.31.5)

project(Wazzapp
        VERSION 1.0.1
        DESCRIPTION "Fix WhatsApp jpeg images for Photoshop"
        HOMEPAGE_URL "https://github.com/ItaiShek/Wazzapp"
        LANGUAGES C CXX)

# source
add_library(wazzapp_lib STATIC "src/wazzapp/wazzapp.cpp")
target_include_directories(wazzapp_lib PUBLIC "include/wazzapp/")
target_include_directories(wazzapp_lib PRIVATE "extern/stb/")
target_include_directories(wazzapp_lib PRIVATE "src/wazzapp/")
target_compile_features(wazzapp_lib PUBLIC cxx_std_17)

if(WIN32)
    add_executable(Wazzapp "src/main/main.cpp" app.rc)
else()
    add_executable(Wazzapp "src/main/main.cpp")
endif()


target_link_libraries(Wazzapp PUBLIC wazzapp_lib)

if(WIN32)
    # NOMINMAX: <Windows.h> otherwise defines min/max macros that break std::min/std::max.
    target_compile_definitions(wazzapp_lib PUBLIC UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
endif()

if(MSVC)
    set(WAZZAPP_MSVC_OPTIONS /W4 /permissive- /utf-8)
    target_compile_options(wazzapp_lib PRIVATE ${WAZZAPP_MSVC_OPTIONS})
    target_compile_options(Wazzapp PRIVATE ${WAZZAPP_MSVC_OPTIONS})
endif()