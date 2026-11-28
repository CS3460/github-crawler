#include "github_client.hpp"
#include "repository_parser.hpp"

#include <cstdlib>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
    // URL-encode a query component for use in a GitHub API request.
    std::string encode_query_component(const std::string &value)
    {
        constexpr char hex_digits[] = "0123456789ABCDEF";
        std::string encoded;
        encoded.reserve(value.size() * 3);

        for (const unsigned char character : value)
        {
            const bool is_unreserved =
                (character >= 'A' && character <= 'Z') ||
                (character >= 'a' && character <= 'z') ||
                (character >= '0' && character <= '9') ||
                character == '-' || character == '_' || character == '.' || character == '~';
            if (is_unreserved)
            {
                encoded.push_back(static_cast<char>(character));
            }
            else
            {
                encoded.push_back('%');
                encoded.push_back(hex_digits[character >> 4]);
                encoded.push_back(hex_digits[character & 0x0F]);
            }
        }

        return encoded;
    }
} // namespace

GitHubClient::GitHubClient(const IHttpTransport &transport)
    : transport_(transport)
{
}

std::vector<Repository> GitHubClient::search(const SearchOptions &options) const
{
    const std::string path = "/search/repositories?q=" +
                             encode_query_component(options.query) +
                             "&per_page=" + std::to_string(options.count);

    HttpHeaders headers{
        {"Accept", "application/vnd.github+json"},
        {"X-GitHub-Api-Version", "2026-03-10"},
        {"User-Agent", "cs3460-github-crawler"}};

    if (const char *token = std::getenv("GITHUB_TOKEN"); token != nullptr && token[0] != '\0')
    {
        headers.emplace_back("Authorization", std::string("Bearer ") + token);
    }

    const HttpResponse response = transport_.get(path, headers);
    if (!response.transport_ok)
    {
        throw std::runtime_error(
            response.error_message.empty()
                ? "GitHub request failed due to a network or TLS error."
                : response.error_message);
    }

    if (response.status != 200)
    {
        throw std::runtime_error(
            "GitHub API returned HTTP " + std::to_string(response.status) + ": " + response.body);
    }

    return RepositoryParser::parse(response.body);
}
