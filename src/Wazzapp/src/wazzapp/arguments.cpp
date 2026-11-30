#include <set>
#include <Windows.h>

#include "wazzapp.h"
#include "wazzapp_.h"

namespace wazzapp
{
    namespace
    {
        constexpr std::size_t max_depth_digits = 4;

        bool is_option(const std::wstring &arg)
        {
            return arg.size() > 1 && arg[0] == L'-';
        }

        std::wstring parse_depth(const std::wstring &value, std::optional<int> &depth)
        {
            bool valid = !value.empty() && value.size() <= max_depth_digits;
            for (wchar_t c : value)
            {
                valid = valid && c >= L'0' && c <= L'9';
            }
            if (!valid)
            {
                return L"--depth needs a whole number of 0 or more, not \"" + value + L"\"";
            }
            depth = std::stoi(value);
            return {};
        }

        // Explorer passes a drive root as "D:\". By the Windows quoting rules the
        // backslash escapes the closing quote, so the argument arrives as D:" ,
        // plus any trailing spaces of the command line. Windows names can't end
        // in a space, so those are safe to drop.
        std::filesystem::path clean_path_argument(std::wstring arg)
        {
            while (!arg.empty() && arg.back() == L' ')
            {
                arg.pop_back();
            }
            if (!arg.empty() && arg.back() == L'"')
            {
                arg.back() = L'\\';
            }
            return arg;
        }

        std::wstring to_lower(std::wstring text)
        {
            ::CharLowerBuffW(text.data(), static_cast<DWORD>(text.size()));
            return text;
        }

        bool has_jpeg_extension(const std::filesystem::path &path)
        {
            std::wstring extension = to_lower(path.extension().wstring());
            return extension == L".jpg" || extension == L".jpeg" || extension == L".jpe" || extension == L".jfif";
        }

        // The same file can be named in different ways (relative path, "..",
        // different letter case, or a folder plus a file inside it).
        std::wstring identity_key(const std::filesystem::path &path)
        {
            std::error_code error;
            std::filesystem::path full = std::filesystem::weakly_canonical(path, error);
            if (error)
            {
                full = std::filesystem::absolute(path, error).lexically_normal();
            }
            return to_lower(full.wstring());
        }

        // Junctions and symbolic links can point back to a parent folder (an
        // endless loop) or somewhere the user didn't choose, so they aren't
        // followed. Checking the link type, not just "is a reparse point", keeps
        // OneDrive folders, which are reparse points too.
        bool is_link(const std::filesystem::directory_entry &entry)
        {
            std::error_code error;
            std::filesystem::file_type type = entry.symlink_status(error).type();
            return type == std::filesystem::file_type::symlink || type == std::filesystem::file_type::junction;
        }

        struct collect_state
        {
            target_list result;
            std::set<std::wstring> seen;
        };

        void add_target(collect_state &state, const std::filesystem::path &path, bool named_directly)
        {
            if (state.seen.insert(identity_key(path)).second)
            {
                state.result.files.push_back({path, named_directly});
            }
        }

        void add_problem(collect_state &state, const std::filesystem::path &path, const std::wstring &reason)
        {
            state.result.problems.push_back({path, reason});
        }

        // remaining_depth: how many more levels of subfolders to enter.
        void collect_folder(collect_state &state, const std::filesystem::path &folder, std::optional<int> remaining_depth)
        {
            std::error_code error;
            std::filesystem::directory_iterator it(folder, error);
            if (error)
            {
                add_problem(state, folder, L"the folder could not be read: " + describe_error(static_cast<DWORD>(error.value())));
                return;
            }

            for (; it != std::filesystem::directory_iterator(); it.increment(error))
            {
                const std::filesystem::directory_entry &entry = *it;
                std::error_code entry_error;
                if (is_link(entry))
                {
                    continue;
                }
                if (entry.is_directory(entry_error))
                {
                    if (!remaining_depth)
                    {
                        collect_folder(state, entry.path(), std::nullopt);
                    }
                    else if (*remaining_depth > 0)
                    {
                        collect_folder(state, entry.path(), *remaining_depth - 1);
                    }
                }
                else if (entry.is_regular_file(entry_error) && has_jpeg_extension(entry.path()))
                {
                    add_target(state, entry.path(), false);
                }
            }

            if (error)
            {
                add_problem(state, folder, L"the folder could not be read completely: " + describe_error(static_cast<DWORD>(error.value())));
            }
        }
    }

    std::wstring parse_arguments(int argc, wchar_t *argv[], options &result)
    {
        bool only_paths_left = false;
        for (int i = 0; i < argc; i++)
        {
            std::wstring arg = argv[i];
            if (!only_paths_left && arg == L"/?")
            {
                result.show_help = true;
            }
            else if (only_paths_left || !is_option(arg))
            {
                result.paths.push_back(clean_path_argument(arg));
            }
            else if (arg == L"--")
            {
                only_paths_left = true;
            }
            else if (arg == L"-h" || arg == L"--help")
            {
                result.show_help = true;
            }
            else if (arg == L"-d" || arg == L"--depth")
            {
                if (i + 1 >= argc)
                {
                    return arg + L" needs a number";
                }
                i++;
                std::wstring error = parse_depth(argv[i], result.depth);
                if (!error.empty())
                {
                    return error;
                }
            }
            else if (arg.rfind(L"--depth=", 0) == 0)
            {
                std::wstring error = parse_depth(arg.substr(std::wstring(L"--depth=").size()), result.depth);
                if (!error.empty())
                {
                    return error;
                }
            }
            else
            {
                return L"unknown option \"" + arg + L"\"";
            }
        }

        if (result.paths.empty() && !result.show_help)
        {
            return L"no files or folders were given";
        }
        return {};
    }

    std::wstring help_text()
    {
        return L"Wazzapp - Fix WhatsApp JPEG images for Photoshop\n"
               L"\n"
               L"Usage:\n"
               L"  Wazzapp [options] <file or folder> [more files or folders...]\n"
               L"\n"
               L"Options:\n"
               L"  -d, --depth N   How deep to look inside folders: 0 = only the folder\n"
               L"                  itself, 1 = also its subfolders, and so on.\n"
               L"                  Default: no limit.\n"
               L"  -h, --help      Show this help.\n"
               L"  --              Treat everything after this as a file or folder name.\n"
               L"\n"
               L"In folders, files ending in .jpg, .jpeg, .jpe or .jfif are checked.\n"
               L"Files named directly are checked whatever their extension.\n"
               L"Images are fixed losslessly; files that are already OK are not changed.\n"
               L"\n"
               L"Exit codes: 0 = everything OK, 1 = some files failed, 2 = invalid arguments.\n";
    }

    target_list collect_targets(const options &opts)
    {
        collect_state state;
        for (const std::filesystem::path &path : opts.paths)
        {
            std::error_code error;
            std::filesystem::file_status status = std::filesystem::status(path, error);
            if (std::filesystem::is_directory(status))
            {
                collect_folder(state, path, opts.depth);
            }
            else if (std::filesystem::is_regular_file(status))
            {
                add_target(state, path, true);
            }
            else if (!std::filesystem::exists(status))
            {
                add_problem(state, path, L"not found");
            }
            else
            {
                add_problem(state, path, L"not a file or folder");
            }
        }
        return state.result;
    }
}
