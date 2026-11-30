#include <fstream>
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

    bool read_file(const std::filesystem::path &path, std::vector<std::uint8_t> &data)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file)
        {
            return false;
        }
        data.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
        return !file.bad();
    }

    bool write_file(const std::filesystem::path &path, const std::vector<std::uint8_t> &data)
    {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        if (!file)
        {
            return false;
        }
        file.write(reinterpret_cast<const char *>(data.data()), static_cast<std::streamsize>(data.size()));
        return file.good();
    }

    int convert_single_file(const std::filesystem::path &path)
    {
        std::vector<std::uint8_t> data;
        if (!read_file(path, data))
        {
            return 0;
        }

        fix_result result = fix_jpeg(data);
        switch (result.status)
        {
        case fix_status::already_ok:
            return 1;
        case fix_status::needs_fix:
            return write_file(path, result.output) ? 1 : 0;
        default:
            return 0;
        }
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
