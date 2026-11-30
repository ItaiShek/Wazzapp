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

    struct run_report
    {
        std::wstring console_text; // every file
        std::wstring dialog_text;  // summary and a limited list of failures
        bool any_failed = false;
    };

    void show_message(const std::wstring &title, const std::wstring &message, bool is_warning = false);
    void print(const std::wstring &text);
    run_report convert_all(const options &opts);
    bool is_console();
}
