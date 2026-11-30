#include <exception>
#include <string>
#include <Windows.h>

#include "wazzapp.h"

// Exception messages are in the ANSI code page, not UTF-8.
static std::wstring widen(const char *text)
{
    int size = ::MultiByteToWideChar(CP_ACP, 0, text, -1, nullptr, 0);
    if (size <= 1)
    {
        return {};
    }
    std::wstring result(static_cast<size_t>(size), L'\0');
    ::MultiByteToWideChar(CP_ACP, 0, text, -1, result.data(), size);
    result.resize(static_cast<size_t>(size - 1));
    return result;
}

// wmain, not main: main's arguments are converted to the ANSI code page, which
// turns characters outside it (emoji, other alphabets) into '?'.
int wmain(int argc, wchar_t *argv[])
{
    if (wazzapp::is_console() == false)
    {
        ::ShowWindow(::GetConsoleWindow(), SW_HIDE);
    }
    if (argc < 2)
    {
        wazzapp::show_message(L"Wazzapp - Fix WhatsApp JPEG images for Photoshop", L"Add at least one JPEG file as an argument");
        wazzapp::print_help();
        return 0;
    }

    try
    {
        auto message = wazzapp::convert_all(argc - 1, argv + 1);
        wazzapp::show_message(L"Wazzapp - Finished", message);
    }
    catch (const std::exception &e)
    {
        std::wstring message = L"Unexpected error: " + widen(e.what());
        wazzapp::print(message + L"\n");
        wazzapp::show_message(L"Wazzapp - Error", message);
        return 1;
    }

    return 0;
}
