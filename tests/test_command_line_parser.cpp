#include "command_line_parser.hpp"

#include <gtest/gtest.h>

#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace
{
    ParseResult parse_arguments(const std::vector<std::string> &arguments,
                                CliOptions &options,
                                std::ostringstream &out,
                                std::ostringstream &err)
    {
        std::vector<char *> argv;
        argv.reserve(arguments.size());
        for (const auto &argument : arguments)
        {
            argv.push_back(const_cast<char *>(argument.c_str()));
        }

        CommandLineParser parser;
        return parser.parse(static_cast<int>(argv.size()), argv.data(), options, out, err);
    }
} // namespace

// T1 — CLI defaults and help
TEST(CommandLineParserTest, DefaultsToAnalysisWithDocumentedValues)
{
    CliOptions options;
    std::ostringstream out;
    std::ostringstream err;

    ASSERT_EQ(parse_arguments({"crawler"}, options, out, err), ParseResult::Success);
    EXPECT_EQ(options.mode, ProgramMode::Analyze);
    EXPECT_EQ(options.crawl_options.query, "stars:>0");
    EXPECT_EQ(options.crawl_options.count, 100U);
    EXPECT_EQ(options.analysis_options.dataset_path, "repositories.json");
    EXPECT_EQ(options.analysis_options.min_stars, 0U);
    EXPECT_TRUE(options.analysis_options.language.empty());
    EXPECT_EQ(options.analysis_options.sort_key, "stars");
    EXPECT_EQ(options.analysis_options.top_n, 10U);
    EXPECT_EQ(options.analysis_options.export_path, "selected.json");
    EXPECT_EQ(options.analysis_options.export_format, "json");
    EXPECT_TRUE(out.str().empty());
    EXPECT_TRUE(err.str().empty());
}

TEST(CommandLineParserTest, HelpIsReportedWithoutSelectingAWorkflow)
{
    CliOptions options;
    std::ostringstream out;
    std::ostringstream err;

    EXPECT_EQ(parse_arguments({"crawler", "--help"}, options, out, err),
              ParseResult::HelpRequested);
    EXPECT_EQ(options.mode, ProgramMode::Analyze);
    EXPECT_NE(out.str().find("Usage: crawler"), std::string::npos);
    EXPECT_TRUE(err.str().empty());
}

// T2 — CLI validation
TEST(CommandLineParserTest, AcceptsCountBoundaries)
{
    for (const auto &[value, expected] :
         std::vector<std::pair<std::string, std::size_t>>{{"1", 1}, {"100", 100}})
    {
        CliOptions options;
        std::ostringstream out;
        std::ostringstream err;
        EXPECT_EQ(parse_arguments({"crawler", "--count", value}, options, out, err),
                  ParseResult::Success);
        EXPECT_EQ(options.crawl_options.count, expected);
    }
}

TEST(CommandLineParserTest, RejectsInvalidAndIncompleteArgumentsWithDiagnostics)
{
    const std::vector<std::vector<std::string>> invalid_arguments{
        {"crawler", "--count", "0"},
        {"crawler", "--count", "101"},
        {"crawler", "--count", "not-a-number"},
        {"crawler", "--sort", "name"},
        {"crawler", "--unknown"},
        {"crawler", "--dataset"}};

    for (const auto &arguments : invalid_arguments)
    {
        CliOptions options;
        std::ostringstream out;
        std::ostringstream err;
        EXPECT_EQ(parse_arguments(arguments, options, out, err), ParseResult::Error)
            << "input: " << arguments.back();
        EXPECT_FALSE(err.str().empty()) << "input: " << arguments.back();
    }
}

TEST(CommandLineParserTest, ExplicitFormatTakesPrecedenceOverExportExtension)
{
    CliOptions options;
    std::ostringstream out;
    std::ostringstream err;

    EXPECT_EQ(parse_arguments({"crawler", "--format", "json", "--export", "out.csv"},
                              options, out, err),
              ParseResult::Success);
    EXPECT_EQ(options.analysis_options.export_format, "json");
}
