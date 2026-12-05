#pragma once

#include "repository.hpp"

#include <cstddef>
#include <iostream>
#include <ostream>
#include <vector>

// Formats and displays repository crawl and analysis reports.
class Reporter
{
public:
    void print_report(const std::vector<Repository> &selected,
                      std::size_t total_loaded,
                      const AnalysisOptions &options,
                      std::ostream &out = std::cout) const;

    void print_crawl_results(const std::vector<Repository> &repositories,
                             std::ostream &out = std::cout) const;
};
