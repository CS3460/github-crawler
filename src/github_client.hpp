#pragma once

#include "http_transport.hpp"
#include "repository.hpp"

#include <vector>

// Client for querying the GitHub REST API via an injected HTTP transport.
class GitHubClient
{
public:
    explicit GitHubClient(const IHttpTransport &transport);

    std::vector<Repository> search(const SearchOptions &options) const;

private:
    const IHttpTransport &transport_;
};
