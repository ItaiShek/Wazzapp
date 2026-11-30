#include <sstream>
#include <Windows.h>

#include "wazzapp.h"
#include "wazzapp_.h"

namespace wazzapp
{
    // Why WhatsApp JPEGs fail in Photoshop CS6: progressive WhatsApp JPEGs contain
    // DHT (Huffman table) segments that hold no tables at all (FF C4 00 02). The
    // scans that follow them don't need a table, so other decoders ignore them,
    // but Photoshop rejects them. Removing those segments changes nothing else.
    namespace
    {
        constexpr std::uint8_t marker_prefix = 0xFF;
        constexpr std::uint8_t soi = 0xD8; // start of image
        constexpr std::uint8_t eoi = 0xD9; // end of image
        constexpr std::uint8_t sos = 0xDA; // start of scan
        constexpr std::uint8_t dht = 0xC4;
        constexpr std::uint8_t dqt = 0xDB;
        constexpr std::uint8_t tem = 0x01;

        // A segment length of 2 covers only the length field itself: no tables.
        constexpr std::size_t empty_segment_length = 2;

        // These markers have no length field and no payload.
        bool is_standalone_marker(std::uint8_t marker)
        {
            bool is_restart = marker >= 0xD0 && marker <= 0xD7;
            return is_restart || marker == tem;
        }

        bool is_empty_table_segment(std::uint8_t marker, std::size_t length)
        {
            return (marker == dht || marker == dqt) && length == empty_segment_length;
        }

        // Compressed image data may contain FF bytes, escaped as FF 00, plus
        // restart markers (FF D0-D7) and fill bytes (FF FF). The data ends at the
        // first FF that starts any other marker. Returns data.size() if none.
        std::size_t find_scan_data_end(const std::vector<std::uint8_t> &data, std::size_t pos)
        {
            while (pos + 1 < data.size())
            {
                if (data[pos] != marker_prefix)
                {
                    pos++;
                    continue;
                }
                std::uint8_t next = data[pos + 1];
                if (next == 0x00 || is_standalone_marker(next))
                {
                    pos += 2;
                }
                else if (next == marker_prefix)
                {
                    pos++;
                }
                else
                {
                    return pos;
                }
            }
            return data.size();
        }

        void append(std::vector<std::uint8_t> &out, const std::vector<std::uint8_t> &data,
                    std::size_t begin, std::size_t end)
        {
            out.insert(out.end(), data.begin() + static_cast<std::ptrdiff_t>(begin),
                       data.begin() + static_cast<std::ptrdiff_t>(end));
        }

        fix_result corrupt(const std::wstring &reason)
        {
            fix_result result;
            result.status = fix_status::corrupt;
            result.reason = reason;
            return result;
        }
    }

    // Copies every byte except empty DHT/DQT segments. Anything after the
    // end-of-image marker is kept too (some phones store extra data there).
    // Refuses files whose structure doesn't fully check out, so a damaged
    // file is never rewritten.
    fix_result fix_jpeg(const std::vector<std::uint8_t> &data)
    {
        if (data.size() < 4 || data[0] != marker_prefix || data[1] != soi || data[2] != marker_prefix)
        {
            return fix_result{fix_status::not_jpeg, {}, {}};
        }

        std::vector<std::uint8_t> out;
        out.reserve(data.size());
        append(out, data, 0, 2);
        std::size_t pos = 2;
        int removed = 0;

        while (true)
        {
            if (pos + 1 >= data.size())
            {
                return corrupt(L"the file is cut off (no end-of-image marker)");
            }
            if (data[pos] != marker_prefix)
            {
                return corrupt(L"unexpected data at byte " + std::to_wstring(pos));
            }

            std::uint8_t marker = data[pos + 1];
            if (marker == marker_prefix)
            {
                out.push_back(marker_prefix);
                pos++;
                continue;
            }
            if (marker == eoi)
            {
                append(out, data, pos, data.size());
                break;
            }
            if (is_standalone_marker(marker))
            {
                append(out, data, pos, pos + 2);
                pos += 2;
                continue;
            }
            if (marker == 0x00 || pos + 4 > data.size())
            {
                return corrupt(L"invalid marker at byte " + std::to_wstring(pos));
            }

            // The length counts its own 2 bytes plus the payload, not the marker.
            std::size_t length = (std::size_t{data[pos + 2]} << 8) | data[pos + 3];
            std::size_t segment_end = pos + 2 + length;
            if (length < 2 || segment_end > data.size())
            {
                return corrupt(L"invalid segment length at byte " + std::to_wstring(pos));
            }

            if (is_empty_table_segment(marker, length))
            {
                removed++;
            }
            else
            {
                append(out, data, pos, segment_end);
            }
            pos = segment_end;

            if (marker == sos)
            {
                std::size_t scan_end = find_scan_data_end(data, pos);
                if (scan_end == data.size())
                {
                    return corrupt(L"the file is cut off in the middle of the image data");
                }
                append(out, data, pos, scan_end);
                pos = scan_end;
            }
        }

        if (removed == 0)
        {
            return fix_result{fix_status::already_ok, {}, {}};
        }
        return fix_result{fix_status::needs_fix, std::move(out), {}};
    }

