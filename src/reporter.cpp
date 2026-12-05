#include "reporter.hpp"

#include <format>
#include <ostream>
#include <string>
#include <vector>

void Reporter::print_report(const std::vector<Repository> &selected,
                            std::size_t total_loaded,
                            const AnalysisOptions &options,
                            std::ostream &out) const
{
    out << std::format("Dataset: {}\n", options.dataset_path)
        << std::format("Repositories loaded: {}\n", total_loaded)
        << std::format("Filter: stars >= {}\n", options.min_stars)
        << std::format("Language: {}\n", options.language.empty() ? "any" : options.language)
        << std::format("Sort: {} (descending)\n", options.sort_key)
        << std::format("Top N: {}\n\n", options.top_n);

    out << std::format("{:<36}{:>8}   {:>8}   {:<12}{}\n",
                       "OWNER/NAME", "STARS", "FORKS", "LANGUAGE", "UPDATED");

    for (const auto &repo : selected)
    {
        std::string full_name = repo.owner + "/" + repo.name;
        if (full_name.size() > 34)
        {
            full_name = full_name.substr(0, 31) + "...";
        }

        const std::string language = repo.language.empty() ? "-" : repo.language;

        out << std::format("{:<36}{:>8}   {:>8}   {:<12}{}\n",
                           full_name, repo.stars, repo.forks, language, repo.updated_at);
    }

    out << std::format("\nSelected repositories: {}\n", selected.size())
        << std::format("Exported to: {}\n", options.export_path);
}

void Reporter::print_crawl_results(const std::vector<Repository> &repositories,
                                   std::ostream &out) const
{
    for (std::size_t index = 0; index < repositories.size(); ++index)
    {
        const auto &repository = repositories[index];
        out << "\nRepository " << index + 1 << '/' << repositories.size() << '\n'
            << "  Owner/name: " << repository.owner << '/' << repository.name << '\n'
            << "  Description: " << repository.description << '\n'
            << "  Stars: " << repository.stars << '\n'
            << "  Forks: " << repository.forks << '\n'
            << "  Language: " << repository.language << '\n'
            << "  Size: " << repository.size << " KB\n"
            << "  Updated: " << repository.updated_at << '\n'
            << "  URL: " << repository.url << '\n';
    }
}
