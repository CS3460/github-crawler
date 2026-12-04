#include "crawler_application.hpp"

#include "analyzer.hpp"
#include "exporter.hpp"
#include "reporter.hpp"
#include "repository_store.hpp"

#include <exception>
#include <string>
#include <utility>
#include <vector>

CrawlerApplication::CrawlerApplication(GitHubClient &github_client,
                                       std::filesystem::path crawl_output_path,
                                       std::ostream &out,
                                       std::ostream &err)
    : github_client_(github_client),
      crawl_output_path_(std::move(crawl_output_path)),
      out_(out),
      err_(err)
{
}

int CrawlerApplication::run(int argc, char *argv[])
{
    CliOptions options;
    const ParseResult parse_result =
        command_line_parser_.parse(argc, argv, options, out_, err_);
    if (parse_result == ParseResult::HelpRequested)
    {
        return 0;
    }
    if (parse_result == ParseResult::Error)
    {
        return 2;
    }

    RepositoryStore store;
    Reporter reporter;
    if (options.mode == ProgramMode::Crawl)
    {
        std::vector<Repository> repositories;
        try
        {
            repositories = github_client_.search(options.crawl_options);
        }
        catch (const std::exception &error)
        {
            err_ << "GitHub crawl failed: " << error.what() << '\n';
            return 1;
        }

        if (!store.save(repositories, crawl_output_path_))
        {
            err_ << "Could not write " << crawl_output_path_.string() << ".\n";
            return 1;
        }

        reporter.print_crawl_results(repositories, out_);
        out_ << "\nCollected " << repositories.size() << " repositories for query '"
             << options.crawl_options.query << "'. Saved to "
             << crawl_output_path_.string() << ".\n";
        return 0;
    }

    std::vector<Repository> repositories;
    try
    {
        repositories = store.load(options.analysis_options.dataset_path);
    }
    catch (const std::exception &error)
    {
        err_ << "Failed to load repository dataset: " << error.what() << '\n';
        return 1;
    }

    RepositoryAnalyzer analyzer;
    std::vector<Repository> selected;
    try
    {
        selected = analyzer.analyze(repositories, options.analysis_options);
    }
    catch (const std::exception &error)
    {
        err_ << "Analysis failed: " << error.what() << '\n';
        return 1;
    }

    Exporter exporter;
    if (!exporter.export_repositories(selected,
                                      options.analysis_options.export_path,
                                      options.analysis_options.export_format))
    {
        err_ << "Failed to export selected repositories to "
             << options.analysis_options.export_path << '\n';
        return 1;
    }

    reporter.print_report(selected, repositories.size(), options.analysis_options, out_);
    return 0;
}
