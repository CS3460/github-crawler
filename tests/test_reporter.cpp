#include "reporter.hpp"

#include <gtest/gtest.h>

#include <sstream>
#include <string>
#include <vector>

// T11 — Report content
TEST(ReporterTest, PrintReportIncludesSummaryFiltersAndRows)
{
    Repository repo1;
    repo1.owner = "cpp-org";
    repo1.name = "fast-parser";
    repo1.stars = 1500;
    repo1.forks = 120;
    repo1.language = "C++";
    repo1.updated_at = "2026-10-01T00:00:00Z";

    Repository repo2;
    repo2.owner = "very-long-organization-name";
    repo2.name = "extremely-long-repository-name";
    repo2.stars = 800;
    repo2.forks = 40;
    repo2.language = "";
    repo2.updated_at = "2026-09-15T12:00:00Z";

    AnalysisOptions options;
    options.dataset_path = "custom_dataset.json";
    options.min_stars = 500;
    options.language = "";
    options.sort_key = "stars";
    options.top_n = 5;
    options.export_path = "out.json";

    Reporter reporter;
    std::ostringstream out;
    reporter.print_report({repo1, repo2}, 42, options, out);

    const std::string output = out.str();
    EXPECT_NE(output.find("Dataset: custom_dataset.json"), std::string::npos);
    EXPECT_NE(output.find("Repositories loaded: 42"), std::string::npos);
    EXPECT_NE(output.find("Filter: stars >= 500"), std::string::npos);
    EXPECT_NE(output.find("Language: any"), std::string::npos);
    EXPECT_NE(output.find("Sort: stars (descending)"), std::string::npos);
    EXPECT_NE(output.find("Top N: 5"), std::string::npos);
    EXPECT_NE(output.find("cpp-org/fast-parser"), std::string::npos);
    EXPECT_NE(output.find("1500"), std::string::npos);
    EXPECT_NE(output.find("120"), std::string::npos);
    EXPECT_NE(output.find("2026-10-01T00:00:00Z"), std::string::npos);
    EXPECT_NE(output.find("..."), std::string::npos);
    EXPECT_NE(output.find("Selected repositories: 2"), std::string::npos);
    EXPECT_NE(output.find("Exported to: out.json"), std::string::npos);
}

TEST(ReporterTest, PrintCrawlResultsIncludesRepositoryFields)
{
    Repository repo;
    repo.owner = "octocat";
    repo.name = "hello";
    repo.description = "Demo repo";
    repo.stars = 10;
    repo.forks = 2;
    repo.language = "C++";
    repo.size = 512;
    repo.updated_at = "2026-10-01T00:00:00Z";
    repo.url = "https://github.com/octocat/hello";

    Reporter reporter;
    std::ostringstream out;
    reporter.print_crawl_results({repo}, out);

    const std::string output = out.str();
    EXPECT_NE(output.find("Repository 1/1"), std::string::npos);
    EXPECT_NE(output.find("octocat/hello"), std::string::npos);
    EXPECT_NE(output.find("Demo repo"), std::string::npos);
    EXPECT_NE(output.find("512 KB"), std::string::npos);
    EXPECT_NE(output.find("https://github.com/octocat/hello"), std::string::npos);
}
