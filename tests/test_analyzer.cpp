#include "analyzer.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <format>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace
{
    Repository make_repo(std::string owner, std::string name, std::uint64_t stars,
                         std::uint64_t forks, std::string language, std::string updated_at)
    {
        Repository r;
        r.owner = std::move(owner);
        r.name = std::move(name);
        r.stars = stars;
        r.forks = forks;
        r.language = std::move(language);
        r.updated_at = std::move(updated_at);
        return r;
    }
} // namespace

TEST(AnalyzerTest, FilterMinStars)
{
    const std::vector repos = {
        make_repo("a", "r1", 50, 10, "C++", "2026-01-01T00:00:00Z"),
        make_repo("b", "r2", 150, 20, "C++", "2026-01-02T00:00:00Z"),
        make_repo("c", "r3", 300, 30, "Python", "2026-01-03T00:00:00Z"),
    };

    AnalysisOptions options;
    options.min_stars = 100;

    const auto filtered = filter_repositories(repos, options);
    ASSERT_EQ(filtered.size(), 2U);
    EXPECT_EQ(filtered[0].stars, 150U);
    EXPECT_EQ(filtered[1].stars, 300U);
}

TEST(AnalyzerTest, FilterLanguageCaseInsensitiveAndEmpty)
{
    const std::vector repos = {
        make_repo("a", "r1", 100, 10, "C++", "2026-01-01T00:00:00Z"),
        make_repo("b", "r2", 200, 20, "Python", "2026-01-02T00:00:00Z"),
        make_repo("c", "r3", 300, 30, "Rust", "2026-01-03T00:00:00Z"),
    };

    AnalysisOptions options1;
    options1.language = "c++";
    const auto filtered1 = filter_repositories(repos, options1);
    ASSERT_EQ(filtered1.size(), 1U);
    EXPECT_EQ(filtered1[0].name, "r1");

    AnalysisOptions options2;
    options2.language = "PYTHON";
    const auto filtered2 = filter_repositories(repos, options2);
    ASSERT_EQ(filtered2.size(), 1U);
    EXPECT_EQ(filtered2[0].name, "r2");

    AnalysisOptions options3;
    options3.language = "";
    const auto filtered3 = filter_repositories(repos, options3);
    EXPECT_EQ(filtered3.size(), 3U);
}

TEST(AnalyzerTest, SortStarsWithTieBreaker)
{
    std::vector repos = {
        make_repo("zeta", "b", 100, 10, "C++", "2026-01-01T00:00:00Z"),
        make_repo("alpha", "b", 100, 10, "C++", "2026-01-01T00:00:00Z"),
        make_repo("alpha", "a", 100, 10, "C++", "2026-01-01T00:00:00Z"),
        make_repo("beta", "top", 500, 10, "C++", "2026-01-01T00:00:00Z"),
    };

    sort_repositories(repos, "stars");

    ASSERT_EQ(repos.size(), 4U);
    EXPECT_EQ(repos[0].name, "top");
    EXPECT_EQ(repos[0].stars, 500U);
    EXPECT_EQ(repos[1].owner, "alpha");
    EXPECT_EQ(repos[1].name, "a");
    EXPECT_EQ(repos[2].owner, "alpha");
    EXPECT_EQ(repos[2].name, "b");
    EXPECT_EQ(repos[3].owner, "zeta");
    EXPECT_EQ(repos[3].name, "b");
}

TEST(AnalyzerTest, SortForksWithTieBreaker)
{
    std::vector repos = {
        make_repo("b", "r1", 10, 50, "C++", "2026-01-01T00:00:00Z"),
        make_repo("a", "r1", 10, 50, "C++", "2026-01-01T00:00:00Z"),
        make_repo("c", "top", 10, 200, "C++", "2026-01-01T00:00:00Z"),
    };

    sort_repositories(repos, "forks");

    ASSERT_EQ(repos.size(), 3U);
    EXPECT_EQ(repos[0].name, "top");
    EXPECT_EQ(repos[0].forks, 200U);
    EXPECT_EQ(repos[1].owner, "a");
    EXPECT_EQ(repos[2].owner, "b");
}

TEST(AnalyzerTest, SortUpdatedWithTieBreaker)
{
    std::vector repos = {
        make_repo("a", "older", 10, 10, "C++", "2026-01-01T00:00:00Z"),
        make_repo("a", "newer", 10, 10, "C++", "2026-09-30T12:00:00Z"),
        make_repo("b", "same_time", 10, 10, "C++", "2026-09-30T12:00:00Z"),
    };

    sort_repositories(repos, "updated");

    ASSERT_EQ(repos.size(), 3U);
    EXPECT_EQ(repos[0].name, "newer");
    EXPECT_EQ(repos[0].owner, "a");
    EXPECT_EQ(repos[1].name, "same_time");
    EXPECT_EQ(repos[1].owner, "b");
    EXPECT_EQ(repos[2].name, "older");
}

TEST(AnalyzerTest, TopNTruncation)
{
    std::vector<Repository> repos;
    for (std::size_t i = 1; i <= 20; ++i)
    {
        repos.push_back(make_repo("owner", std::format("repo{}", i), i * 10, i, "C++", "2026-01-01T00:00:00Z"));
    }

    AnalysisOptions options;
    options.top_n = 5;

    const auto result = analyze_repositories(repos, options);
    ASSERT_EQ(result.size(), 5U);
    EXPECT_EQ(result[0].stars, 200U);
}

TEST(AnalyzerTest, TopNFewerThanN)
{
    const std::vector repos = {
        make_repo("a", "r1", 10, 10, "C++", "2026-01-01T00:00:00Z"),
        make_repo("b", "r2", 20, 20, "C++", "2026-01-02T00:00:00Z"),
    };

    AnalysisOptions options;
    options.top_n = 10;

    const auto result = analyze_repositories(repos, options);
    EXPECT_EQ(result.size(), 2U);
}

TEST(AnalyzerTest, InvalidSortKeyThrows)
{
    std::vector<Repository> repos;
    EXPECT_THROW(sort_repositories(repos, "invalid_key"), std::invalid_argument);
}
