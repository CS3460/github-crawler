#pragma once

#include "repository.hpp"

#include <string_view>
#include <vector>

// Filters, deterministically sorts, and truncates repository collections.
class RepositoryAnalyzer
{
public:
    std::vector<Repository> analyze(const std::vector<Repository> &repositories,
                                    const AnalysisOptions &options) const;

    std::vector<Repository> filter(const std::vector<Repository> &repositories,
                                   const AnalysisOptions &options) const;

    void sort(std::vector<Repository> &repositories,
              std::string_view sort_key) const;

private:
    static bool matches_filters(const Repository &repo,
                                const AnalysisOptions &options);
    static bool compare_owner_and_name(const Repository &a, const Repository &b);
    static bool compare_by_stars(const Repository &a, const Repository &b);
    static bool compare_by_forks(const Repository &a, const Repository &b);
    static bool compare_by_updated(const Repository &a, const Repository &b);
};