    void show_message(const std::wstring &title, const std::wstring &message)
    {
        if (is_console())
        {
            return;
        }
        ::MessageBoxW(nullptr, message.c_str(), title.c_str(), MB_OK | MB_ICONINFORMATION);
    }

    void print(const std::wstring &text)
    {
        HANDLE out = ::GetStdHandle(STD_OUTPUT_HANDLE);
        if (out == nullptr || out == INVALID_HANDLE_VALUE)
        {
            return;
        }

        DWORD written = 0;
        DWORD mode = 0;
        // WriteConsoleW fails when output is redirected to a file or pipe; write UTF-8 there.
        if (::GetConsoleMode(out, &mode))
        {
            ::WriteConsoleW(out, text.c_str(), static_cast<DWORD>(text.size()), &written, nullptr);
        }
        else
        {
            std::string utf8 = to_utf8(text);
            ::WriteFile(out, utf8.data(), static_cast<DWORD>(utf8.size()), &written, nullptr);
        }
    }

    void print_help()
    {
        print(L"Wazzapp - Fix WhatsApp JPEG images for Photoshop\n\n"
              L"Usage:\n"
              L"\tWazzapp im1.jpg [im2.jpeg ...]\n"
              L"\tWazzapp directory\n");
    }

    std::wstring convert_all(int argc, wchar_t *argv[])
    {
        converted_info ci{};
        if (argc == 1 && is_dir(argv[0]))
        {
            ci = convert_dir(argv[0]);
        }
        else
        {
            ci = convert_files(argc, argv);
        }

        std::wostringstream oss;
        oss << L"Converted " << ci.converted << L"/" << ci.total << L" files";
        auto message = oss.str();
        print(message + L"\n");
        return message;
    }

    std::string to_utf8(const std::wstring &text)
    {
        if (text.empty())
        {
            return {};
        }
        int length = static_cast<int>(text.size());
        int size = ::WideCharToMultiByte(CP_UTF8, 0, text.c_str(), length, nullptr, 0, nullptr, nullptr);
        std::string result(static_cast<size_t>(size), '\0');
        ::WideCharToMultiByte(CP_UTF8, 0, text.c_str(), length, result.data(), size, nullptr, nullptr);
        return result;
    }

    bool is_dir(const std::filesystem::path &path)
    {
        return std::filesystem::exists(path) && std::filesystem::is_directory(path);
    }

    bool is_file(const std::filesystem::path &path)
    {
        return std::filesystem::exists(path) && std::filesystem::is_regular_file(path);
    }

    namespace
    {
        // Right after a download, the browser, antivirus or Explorer's thumbnail
        // generator often still has the file open for a moment.
        constexpr int max_attempts = 5;
        constexpr DWORD retry_delay_ms = 250;

        constexpr std::uint64_t max_file_size = 256ull * 1024 * 1024;

        class file_handle
        {
        public:
            explicit file_handle(HANDLE handle) : handle_(handle) {}
            ~file_handle() { close(); }
            file_handle(const file_handle &) = delete;
            file_handle &operator=(const file_handle &) = delete;

