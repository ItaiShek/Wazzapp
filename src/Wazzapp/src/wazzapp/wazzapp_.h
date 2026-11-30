#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>
#include <Windows.h>

#include "wazzapp.h"

namespace wazzapp
{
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

    struct file_info
    {
        DWORD attributes{};
        FILETIME created{};
        FILETIME accessed{};
        FILETIME written{};
    };

    fix_result fix_jpeg(const std::vector<std::uint8_t> &input);

    // These return an empty string on success, otherwise the reason it failed.
    std::wstring read_file(const std::filesystem::path &path, std::vector<std::uint8_t> &data, file_info &info);
    std::wstring replace_file_contents(const std::filesystem::path &path, const std::vector<std::uint8_t> &data,
                                       const file_info &info);

    struct target
    {
        std::filesystem::path path;
        bool named_directly{}; // given on the command line, not found inside a folder
    };

    struct problem
    {
        std::filesystem::path path;
        std::wstring reason;
    };

    struct target_list
    {
        std::vector<target> files;
        std::vector<problem> problems;
    };

    target_list collect_targets(const options &opts);

    std::wstring describe_error(DWORD error);
    std::string to_utf8(const std::wstring &text);
    enum class outcome
    {
        fixed,
        already_ok,
        skipped, // named directly but not a JPEG
        failed,
    };

    struct file_result
    {
        std::filesystem::path path;
        outcome result{};
        std::wstring reason; // filled for skipped and failed
    };

    file_result convert_single_file(const target &file);
}
