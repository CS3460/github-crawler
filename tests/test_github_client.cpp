#include "github_client.hpp"
#include "http_transport.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <stdexcept>
#include <string>
#include <string_view>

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
                         const HttpHeaders &headers) const override
        {
            last_path = std::string(path);
            last_headers = headers;
            return response_;
        }

        mutable std::string last_path;
        mutable HttpHeaders last_headers;

    private:
        HttpResponse response_;
    };

    bool has_header(const HttpHeaders &headers,
                    std::string_view key,
                    std::string_view expected_value)
    {
        return std::ranges::any_of(headers, [&](const auto &pair)
                                   { return pair.first == key && pair.second == expected_value; });
    }
} // namespace

// T3 — Crawl request and API mapping
TEST(GitHubClientTest, SearchMapsValidResponseWithNullOptionalFields)
{
    const std::string api_json = R"({
        "total_count": 1,
        "items": [
            {
                "owner": { "login": "cpp-org" },
                "name": "awesome-cpp",
                "description": null,
                "stargazers_count": 4200,
                "forks_count": 350,
                "language": null,
                "size": 1024,
                "updated_at": "2026-10-01T12:34:56Z",
                "html_url": "https://github.com/cpp-org/awesome-cpp"
            }
        ]
    })";

    FakeHttpTransport transport(HttpResponse{
        .transport_ok = true,
        .status = 200,
        .body = api_json,
        .error_message = {}});

    GitHubClient client(transport);
    SearchOptions options;
    options.query = "c++ stl";
    options.count = 25;

    const auto repos = client.search(options);

    EXPECT_EQ(transport.last_path, "/search/repositories?q=c%2B%2B%20stl&per_page=25");
    EXPECT_TRUE(has_header(transport.last_headers, "Accept", "application/vnd.github+json"));
    EXPECT_TRUE(has_header(transport.last_headers, "X-GitHub-Api-Version", "2026-03-10"));
    EXPECT_TRUE(has_header(transport.last_headers, "User-Agent", "cs3460-github-crawler"));

    ASSERT_EQ(repos.size(), 1U);
    EXPECT_EQ(repos[0].owner, "cpp-org");
    EXPECT_EQ(repos[0].name, "awesome-cpp");
    EXPECT_EQ(repos[0].description, "");
    EXPECT_EQ(repos[0].stars, 4200U);
    EXPECT_EQ(repos[0].forks, 350U);
    EXPECT_EQ(repos[0].language, "");
    EXPECT_EQ(repos[0].size, 1024U);
    EXPECT_EQ(repos[0].updated_at, "2026-10-01T12:34:56Z");
    EXPECT_EQ(repos[0].url, "https://github.com/cpp-org/awesome-cpp");
}

// T4 — Crawl failures
TEST(GitHubClientTest, ThrowsOnTransportFailure)
{
    FakeHttpTransport transport(HttpResponse{
        .transport_ok = false,
        .status = 0,
        .body = "",
        .error_message = "Connection timed out"});

    GitHubClient client(transport);
    EXPECT_THROW(client.search(SearchOptions{}), std::runtime_error);
}

TEST(GitHubClientTest, ThrowsOnNon200HttpStatus)
{
    FakeHttpTransport transport(HttpResponse{
        .transport_ok = true,
        .status = 403,
        .body = R"({"message":"API rate limit exceeded"})",
        .error_message = {}});

    GitHubClient client(transport);
    EXPECT_THROW(client.search(SearchOptions{}), std::runtime_error);
}

TEST(GitHubClientTest, ThrowsOnMalformedJson)
{
    FakeHttpTransport transport(HttpResponse{
        .transport_ok = true,
        .status = 200,
        .body = "{ not valid json ",
        .error_message = {}});

    GitHubClient client(transport);
    EXPECT_THROW(client.search(SearchOptions{}), std::exception);
}

TEST(GitHubClientTest, ThrowsWhenItemsMissing)
{
    FakeHttpTransport transport(HttpResponse{
        .transport_ok = true,
        .status = 200,
        .body = R"({"total_count": 0})",
        .error_message = {}});

    GitHubClient client(transport);
    EXPECT_THROW(client.search(SearchOptions{}), std::runtime_error);
}

TEST(GitHubClientTest, ThrowsWhenItemsNotArray)
{
    FakeHttpTransport transport(HttpResponse{
        .transport_ok = true,
        .status = 200,
        .body = R"({"items": "not-an-array"})",
        .error_message = {}});

    GitHubClient client(transport);
    EXPECT_THROW(client.search(SearchOptions{}), std::runtime_error);
}

TEST(GitHubClientTest, ThrowsWhenItemMissingRequiredField)
{
    FakeHttpTransport transport(HttpResponse{
        .transport_ok = true,
        .status = 200,
        .body = R"({
            "items": [
                {
                    "owner": { "login": "cpp-org" },
                    "name": "missing-stars"
                }
            ]
        })",
        .error_message = {}});

    GitHubClient client(transport);
    EXPECT_THROW(client.search(SearchOptions{}), std::exception);
}
