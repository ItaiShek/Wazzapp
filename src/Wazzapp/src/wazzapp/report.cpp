#include "wazzapp.h"
#include "wazzapp_.h"

namespace wazzapp
{
    namespace
    {
        // More lines than this make the message box taller than the screen.
        constexpr std::size_t max_failures_in_dialog = 15;

        struct failure
        {
            std::wstring console_name; // full path
            std::wstring dialog_name;  // file name only, to keep the box narrow
            std::wstring reason;
        };

        struct counts
        {
            int fixed = 0;
            int already_ok = 0;
            int skipped = 0;
            int failed_files = 0;
        };

        file_result make_failure(const std::filesystem::path &path, const std::wstring &reason)
        {
            return {path, outcome::failed, reason};
        }

        std::wstring count_text(int count, const std::wstring &one, const std::wstring &many)
        {
            return std::to_wstring(count) + L" " + (count == 1 ? one : many);
        }

        std::wstring summary_line(const counts &c, std::size_t failure_count)
        {
            int jpeg_total = c.fixed + c.already_ok + c.failed_files;
            std::wstring text;
            if (jpeg_total == 0)
            {
                text = L"No JPEG files found.";
            }
            else
            {
                text = L"Fixed " + std::to_wstring(c.fixed) + L" of " +
                       count_text(jpeg_total, L"JPEG file", L"JPEG files") + L".";
            }
            if (c.already_ok > 0)
            {
                text += L" " + std::to_wstring(c.already_ok) + L" already OK.";
            }
            if (c.skipped > 0)
            {
                text += L" Skipped " + count_text(c.skipped, L"file that is not a JPEG", L"files that are not JPEGs") + L".";
            }
            if (failure_count > 0)
            {
                text += L" " + std::to_wstring(failure_count) + L" failed.";
            }
            return text;
        }

        std::wstring dialog_failure_list(const std::vector<failure> &failures)
        {
            std::wstring text = L"\n\nFailed:";
            for (std::size_t i = 0; i < failures.size() && i < max_failures_in_dialog; i++)
            {
                text += L"\n- " + failures[i].dialog_name + L": " + failures[i].reason;
            }
            if (failures.size() > max_failures_in_dialog)
            {
                std::size_t more = failures.size() - max_failures_in_dialog;
                text += L"\n...and " + std::to_wstring(more) +
                        L" more. Run Wazzapp from a terminal to see the full list.";
            }
            return text;
        }

        run_report build_report(const std::vector<file_result> &results, const std::vector<problem> &problems)
        {
            counts c;
            std::vector<failure> failures;
            std::wstring console;

            for (const file_result &r : results)
            {
                std::wstring path = r.path.wstring();
                switch (r.result)
                {
                case outcome::fixed:
                    c.fixed++;
                    console += L"Fixed:    " + path + L"\n";
                    break;
                case outcome::already_ok:
                    c.already_ok++;
                    break;
                case outcome::skipped:
                    c.skipped++;
                    console += L"Skipped:  " + path + L" (" + r.reason + L")\n";
                    break;
                case outcome::failed:
                    c.failed_files++;
                    failures.push_back({path, r.path.filename().wstring(), r.reason});
                    break;
                }
            }
            // Problems with the given paths (missing, unreadable folders) are
            // failures too, but they aren't JPEG files, so they don't count in the total.
            for (const problem &p : problems)
            {
                failures.push_back({p.path.wstring(), p.path.wstring(), p.reason});
            }
            for (const failure &f : failures)
            {
                console += L"Failed:   " + f.console_name + L": " + f.reason + L"\n";
            }

            std::wstring summary = summary_line(c, failures.size());
            run_report report;
            report.any_failed = !failures.empty();
            report.console_text = console + (console.empty() ? L"" : L"\n") + summary + L"\n";
            report.dialog_text = summary + (failures.empty() ? L"" : dialog_failure_list(failures));
            return report;
        }
    }

    file_result convert_single_file(const target &file)
    {
        std::vector<std::uint8_t> data;
        file_info info;
        std::wstring error = read_file(file.path, data, info);
        if (!error.empty())
        {
            return make_failure(file.path, error);
        }

        fix_result fix = fix_jpeg(data);
        switch (fix.status)
        {
        case fix_status::already_ok:
            return {file.path, outcome::already_ok, {}};
        case fix_status::not_jpeg:
            if (file.named_directly)
            {
                return {file.path, outcome::skipped, L"not a JPEG"};
            }
            return make_failure(file.path, L"not a valid JPEG, despite its name");
        case fix_status::corrupt:
            return make_failure(file.path, L"damaged JPEG, left unchanged: " + fix.reason);
        case fix_status::needs_fix:
            break;
        }

        if (info.attributes & FILE_ATTRIBUTE_READONLY)
        {
            return make_failure(file.path, L"the file is read-only");
        }
        error = replace_file_contents(file.path, fix.output, info);
        if (!error.empty())
        {
            return make_failure(file.path, error);
        }
        return {file.path, outcome::fixed, {}};
    }

    run_report convert_all(const options &opts)
    {
        target_list targets = collect_targets(opts);
        std::vector<file_result> results;
        results.reserve(targets.files.size());
        for (const target &file : targets.files)
        {
            results.push_back(convert_single_file(file));
        }
        return build_report(results, targets.problems);
    }
}
