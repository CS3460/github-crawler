#include "command_line_parser.hpp"

#include <charconv>
#include <cstdint>
#include <string>
#include <system_error>

void CommandLineParser::print_usage(const char *program, std::ostream &out)
{
    out << "Usage: " << program << " [OPTIONS]\n\n"
        << "Milestone 2 Analysis Options (Default Mode):\n"
        << "  -d, --dataset <PATH>       Path to JSON dataset (default: 'repositories.json')\n"
        << "  -s, --min-stars <COUNT>    Filter repositories with minimum stars (default: 0)\n"
        << "  -l, --language <LANG>      Filter repositories by programming language\n"
        << "  -k, --sort <KEY>           Sort key: stars, forks, updated (default: 'stars')\n"
        << "  -n, --top <N>              Number of top repositories to select (default: 10)\n"
        << "  -o, --export <PATH>        Export selected repositories to file (default: 'selected.json')\n"
        << "  -f, --format <json|csv>    Export format: json or csv (default: auto from extension)\n\n"
        << "Milestone 1 Crawler Options:\n"
        << "  --crawl                    Fetch repositories from GitHub API\n"
        << "  -q, --query <QUERY>        GitHub search query (default: 'stars:>0')\n"
        << "  -c, --count <1-100>        Number of repositories to fetch (default: 100)\n\n"
        << "General Options:\n"
        << "  -h, --help                 Show this help message and exit\n";
}

ParseResult CommandLineParser::parse(int argc,
                                     char *argv[],
                                     CliOptions &options,
                                     std::ostream &out,
                                     std::ostream &err) const
{
    options = CliOptions{};
    bool format_is_explicit = false;

    for (int index = 1; index < argc; ++index)
    {
        const std::string argument = argv[index];
        if (argument == "--help" || argument == "-h")
        {
            print_usage(argv[0], out);
            return ParseResult::HelpRequested;
        }

        const auto missing_value = [&]
        {
            if (index + 1 >= argc || std::string(argv[index + 1]).starts_with("-"))
            {
                err << "Missing value for option: " << argument << '\n';
                return true;
            }
            return false;
        };

        if (argument == "--crawl")
        {
            options.mode = ProgramMode::Crawl;
        }
        else if (argument == "--query" || argument == "-q")
        {
            if (missing_value())
            {
                print_usage(argv[0], out);
                return ParseResult::Error;
            }
            options.mode = ProgramMode::Crawl;
            options.crawl_options.query = argv[++index];
        }
        else if (argument == "--count" || argument == "-c")
        {
            if (missing_value())
            {
                print_usage(argv[0], out);
                return ParseResult::Error;
            }
            options.mode = ProgramMode::Crawl;
            const std::string value = argv[++index];
            std::size_t count = 0;
            const auto parsed = std::from_chars(value.data(), value.data() + value.size(), count);
            if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() ||
                count == 0 || count > 100)
            {
                err << "Count must be an integer from 1 to 100.\n";
                return ParseResult::Error;
            }
            options.crawl_options.count = count;
        }
        else if (argument == "--dataset" || argument == "-d")
        {
            if (missing_value())
            {
                print_usage(argv[0], out);
                return ParseResult::Error;
            }
            options.analysis_options.dataset_path = argv[++index];
        }
        else if (argument == "--min-stars" || argument == "-s")
        {
            if (missing_value())
            {
                print_usage(argv[0], out);
                return ParseResult::Error;
            }
            const std::string value = argv[++index];
            std::uint64_t min_stars = 0;
            const auto parsed = std::from_chars(value.data(), value.data() + value.size(), min_stars);
            if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size())
            {
                err << "min-stars must be a non-negative integer.\n";
                return ParseResult::Error;
            }
            options.analysis_options.min_stars = min_stars;
        }
        else if (argument == "--language" || argument == "-l")
        {
            if (missing_value())
            {
                print_usage(argv[0], out);
                return ParseResult::Error;
            }
            options.analysis_options.language = argv[++index];
        }
        else if (argument == "--sort" || argument == "-k")
        {
            if (missing_value())
            {
                print_usage(argv[0], out);
                return ParseResult::Error;
            }
            const std::string key = argv[++index];
            if (key != "stars" && key != "forks" && key != "updated")
            {
                err << "Sort key must be one of: 'stars', 'forks', 'updated'.\n";
                return ParseResult::Error;
            }
            options.analysis_options.sort_key = key;
        }
        else if (argument == "--top" || argument == "-n")
        {
            if (missing_value())
            {
                print_usage(argv[0], out);
                return ParseResult::Error;
            }
            const std::string value = argv[++index];
            std::size_t top_n = 0;
            const auto parsed = std::from_chars(value.data(), value.data() + value.size(), top_n);
            if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size())
            {
                err << "top must be a non-negative integer.\n";
                return ParseResult::Error;
            }
            options.analysis_options.top_n = top_n;
        }
        else if (argument == "--export" || argument == "-o")
        {
            if (missing_value())
            {
                print_usage(argv[0], out);
                return ParseResult::Error;
            }
            options.analysis_options.export_path = argv[++index];
            if (!format_is_explicit)
            {
                if (options.analysis_options.export_path.ends_with(".csv"))
                {
                    options.analysis_options.export_format = "csv";
                }
                else if (options.analysis_options.export_path.ends_with(".json"))
                {
                    options.analysis_options.export_format = "json";
                }
            }
        }
        else if (argument == "--format" || argument == "-f")
        {
            if (missing_value())
            {
                print_usage(argv[0], out);
                return ParseResult::Error;
            }
            const std::string format = argv[++index];
            if (format != "json" && format != "csv")
            {
                err << "Export format must be either 'json' or 'csv'.\n";
                return ParseResult::Error;
            }
            options.analysis_options.export_format = format;
            format_is_explicit = true;
        }
        else if (argument.starts_with("-"))
        {
            err << "Unknown or incomplete argument: " << argument << '\n';
            print_usage(argv[0], out);
            return ParseResult::Error;
        }
        else if (options.mode == ProgramMode::Crawl)
        {
            options.crawl_options.query = argument;
        }
        else
        {
            options.analysis_options.dataset_path = argument;
        }
    }

    if (options.mode == ProgramMode::Crawl && options.crawl_options.query.empty())
    {
        err << "Search query cannot be empty.\n";
        return ParseResult::Error;
    }

    return ParseResult::Success;
}
