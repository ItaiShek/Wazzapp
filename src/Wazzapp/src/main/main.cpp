#include <exception>
#include <string>
#include <Windows.h>

#include "wazzapp.h"

namespace
{
    const std::wstring app_title = L"Wazzapp - Fix WhatsApp JPEG images for Photoshop";

    // Exception messages are in the ANSI code page, not UTF-8.
    std::wstring widen(const char *text)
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

    void report(const std::wstring &title, const std::wstring &message, bool is_warning = false)
    {
        wazzapp::print(message + L"\n");
        wazzapp::show_message(title, message, is_warning);
    }
}

// wmain, not main: main's arguments are converted to the ANSI code page, which
// turns characters outside it (emoji, other alphabets) into '?'.
int wmain(int argc, wchar_t *argv[])
{
    if (wazzapp::is_console() == false)
    {
        ::ShowWindow(::GetConsoleWindow(), SW_HIDE);
    }

    wazzapp::options options;
    std::wstring error = wazzapp::parse_arguments(argc - 1, argv + 1, options);
    if (argc < 2 || options.show_help)
    {
        report(app_title, wazzapp::help_text());
        return 0;
    }
    if (!error.empty())
    {
        report(app_title, L"Error: " + error + L"\n\n" + wazzapp::help_text(), true);
        return 2;
    }

    try
    {
        wazzapp::run_report result = wazzapp::convert_all(options);
        wazzapp::print(result.console_text);
        wazzapp::show_message(L"Wazzapp - Finished", result.dialog_text, result.any_failed);
        return result.any_failed ? 1 : 0;
    }
    catch (const std::exception &e)
    {
        report(L"Wazzapp - Error", L"Unexpected error: " + widen(e.what()), true);
        return 1;
    }
}