            HANDLE get() const { return handle_; }
            bool is_open() const { return handle_ != INVALID_HANDLE_VALUE; }
            void close()
            {
                if (is_open())
                {
                    ::CloseHandle(handle_);
                    handle_ = INVALID_HANDLE_VALUE;
                }
            }

        private:
            HANDLE handle_;
        };

        bool is_in_use_error(DWORD error)
        {
            return error == ERROR_SHARING_VIOLATION || error == ERROR_LOCK_VIOLATION ||
                   error == ERROR_UNABLE_TO_REMOVE_REPLACED;
        }

        std::wstring describe_error(DWORD error)
        {
            if (is_in_use_error(error))
            {
                return L"the file is in use by another program";
            }
            switch (error)
            {
            case ERROR_ACCESS_DENIED:
                return L"access denied";
            case ERROR_FILE_NOT_FOUND:
            case ERROR_PATH_NOT_FOUND:
                return L"the file was not found";
            case ERROR_DISK_FULL:
            case ERROR_HANDLE_DISK_FULL:
                return L"the disk is full";
            default:
                break;
            }

            wchar_t *buffer = nullptr;
            DWORD length = ::FormatMessageW(
                FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                nullptr, error, 0, reinterpret_cast<wchar_t *>(&buffer), 0, nullptr);
            if (length == 0)
            {
                return L"Windows error " + std::to_wstring(error);
            }
            std::wstring text(buffer, length);
            ::LocalFree(buffer);
            while (!text.empty() && (text.back() == L'\n' || text.back() == L'\r' || text.back() == L'.'))
            {
                text.pop_back();
            }
            return text;
        }

