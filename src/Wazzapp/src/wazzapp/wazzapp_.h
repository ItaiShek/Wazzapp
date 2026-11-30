#pragma once

#include <filesystem>
#include <string>

namespace wazzapp
{
    struct converted_info
    {
        int converted{};
        int total{};
    };

    std::string to_utf8(const std::wstring &text);
    bool is_dir(const std::filesystem::path &path);
    bool is_file(const std::filesystem::path &path);
    bool is_jpeg(const std::filesystem::path &path);
    converted_info convert_files(int argc, wchar_t *argv[]);
    converted_info convert_dir(const std::filesystem::path &path);
    int convert_single_file(const std::filesystem::path &path);
}
