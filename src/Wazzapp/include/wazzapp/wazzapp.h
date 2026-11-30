#pragma once

#include <string>

namespace wazzapp
{
    void show_message(const std::wstring &title, const std::wstring &message);
    void print(const std::wstring &text);
    void print_help();
    std::wstring convert_all(int argc, wchar_t *argv[]);
    bool is_console();
}
