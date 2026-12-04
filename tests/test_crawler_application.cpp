#include "crawler_application.hpp"
#include "http_transport.hpp"
#include "repository_store.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

namespace
{
    class FakeHttpTransport : public IHttpTransport
    {
    public:
        explicit FakeHttpTransport(HttpResponse response)
            : response_(std::move(response))
        {
        }

        HttpResponse get(std::string_view path,
                         const HttpHeaders &) const override
        {
            last_path = std::string(path);
            return response_;
        }

        mutable std::string last_path;

    private:
        HttpResponse response_;
    };

    struct TempPath
    {
        std::filesystem::path path;

        explicit TempPath(std::string_view suffix)
        {
            const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
            path = std::filesystem::temp_directory_path() /
                   ("github_crawler_app_" + std::to_string(stamp) + std::string(suffix));
        }

        ~TempPath()
        {
            std::error_code ec;
            std::filesystem::remove(path, ec);
        }
    };

    const std::string api_response = R"({
        "items": [{
            "owner": { "login": "test-owner" },
            "name": "test-repo",
            "description": "A test repository",
            "stargazers_count": 25,
            "forks_count": 4,
            "language": "C++",
            "size": 512,
            "updated_at": "2026-10-01T12:00:00Z",
            "html_url": "https://github.com/test-owner/test-repo"
        }]
    })";

    HttpResponse successful_response()
    {
        return HttpResponse{
            .transport_ok = true,
            .status = 200,
            .body = api_response,
            .error_message = {}};
    }

    int run_application(CrawlerApplication &application,
                       std::vector<std::string> arguments)
    {
        std::vector<char *> argv;
        argv.reserve(arguments.size());
        for (auto &argument : arguments)
        {
            argv.push_back(argument.data());
        }
        return application.run(static_cast<int>(argv.size()), argv.data());
    }
} // namespace

// T13 — End-to-end workflow coordination
TEST(CrawlerApplicationTest, AnalysisLoadsReportsAndExportsSelectedRepositories)
{
    TempPath dataset(".json");
    TempPath export_path(".csv");
    {
        std::ofstream out(dataset.path);
        ASSERT_TRUE(out.is_open());
        out << R"([
            {"owner":"first","name":"selected","stars":20,"language":"C++"},
            {"owner":"second","name":"filtered","stars":2,"language":"Python"}
        ])";
    }

    FakeHttpTransport transport(successful_response());
    GitHubClient client(transport);
    std::ostringstream out;
    std::ostringstream err;
    CrawlerApplication application(client, "repositories.json", out, err);

    const int status = run_application(
        application,
        {"crawler", "--dataset", dataset.path.string(), "--min-stars", "10",
         "--export", export_path.path.string()});

    EXPECT_EQ(status, 0);
    EXPECT_TRUE(err.str().empty());
    EXPECT_NE(out.str().find("Repositories loaded: 2"), std::string::npos);
    EXPECT_NE(out.str().find("Selected repositories: 1"), std::string::npos);
    EXPECT_NE(out.str().find("first/selected"), std::string::npos);

    std::ifstream exported(export_path.path);
    ASSERT_TRUE(exported.is_open());
    const std::string contents((std::istreambuf_iterator<char>(exported)),
                               std::istreambuf_iterator<char>());
    EXPECT_NE(contents.find("first,selected"), std::string::npos);
    EXPECT_EQ(contents.find("second,filtered"), std::string::npos);
}

TEST(CrawlerApplicationTest, CrawlUsesClientSavesResultsAndReportsSuccess)
{
    TempPath crawl_path(".json");
    FakeHttpTransport transport(successful_response());
    GitHubClient client(transport);
    std::ostringstream out;
    std::ostringstream err;
    CrawlerApplication application(client, crawl_path.path, out, err);

    const int status = run_application(
        application, {"crawler", "--crawl", "--query", "language:C++", "--count", "1"});

    EXPECT_EQ(status, 0);
    EXPECT_TRUE(err.str().empty());
    EXPECT_NE(transport.last_path.find("q=language%3AC%2B%2B"), std::string::npos);
    EXPECT_NE(out.str().find("test-owner/test-repo"), std::string::npos);
    EXPECT_NE(out.str().find("Collected 1 repositories"), std::string::npos);

    RepositoryStore store;
    const auto saved = store.load(crawl_path.path);
    ASSERT_EQ(saved.size(), 1U);
    EXPECT_EQ(saved[0].name, "test-repo");
}

TEST(CrawlerApplicationTest, LoadAndSaveFailuresReturnErrorsWithoutSuccessOutput)
{
    FakeHttpTransport transport(successful_response());
    GitHubClient client(transport);

    std::ostringstream load_out;
    std::ostringstream load_err;
    CrawlerApplication load_application(client, "repositories.json", load_out, load_err);
    const TempPath missing_dataset(".missing.json");
    EXPECT_EQ(run_application(load_application,
                              {"crawler", "--dataset", missing_dataset.path.string()}),
              1);
    EXPECT_NE(load_err.str().find("Failed to load repository dataset"), std::string::npos);
    EXPECT_TRUE(load_out.str().empty());

    TempPath missing_parent(".directory");
    const auto invalid_output = missing_parent.path / "repositories.json";
    std::ostringstream save_out;
    std::ostringstream save_err;
    CrawlerApplication save_application(client, invalid_output, save_out, save_err);
    EXPECT_EQ(run_application(save_application, {"crawler", "--crawl"}), 1);
    EXPECT_NE(save_err.str().find("Could not write"), std::string::npos);
    EXPECT_TRUE(save_out.str().empty());
}
