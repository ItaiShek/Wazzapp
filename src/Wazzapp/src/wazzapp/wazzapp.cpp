#include <sstream>
#include <Windows.h>

// stb only takes char* paths. With *_WINDOWS_UTF8 it treats them as UTF-8 and
// opens them with the wide API; otherwise non-ANSI file names fail to open.
#define STBI_ONLY_JPEG
#define STBI_WINDOWS_UTF8
#define STB_IMAGE_IMPLEMENTATION
#define STBIW_WINDOWS_UTF8
#define STB_IMAGE_WRITE_IMPLEMENTATION
// stb's own code triggers C4100 and C4996 at /W4.
#pragma warning(push)
#pragma warning(disable : 4100 4996)
#include "stb_image.h"
#include "stb_image_write.h"
#pragma warning(pop)

#include "wazzapp.h"
#include "wazzapp_.h"

namespace wazzapp
{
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

    int convert_single_file(const std::filesystem::path &path)
    {
        if (is_jpeg(path) == false)
        {
            return 0;
        }

        std::string name = to_utf8(path.wstring());

        int width, height, channels;
        auto img = stbi_load(name.c_str(), &width, &height, &channels, 0);
        if (img == nullptr)
        {
            return 0;
        }

        auto success = stbi_write_jpg(name.c_str(), width, height, channels, img, 100);

        stbi_image_free(img);

        return success;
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

    bool is_jpeg(const std::filesystem::path &path)
    {
        std::string name = to_utf8(path.wstring());
        int width, height, channels;
        return stbi_info(name.c_str(), &width, &height, &channels);
    }

    bool is_console()
    {
        DWORD processList[1];
        return GetConsoleProcessList(processList, 1) > 1;
    }
}
