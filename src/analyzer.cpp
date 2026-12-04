#include "analyzer.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace
{
    bool equals_case_insensitive(std::string_view lhs, std::string_view rhs)
    {
        if (lhs.size() != rhs.size())
        {
            return false;
        }
        for (std::size_t i = 0; i < lhs.size(); ++i)
        {
            if (std::tolower(static_cast<unsigned char>(lhs[i])) !=
                std::tolower(static_cast<unsigned char>(rhs[i])))
            {
                return false;
            }
        }
        return true;
    }
} // namespace

bool RepositoryAnalyzer::compare_owner_and_name(const Repository &a, const Repository &b)
{
    if (a.owner != b.owner)
    {
        return a.owner < b.owner;
    }
    return a.name < b.name;
}

bool RepositoryAnalyzer::compare_by_stars(const Repository &a, const Repository &b)
{
    if (a.stars != b.stars)
    {
        return a.stars > b.stars;
    }
    return compare_owner_and_name(a, b);
}

bool RepositoryAnalyzer::compare_by_forks(const Repository &a, const Repository &b)
{
    if (a.forks != b.forks)
    {
        return a.forks > b.forks;
    }
    return compare_owner_and_name(a, b);
}

bool RepositoryAnalyzer::compare_by_updated(const Repository &a, const Repository &b)
{
    if (a.updated_at != b.updated_at)
    {
        return a.updated_at > b.updated_at;
    }
    return compare_owner_and_name(a, b);
}

bool RepositoryAnalyzer::matches_filters(const Repository &repo, const AnalysisOptions &options)
{
    if (repo.stars < options.min_stars)
    {
        return false;
    }
    if (!options.language.empty() && !equals_case_insensitive(repo.language, options.language))
    {
        return false;
    }
    return true;
}

std::vector<Repository> RepositoryAnalyzer::filter(const std::vector<Repository> &repositories,
                                                   const AnalysisOptions &options) const
{
    std::vector<Repository> result;
    for (const auto &repo : repositories)
    {
        if (matches_filters(repo, options))
        {
            result.push_back(repo);
        }
    }
    return result;
}

void RepositoryAnalyzer::sort(std::vector<Repository> &repositories,
                              std::string_view sort_key) const
{
    if (sort_key == "stars")
    {
        std::ranges::sort(repositories, compare_by_stars);
    }
    else if (sort_key == "forks")
    {
        std::ranges::sort(repositories, compare_by_forks);
    }
    else if (sort_key == "updated")
    {
        std::ranges::sort(repositories, compare_by_updated);
    }
    else
    {
        throw std::invalid_argument("Unknown sort key: " + std::string(sort_key));
    }
}

std::vector<Repository> RepositoryAnalyzer::analyze(const std::vector<Repository> &repositories,
                                                    const AnalysisOptions &options) const
{
    std::vector<Repository> selected = filter(repositories, options);
    sort(selected, options.sort_key);

    if (selected.size() > options.top_n)
    {
        selected.resize(options.top_n);
    }

    return selected;
}
