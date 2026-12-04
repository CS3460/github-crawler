#pragma once

#include "repository.hpp"

#include <iostream>
#include <ostream>

enum class ProgramMode
{
    Analyze,
    Crawl
};

struct CliOptions
{
    ProgramMode mode{ProgramMode::Analyze};
    SearchOptions crawl_options;
    AnalysisOptions analysis_options;
};

enum class ParseResult
{
    Success,
    HelpRequested,
    Error
};

class CommandLineParser
{
public:
    ParseResult parse(int argc,
                      char *argv[],
                      CliOptions &options,
                      std::ostream &out = std::cout,
                      std::ostream &err = std::cerr) const;

private:
    static void print_usage(const char *program, std::ostream &out);
};
