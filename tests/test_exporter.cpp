#include "exporter.hpp"

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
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

    Repository make_test_repo(std::string owner, std::string name, std::string desc,
                              std::uint64_t stars, std::uint64_t forks, std::string lang,
                              std::uint64_t size, std::string updated, std::string url)
    {
        Repository r;
        r.owner = std::move(owner);
        r.name = std::move(name);
        r.description = std::move(desc);
        r.stars = stars;
        r.forks = forks;
        r.language = std::move(lang);
        r.size = size;
        r.updated_at = std::move(updated);
        r.url = std::move(url);
        return r;
    }
} // namespace

// T12 — Export formats and errors
TEST(ExporterTest, ExportJsonValidity)
{
    TempFile temp("github_crawler_test_export.json");
    const std::vector repos = {
        make_test_repo("owner1", "repo1", "First repo", 100, 10, "C++", 500, "2026-01-01T00:00:00Z", "https://github.com/owner1/repo1"),
        make_test_repo("owner2", "repo2", "Second repo", 200, 20, "Python", 800, "2026-02-01T00:00:00Z", "https://github.com/owner2/repo2"),
    };

    Exporter exporter;
    ASSERT_TRUE(exporter.export_json(repos, temp.path));

    std::ifstream in(temp.path);
    ASSERT_TRUE(in.is_open());
    nlohmann::json root;
    in >> root;

    ASSERT_TRUE(root.is_array());
    ASSERT_EQ(root.size(), 2U);
    EXPECT_EQ(root[0]["owner"], "owner1");
    EXPECT_EQ(root[0]["stars"], 100U);
    EXPECT_EQ(root[1]["owner"], "owner2");
    EXPECT_EQ(root[1]["stars"], 200U);
}

TEST(ExporterTest, ExportCsvEscapesCommasQuotesAndNewlines)
{
    TempFile temp("github_crawler_test_export.csv");
    const std::vector repos = {
        make_test_repo("owner1", "repo1", "A \"cool\", simple\nproject", 50, 5, "C++", 100, "2026-01-01T00:00:00Z", "https://github.com/owner1/repo1"),
    };

    Exporter exporter;
    ASSERT_TRUE(exporter.export_csv(repos, temp.path));

    std::ifstream in(temp.path);
    ASSERT_TRUE(in.is_open());
    const std::string contents((std::istreambuf_iterator<char>(in)),
                               std::istreambuf_iterator<char>());

    EXPECT_TRUE(contents.starts_with("owner,name,description,stars,forks,language,size,updated_at,url\n"));
    EXPECT_NE(contents.find("\"A \"\"cool\"\", simple\nproject\""), std::string::npos);
}

TEST(ExporterTest, ExportEmptyCollection)
{
    const std::vector<Repository> empty;
    TempFile temp_json("github_crawler_test_empty.json");
    TempFile temp_csv("github_crawler_test_empty.csv");

    Exporter exporter;
    ASSERT_TRUE(exporter.export_json(empty, temp_json.path));
    {
        std::ifstream in_json(temp_json.path);
        ASSERT_TRUE(in_json.is_open());
        nlohmann::json root;
        in_json >> root;
        EXPECT_TRUE(root.is_array());
        EXPECT_TRUE(root.empty());
    }

    ASSERT_TRUE(exporter.export_csv(empty, temp_csv.path));
    {
        std::ifstream in_csv(temp_csv.path);
        ASSERT_TRUE(in_csv.is_open());
        std::string line;
        std::getline(in_csv, line);
        EXPECT_EQ(line, "owner,name,description,stars,forks,language,size,updated_at,url");
        EXPECT_FALSE(static_cast<bool>(std::getline(in_csv, line)));
    }
}

TEST(ExporterTest, ExportFormatAutoExtensionAndExplicitOverride)
{
    const std::vector repos = {
        make_test_repo("owner1", "repo1", "desc", 10, 1, "C++", 10, "2026-01-01T00:00:00Z", "https://url"),
    };

    TempFile temp_csv("github_crawler_test_dispatch.csv");
    TempFile temp_json("github_crawler_test_dispatch.json");
    TempFile temp_override("github_crawler_test_override.csv");

    Exporter exporter;
    ASSERT_TRUE(exporter.export_repositories(repos, temp_csv.path));
    {
        std::ifstream in_csv(temp_csv.path);
        ASSERT_TRUE(in_csv.is_open());
        std::string header;
        std::getline(in_csv, header);
        EXPECT_TRUE(header.starts_with("owner,name"));
    }

    ASSERT_TRUE(exporter.export_repositories(repos, temp_json.path));
    {
        std::ifstream in_json(temp_json.path);
        ASSERT_TRUE(in_json.is_open());
        nlohmann::json root;
        in_json >> root;
        EXPECT_TRUE(root.is_array());
    }

    ASSERT_TRUE(exporter.export_repositories(repos, temp_override.path, "json"));
    {
        std::ifstream in_override(temp_override.path);
        ASSERT_TRUE(in_override.is_open());
        nlohmann::json root;
        in_override >> root;
        EXPECT_TRUE(root.is_array());
        EXPECT_EQ(root.size(), 1U);
    }
}

TEST(ExporterTest, ExportToUnwritablePathReturnsFalse)
{
    Exporter exporter;
    const auto unwritable = std::filesystem::temp_directory_path() /
                            "github_crawler_nonexistent_dir_67890" / "out.json";
    EXPECT_FALSE(exporter.export_json({}, unwritable));
    EXPECT_FALSE(exporter.export_csv({}, unwritable));
    EXPECT_FALSE(exporter.export_repositories({}, unwritable, "json"));
}
