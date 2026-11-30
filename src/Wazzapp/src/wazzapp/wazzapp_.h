#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace wazzapp
{
    struct converted_info
    {
        int converted{};
        int total{};
    };

    enum class fix_status
    {
        needs_fix,
        already_ok,
        not_jpeg,
        corrupt,
    };

    struct fix_result
    {
        fix_status status{};
        std::vector<std::uint8_t> output; // only filled when status is needs_fix
        std::wstring reason;              // only filled when status is corrupt
    };

    fix_result fix_jpeg(const std::vector<std::uint8_t> &input);

    std::string to_utf8(const std::wstring &text);
    bool is_dir(const std::filesystem::path &path);
    bool is_file(const std::filesystem::path &path);
    bool read_file(const std::filesystem::path &path, std::vector<std::uint8_t> &data);
    bool write_file(const std::filesystem::path &path, const std::vector<std::uint8_t> &data);
    converted_info convert_files(int argc, wchar_t *argv[]);
    converted_info convert_dir(const std::filesystem::path &path);
    int convert_single_file(const std::filesystem::path &path);
}
