#include "data_loader.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace
{
    struct TempFile
    {
        std::filesystem::path path;

        explicit TempFile(const std::string &filename)
            : path(std::filesystem::temp_directory_path() / filename)
        {
        }

        ~TempFile()
        {
            std::error_code ec;
            std::filesystem::remove(path, ec);
        }
    };
} // namespace

TEST(DataLoaderTest, LoadNonexistentFileThrows)
{
    const auto missing = std::filesystem::temp_directory_path() / "nonexistent_file_12345.json";
    EXPECT_THROW(DataLoader::load_repositories(missing), std::runtime_error);
}

TEST(DataLoaderTest, LoadInvalidJsonThrows)
{
    TempFile temp("github_crawler_test_invalid.json");
    {
        std::ofstream out(temp.path);
        ASSERT_TRUE(out.is_open());
        out << "{ not valid json ";
    }

    EXPECT_THROW(DataLoader::load_repositories(temp.path), std::runtime_error);
}

TEST(DataLoaderTest, LoadNonArrayJsonThrows)
{
    TempFile temp("github_crawler_test_non_array.json");
    {
        std::ofstream out(temp.path);
        ASSERT_TRUE(out.is_open());
        out << R"({"error": "not an array"})";
    }

    EXPECT_THROW(DataLoader::load_repositories(temp.path), std::runtime_error);
}

TEST(DataLoaderTest, LoadValidSample)
{
    TempFile temp("github_crawler_test_sample.json");
    {
        std::ofstream out(temp.path);
        ASSERT_TRUE(out.is_open());
        out << R"([
            {
                "owner": "test-owner",
                "name": "test-repo",
                "description": "A sample description",
                "stars": 42,
                "forks": 10,
                "language": "C++",
                "size": 1024,
                "updated_at": "2026-09-30T10:00:00Z",
                "url": "https://github.com/test-owner/test-repo"
            }
        ])";
    }

    const auto repos = DataLoader::load_repositories(temp.path);
    ASSERT_EQ(repos.size(), 1U);
    EXPECT_EQ(repos[0].owner, "test-owner");
    EXPECT_EQ(repos[0].name, "test-repo");
    EXPECT_EQ(repos[0].description, "A sample description");
    EXPECT_EQ(repos[0].stars, 42U);
    EXPECT_EQ(repos[0].forks, 10U);
    EXPECT_EQ(repos[0].language, "C++");
    EXPECT_EQ(repos[0].size, 1024U);
    EXPECT_EQ(repos[0].updated_at, "2026-09-30T10:00:00Z");
    EXPECT_EQ(repos[0].url, "https://github.com/test-owner/test-repo");
}

TEST(DataLoaderTest, LoadM1Dataset)
{
    if (!std::filesystem::exists("repositories.json"))
    {
        GTEST_SKIP() << "repositories.json not found in working directory";
    }

    const auto repos = DataLoader::load_repositories("repositories.json");
    EXPECT_EQ(repos.size(), 100U);
    ASSERT_FALSE(repos.empty());
    EXPECT_FALSE(repos[0].owner.empty());
    EXPECT_FALSE(repos[0].name.empty());
    EXPECT_GT(repos[0].stars, 0U);
}
