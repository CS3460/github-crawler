#include "repository_store.hpp"

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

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

// T5 — Crawl persistence
TEST(RepositoryStoreTest, SaveAndReloadRoundTrip)
{
    TempFile temp("github_crawler_store_roundtrip.json");
    RepositoryStore store;

    Repository repo;
    repo.owner = "octocat";
    repo.name = "hello-world";
    repo.description = "Sample project";
    repo.stars = 123;
    repo.forks = 45;
    repo.language = "C++";
    repo.size = 2048;
    repo.updated_at = "2026-10-10T00:00:00Z";
    repo.url = "https://github.com/octocat/hello-world";

    ASSERT_TRUE(store.save({repo}, temp.path));

    std::ifstream in(temp.path);
    ASSERT_TRUE(in.is_open());
    nlohmann::json root;
    in >> root;
    ASSERT_TRUE(root.is_array());
    ASSERT_EQ(root.size(), 1U);
    EXPECT_EQ(root[0]["owner"], "octocat");
    EXPECT_EQ(root[0]["name"], "hello-world");
    EXPECT_EQ(root[0]["description"], "Sample project");
    EXPECT_EQ(root[0]["stars"], 123U);
    EXPECT_EQ(root[0]["forks"], 45U);
    EXPECT_EQ(root[0]["language"], "C++");
    EXPECT_EQ(root[0]["size"], 2048U);
    EXPECT_EQ(root[0]["updated_at"], "2026-10-10T00:00:00Z");
    EXPECT_EQ(root[0]["url"], "https://github.com/octocat/hello-world");

    const auto loaded = store.load(temp.path);
    ASSERT_EQ(loaded.size(), 1U);
    EXPECT_EQ(loaded[0].owner, repo.owner);
    EXPECT_EQ(loaded[0].name, repo.name);
    EXPECT_EQ(loaded[0].stars, repo.stars);
}

TEST(RepositoryStoreTest, SaveToMissingParentDirectoryReturnsFalse)
{
    RepositoryStore store;
    const auto unwritable = std::filesystem::temp_directory_path() /
                            "github_crawler_nonexistent_dir_12345" / "repositories.json";
    EXPECT_FALSE(store.save({}, unwritable));
}

// T6 — Dataset loading
TEST(RepositoryStoreTest, LoadValidWithCompleteAndMissingFields)
{
    TempFile temp("github_crawler_store_fields.json");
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
            },
            {
                "owner": "minimal-owner",
                "name": "minimal-repo"
            }
        ])";
    }

    RepositoryStore store;
    const auto repos = store.load(temp.path);
    ASSERT_EQ(repos.size(), 2U);

    EXPECT_EQ(repos[0].owner, "test-owner");
    EXPECT_EQ(repos[0].name, "test-repo");
    EXPECT_EQ(repos[0].description, "A sample description");
    EXPECT_EQ(repos[0].stars, 42U);
    EXPECT_EQ(repos[0].forks, 10U);
    EXPECT_EQ(repos[0].language, "C++");
    EXPECT_EQ(repos[0].size, 1024U);
    EXPECT_EQ(repos[0].updated_at, "2026-09-30T10:00:00Z");
    EXPECT_EQ(repos[0].url, "https://github.com/test-owner/test-repo");

    EXPECT_EQ(repos[1].owner, "minimal-owner");
    EXPECT_EQ(repos[1].name, "minimal-repo");
    EXPECT_EQ(repos[1].description, "");
    EXPECT_EQ(repos[1].stars, 0U);
    EXPECT_EQ(repos[1].forks, 0U);
    EXPECT_EQ(repos[1].language, "");
    EXPECT_EQ(repos[1].size, 0U);
    EXPECT_EQ(repos[1].updated_at, "");
    EXPECT_EQ(repos[1].url, "");
}

TEST(RepositoryStoreTest, LoadSkipsNonObjectElements)
{
    TempFile temp("github_crawler_store_skip_non_objects.json");
    {
        std::ofstream out(temp.path);
        ASSERT_TRUE(out.is_open());
        out << R"([
            42,
            "not-an-object",
            null,
            { "owner": "valid", "name": "repo", "stars": 7 }
        ])";
    }

    RepositoryStore store;
    const auto repos = store.load(temp.path);
    ASSERT_EQ(repos.size(), 1U);
    EXPECT_EQ(repos[0].owner, "valid");
    EXPECT_EQ(repos[0].name, "repo");
    EXPECT_EQ(repos[0].stars, 7U);
}

TEST(RepositoryStoreTest, LoadEmptyArrayReturnsEmpty)
{
    TempFile temp("github_crawler_store_empty.json");
    {
        std::ofstream out(temp.path);
        ASSERT_TRUE(out.is_open());
        out << "[]";
    }

    RepositoryStore store;
    const auto repos = store.load(temp.path);
    EXPECT_TRUE(repos.empty());
}

TEST(RepositoryStoreTest, LoadM1Dataset)
{
    if (!std::filesystem::exists("repositories.json"))
    {
        GTEST_SKIP() << "repositories.json not found in working directory";
    }

    RepositoryStore store;
    const auto repos = store.load("repositories.json");
    EXPECT_EQ(repos.size(), 100U);
    ASSERT_FALSE(repos.empty());
    EXPECT_FALSE(repos[0].owner.empty());
    EXPECT_FALSE(repos[0].name.empty());
    EXPECT_GT(repos[0].stars, 0U);
}

// T7 — Invalid dataset errors
TEST(RepositoryStoreTest, LoadNonexistentPathThrows)
{
    RepositoryStore store;
    const auto missing = std::filesystem::temp_directory_path() / "nonexistent_file_12345.json";
    EXPECT_THROW(store.load(missing), std::runtime_error);
}

TEST(RepositoryStoreTest, LoadMalformedJsonThrows)
{
    TempFile temp("github_crawler_store_invalid.json");
    {
        std::ofstream out(temp.path);
        ASSERT_TRUE(out.is_open());
        out << "{ not valid json ";
    }

    RepositoryStore store;
    EXPECT_THROW(store.load(temp.path), std::runtime_error);
}

TEST(RepositoryStoreTest, LoadNonArrayRootThrows)
{
    TempFile temp("github_crawler_store_non_array.json");
    {
        std::ofstream out(temp.path);
        ASSERT_TRUE(out.is_open());
        out << R"({"error": "not an array"})";
    }

    RepositoryStore store;
    EXPECT_THROW(store.load(temp.path), std::runtime_error);
}
