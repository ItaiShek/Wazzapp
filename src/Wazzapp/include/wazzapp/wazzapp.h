#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace wazzapp
{
    struct options
    {
        std::vector<std::filesystem::path> paths;
        std::optional<int> depth; // no value: no limit
        bool show_help = false;
    };

    // Returns an empty string on success, otherwise what is wrong with the arguments.
    std::wstring parse_arguments(int argc, wchar_t *argv[], options &result);
    std::wstring help_text();

    void show_message(const std::wstring &title, const std::wstring &message);
    void print(const std::wstring &text);
    std::wstring convert_all(const options &opts);
    bool is_console();
}