        HANDLE open_with_retry(const std::filesystem::path &path, DWORD access, DWORD share)
        {
            HANDLE handle = INVALID_HANDLE_VALUE;
            for (int attempt = 1; attempt <= max_attempts; attempt++)
            {
                handle = ::CreateFileW(path.c_str(), access, share, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
                if (handle != INVALID_HANDLE_VALUE || !is_in_use_error(::GetLastError()) || attempt == max_attempts)
                {
                    break;
                }
                ::Sleep(retry_delay_ms);
            }
            return handle;
        }

        std::wstring write_temp_file(const std::filesystem::path &temp_path, const std::vector<std::uint8_t> &data)
        {
            file_handle file(::CreateFileW(temp_path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                           FILE_ATTRIBUTE_NORMAL, nullptr));
            if (!file.is_open())
            {
                return describe_error(::GetLastError());
            }

            DWORD written = 0;
            if (!::WriteFile(file.get(), data.data(), static_cast<DWORD>(data.size()), &written, nullptr))
            {
                return describe_error(::GetLastError());
            }
            if (written != data.size())
            {
                return L"the fixed file could not be written completely";
            }
            // The data must be on disk before the original is replaced, or a power
            // loss right after the replace could leave an empty file.
            if (!::FlushFileBuffers(file.get()))
            {
                return describe_error(::GetLastError());
            }
            return {};
        }

        // Must run after ReplaceFileW: it takes the modified time from the new
        // file, and copying the original's alternate data streams (such as
        // Zone.Identifier) changes the times again.
        std::wstring restore_file_times(const std::filesystem::path &path, const file_info &info)
        {
            file_handle file(open_with_retry(path, FILE_WRITE_ATTRIBUTES,
                                             FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE));
            if (!file.is_open() || !::SetFileTime(file.get(), &info.created, &info.accessed, &info.written))
            {
                return L"the image was fixed, but its original dates could not be restored (" +
                       describe_error(::GetLastError()) + L")";
            }
            return {};
        }

        // ERROR_UNABLE_TO_MOVE_REPLACEMENT means the original is already gone but the
        // temporary file couldn't take its name. The temporary file now holds the
        // only copy of the image, so it must not be deleted.
        std::wstring finish_interrupted_replace(const std::filesystem::path &path, const std::filesystem::path &temp_path)
        {
            if (::MoveFileExW(temp_path.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            {
                return {};
            }
            return L"the fixed image was saved as \"" + temp_path.filename().wstring() +
                   L"\" but could not be renamed back";
        }
    }

    std::wstring read_file(const std::filesystem::path &path, std::vector<std::uint8_t> &data, file_info &info)
    {
        file_handle file(open_with_retry(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE));
        if (!file.is_open())
        {
            return describe_error(::GetLastError());
        }

        // Taken before reading, because reading can update the last-access time.
        BY_HANDLE_FILE_INFORMATION details{};
        if (!::GetFileInformationByHandle(file.get(), &details))
        {
            return describe_error(::GetLastError());
        }
        info.attributes = details.dwFileAttributes;
        info.created = details.ftCreationTime;
        info.accessed = details.ftLastAccessTime;
        info.written = details.ftLastWriteTime;

        std::uint64_t size = (std::uint64_t{details.nFileSizeHigh} << 32) | details.nFileSizeLow;
        if (size > max_file_size)
        {
            return L"the file is too large";
        }

        data.resize(static_cast<std::size_t>(size));
        DWORD read = 0;
        if (!::ReadFile(file.get(), data.data(), static_cast<DWORD>(size), &read, nullptr))
        {
            return describe_error(::GetLastError());
        }
        if (read != size)
        {
            return L"the file could not be read completely";
        }
        return {};
    }

    // The original is never written to directly. If anything fails before the
    // final ReplaceFileW, the original is still untouched.
    std::wstring replace_file_contents(const std::filesystem::path &path, const std::vector<std::uint8_t> &data,
                                       const file_info &info)
    {
        std::filesystem::path temp_path = path;
        temp_path += L".wazzapp-tmp";

        std::wstring error = write_temp_file(temp_path, data);
        if (!error.empty())
        {
            ::DeleteFileW(temp_path.c_str());
            return error;
        }

        // ReplaceFileW (unlike a plain rename) keeps the original's attributes,
        // permissions and alternate data streams, such as the "downloaded from
        // the internet" mark.
        for (int attempt = 1;; attempt++)
        {
            if (::ReplaceFileW(path.c_str(), temp_path.c_str(), nullptr, 0, nullptr, nullptr))
            {
                return restore_file_times(path, info);
            }
            DWORD replace_error = ::GetLastError();
            if (replace_error == ERROR_UNABLE_TO_MOVE_REPLACEMENT)
            {
                error = finish_interrupted_replace(path, temp_path);
                return error.empty() ? restore_file_times(path, info) : error;
            }
            if (!is_in_use_error(replace_error) || attempt == max_attempts)
            {
                ::DeleteFileW(temp_path.c_str());
                return describe_error(replace_error);
            }
            ::Sleep(retry_delay_ms);
        }
    }

    int convert_single_file(const std::filesystem::path &path)
    {
        std::vector<std::uint8_t> data;
        file_info info;
        if (!read_file(path, data, info).empty())
        {
            return 0;
        }

        fix_result result = fix_jpeg(data);
        if (result.status == fix_status::already_ok)
        {
            return 1;
        }
        if (result.status != fix_status::needs_fix)
        {
            return 0;
        }
        if (info.attributes & FILE_ATTRIBUTE_READONLY)
        {
            return 0;
        }
        return replace_file_contents(path, result.output, info).empty() ? 1 : 0;
    }

    converted_info convert_dir(const std::filesystem::path &path)
    {
        converted_info ci{};
        for (const auto &entry : std::filesystem::recursive_directory_iterator(path))
        {
            if (is_file(entry.path()))
            {
                ci.total++;
                ci.converted += convert_single_file(entry.path());
            }
        }

        return ci;
    }

    converted_info convert_files(int argc, wchar_t *argv[])
    {
        converted_info ci{};
        for (int i = 0; i < argc; i++)
        {
            if (is_file(argv[i]))
            {
                ci.total++;
                ci.converted += convert_single_file(argv[i]);
            }
        }

        return ci;
    }

    bool is_console()
    {
        DWORD processList[1];
        return GetConsoleProcessList(processList, 1) > 1;
    }
}
