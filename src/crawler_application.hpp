#pragma once

#include "command_line_parser.hpp"
#include "github_client.hpp"

#include <filesystem>
#include <iostream>
#include <ostream>

class CrawlerApplication
{
public:
    explicit CrawlerApplication(
        GitHubClient &github_client,
        std::filesystem::path crawl_output_path = "repositories.json",
        std::ostream &out = std::cout,
        std::ostream &err = std::cerr);

    int run(int argc, char *argv[]);

private:
    GitHubClient &github_client_;
    std::filesystem::path crawl_output_path_;
    std::ostream &out_;
    std::ostream &err_;
    CommandLineParser command_line_parser_;
};
