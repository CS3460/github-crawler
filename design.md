# GitHub Crawler — Final System Design & Evaluation

## Overview

The GitHub Crawler has two workflows: it can search the GitHub REST API and save the returned repositories, or load a local JSON dataset, filter and rank its repositories, print a report, and export the selection. This document describes the observable requirements, the refactored C++20 object-oriented architecture separating command handling, API access, persistence, analysis, and presentation, the C++ language features applied, and the GoogleTest evaluation results.

## 1. Requirements Analysis

| ID | Requirement |
|---|---|
| R1 | The program shall accept command-line options for crawl or analysis mode, show help, and reject unknown, incomplete, or invalid options. Crawl count shall be an integer from 1 through 100; analysis sort keys shall be `stars`, `forks`, or `updated`. |
| R2 | In crawl mode, the program shall issue a GitHub repository search using the requested query and count, and convert each valid API result into a repository containing its owner, name, description, stars, forks, language, size, update time, and URL. |
| R3 | Crawl mode shall display the fetched repositories and save them as a JSON array in `repositories.json`. A failed request, invalid API response, or failed save shall produce an error and a nonzero exit status. |
| R4 | In analysis mode, the program shall load a JSON array from the requested dataset path. It shall reject unreadable files, malformed JSON, and a non-array root; non-object array elements shall be skipped, and omitted repository fields shall use the existing empty-string or zero defaults. |
| R5 | Analysis shall retain repositories with stars greater than or equal to the minimum and, when specified, a case-insensitive language match. It shall sort descending by the selected key, using owner and then name ascending to break ties. |
| R6 | Analysis shall return no more than the requested top N repositories. A top-N value of zero shall return an empty selection; if fewer than N repositories match, all matches shall be returned. |
| R7 | The analysis workflow shall print a report containing the dataset, loaded count, active filters, sort key, requested top N, and selected repositories. It shall export the selection as JSON or CSV, choosing the format from the requested format or, when automatic, the file extension. |
| R8 | The program shall report analysis, loading, and export errors rather than treating a failed operation as a successful result. |

## 2. System Design

### Responsibilities and design decisions

The repository and option types remain lightweight values, and the original `DataLoader` class and free functions in `analyzer` and `repository_store` have been refactored into cohesive service classes. Service responsibilities are separated so, for example, the analyzer can be tested using in-memory repositories and the crawler can be tested with a fake transport. The injected transport avoids making the core workflow dependent on GitHub availability.

| Class | Responsibility, data, and main interface |
|---|---|
| `Repository` | Domain value type for one GitHub repository. Carries the nine metadata values in R2; it is passed between services without depending on JSON, HTTP, or console code. |
| `SearchOptions` | Value type for the search query and requested result count. Defaults match the current crawler defaults. |
| `AnalysisOptions` | Value type for dataset path, minimum stars, optional language, sort key, top N, export path, and format. |
| `IHttpTransport` / `HttplibTransport` | `IHttpTransport` defines an HTTP GET boundary; `HttplibTransport` implements it using `cpp-httplib`. This allows tests to supply a fake response without making live network calls. |
| `GitHubClient` | Builds the GitHub search request, applies request headers and an available token, and returns parsed repositories or throws a descriptive error. Holds a `const IHttpTransport&`. Main operation: `search(const SearchOptions&)`. |
| `RepositoryParser` | Converts a GitHub API response body into `std::vector<Repository>` and reports malformed or incomplete API data. Main operation: `parse(body)`. |
| `RepositoryStore` | Reads analysis datasets and saves crawled repositories in the JSON-array schema. Main operations: `load(path)` and `save(repositories, path)`. Consolidates the loading and save responsibilities previously split across `DataLoader` and free functions in `repository_store`. |
| `RepositoryAnalyzer` | Applies the active filters, performs deterministic sorting, and limits the result to top N. Main operations: `analyze(repositories, options)`, `filter(...)`, and `sort(...)`. It does not read files or print output. |
| `Reporter` | Formats and prints the analysis summary (`print_report`) and crawled repository details (`print_crawl_results`) to an injectable `std::ostream&`. |
| `Exporter` | Writes selected repositories in JSON or CSV, including CSV escaping and format selection (`export_repositories`, `export_json`, `export_csv`). Returns `false` when the destination cannot be written. |
| `CommandLineParser` | Converts `argv` into `CliOptions` (`SearchOptions` or `AnalysisOptions`) and returns `ParseResult` (`Success`, `HelpRequested`, or `Error`); validates values and separates help from errors. |
| `CrawlerApplication` | Coordinates the parsed mode and services, handles workflow-level errors and exit status, and keeps `main` as a minimal entry point. |

### Class relationships

```mermaid
classDiagram
    class CrawlerApplication {
        +run(argc, argv) int
    }
    class CommandLineParser {
        +parse(argc, argv, options, out, err) ParseResult
    }
    class Repository {
        +owner string
        +name string
        +description string
        +stars uint64
        +forks uint64
        +language string
        +size uint64
        +updated_at string
        +url string
    }
    class SearchOptions
    class AnalysisOptions
    class IHttpTransport {
        <<interface>>
        +get(path, headers) HttpResponse
    }
    class HttplibTransport
    class GitHubClient {
        +search(options) vector~Repository~
    }
    class RepositoryParser {
        +parse(body)$ vector~Repository~
    }
    class RepositoryStore {
        +load(path) vector~Repository~
        +save(repositories, path) bool
    }
    class RepositoryAnalyzer {
        +analyze(repositories, options) vector~Repository~
        +filter(repositories, options) vector~Repository~
        +sort(repositories, sort_key) void
    }
    class Reporter {
        +print_report(selected, total, options, out) void
        +print_crawl_results(repositories, out) void
    }
    class Exporter {
        +export_repositories(selected, path, format) bool
        +export_json(selected, path) bool
        +export_csv(selected, path) bool
    }

    CrawlerApplication *-- CommandLineParser
    CrawlerApplication --> GitHubClient : crawl
    CrawlerApplication --> RepositoryStore : load / save
    CrawlerApplication --> RepositoryAnalyzer : analyze
    CrawlerApplication --> Reporter : display
    CrawlerApplication --> Exporter : export
    GitHubClient --> IHttpTransport : requests
    HttplibTransport ..|> IHttpTransport
    GitHubClient --> RepositoryParser : parse response
    GitHubClient ..> SearchOptions
    CommandLineParser ..> CliOptions
    CliOptions *-- SearchOptions
    CliOptions *-- AnalysisOptions
    RepositoryStore ..> Repository : reads / writes
    RepositoryParser ..> Repository : creates
    RepositoryAnalyzer ..> Repository : filters / ranks
    RepositoryAnalyzer ..> AnalysisOptions
    Reporter ..> Repository : displays
    Exporter ..> Repository : serializes
```

### Representative C++ interfaces

These declarations reflect the implemented service boundaries (supporting types omitted).

```cpp
class IHttpTransport {
public:
    virtual ~IHttpTransport() = default;
    virtual HttpResponse get(std::string_view path,
                             const HttpHeaders& headers) const = 0;
};

class GitHubClient {
public:
    explicit GitHubClient(const IHttpTransport& transport);
    std::vector<Repository> search(const SearchOptions& options) const;

private:
    const IHttpTransport& transport_;
};

class RepositoryAnalyzer {
public:
    std::vector<Repository> analyze(
        const std::vector<Repository>& repositories,
        const AnalysisOptions& options) const;
};

class CrawlerApplication {
public:
    explicit CrawlerApplication(
        GitHubClient& github_client,
        std::filesystem::path crawl_output_path = "repositories.json",
        std::ostream& out = std::cout,
        std::ostream& err = std::cerr);
    int run(int argc, char* argv[]);

private:
    GitHubClient& github_client_;
    std::filesystem::path crawl_output_path_;
    std::ostream& out_;
    std::ostream& err_;
    CommandLineParser command_line_parser_;
};
```

### Class interactions

1. `main` creates `HttplibTransport`, `GitHubClient`, and `CrawlerApplication`, and delegates `argc`/`argv` to `CrawlerApplication::run`. `CommandLineParser::parse` validates the arguments and populates `CliOptions` with either crawl or analysis options. Help exits with status `0`; invalid options write diagnostics to `err_` and exit with status `2`.
2. In crawl mode, `CrawlerApplication` passes `SearchOptions` to `GitHubClient::search`. The client builds the encoded GitHub search request and calls `IHttpTransport::get`; the response body is parsed by `RepositoryParser::parse`. If the request or parsing fails, `CrawlerApplication` catches the exception, reports the error, and returns `1`. Otherwise, `RepositoryStore::save` writes the repositories to `crawl_output_path_` (`repositories.json` by default), and `Reporter::print_crawl_results` displays them.
3. In analysis mode, `RepositoryStore::load` loads the dataset into `std::vector<Repository>`. `RepositoryAnalyzer::analyze` filters by minimum stars and optional language, sorts by the selected key and stable tie-breakers, then truncates to top N. `Exporter::export_repositories` writes the selected records before `Reporter::print_report` prints the summary, preventing a failed export from printing a successful export path. Each failed load, analysis, or export writes an error message and returns `1`.

### Design changes from Milestone 3

- **DataLoader consolidation**: Removed `DataLoader` (`data_loader.hpp`/`.cpp`) and moved dataset loading into `RepositoryStore::load`, while moving crawl console output from `repository_store` into `Reporter::print_crawl_results`.
- **C++ method naming**: Named the dispatch method `Exporter::export_repositories` (rather than `export`, which is a reserved C++ keyword).
- **Testability hooks**: Added defaulted `std::ostream&` parameters on `CommandLineParser::parse`, `Reporter`, and `CrawlerApplication`, plus a defaulted `crawl_output_path` parameter on `CrawlerApplication`, allowing unit tests to capture console output and write temporary files without modifying repository fixtures.
- **CLI precedence and workflow ordering**: `CommandLineParser` tracks whether `--format` was explicitly provided so `--format json --export out.csv` preserves the explicit format, and `CrawlerApplication` exports results before printing the report so failed exports do not report `"Exported to:"` success output.
- **Service instantiation in `CrawlerApplication`**: `CrawlerApplication` holds `CommandLineParser` as a member field and instantiates `RepositoryStore`, `RepositoryAnalyzer`, `Reporter`, and `Exporter` locally in `run()`, matching the association arrows in the class diagram.

### C++ language features applied

- **Classes and encapsulation**: Service classes (`HttplibTransport`, `GitHubClient`, `RepositoryStore`, `RepositoryAnalyzer`, `CommandLineParser`, `CrawlerApplication`) hide internal configuration, comparators, and transport state behind `private` members and expose narrow `public` interfaces.
- **Constructors and destructors**: Explicit constructors wire dependencies (`GitHubClient(const IHttpTransport&)`, `HttplibTransport(std::string)`, `CrawlerApplication(GitHubClient&, ...)`), `IHttpTransport` provides a `virtual ~IHttpTransport() = default;` destructor for safe polymorphic cleanup, and RAII file streams and test `TempFile`/`TempPath` destructors ensure cleanup.
- **Class relationships**: Uses inheritance (`HttplibTransport : public IHttpTransport`), composition (`CrawlerApplication` owns `CommandLineParser`; `CliOptions` owns `SearchOptions` and `AnalysisOptions`), and dependency/reference injection (`GitHubClient` holds `const IHttpTransport&`; `CrawlerApplication` holds `GitHubClient&`).
- **Inheritance and runtime polymorphism (`virtual`, `override`)**: `IHttpTransport::get` is overridden by `HttplibTransport` for live HTTPS requests and by `FakeHttpTransport` in unit and application tests.
- **Exception handling (`try`, `catch`, `throw`)**: `GitHubClient::search`, `RepositoryParser::parse`, `RepositoryStore::load`, and `RepositoryAnalyzer::sort` throw `std::runtime_error` or `std::invalid_argument` on network/HTTP, malformed JSON, file I/O, or invalid sort-key errors; `CrawlerApplication::run` catches `std::exception` to surface clear errors and return nonzero exit codes.
- **STL containers and algorithms**: Uses `std::vector`, `std::ranges::sort`, `std::ranges::any_of`, `std::string_view`, `std::from_chars`, `std::format`, and `std::filesystem::path` across parsing, filtering, sorting, and export logic.

## 3. Test Design

Tests are implemented with **GoogleTest** (`GTest::gtest_main`) across seven test executables under `tests/` and executed via `ctest` (integrated into `build.sh`). Tests use temporary files in `std::filesystem::temp_directory_path()` for storage and export cases, in-memory repository values for analysis, and a `FakeHttpTransport` for crawler and end-to-end application cases. Network tests do *not* require a `GITHUB_TOKEN` or a live GitHub API connection.

| Test | Target | Input / setup | Expected result |
|---|---|---|---|
| T1 — CLI defaults and help | R1, `CommandLineParser` | Parse no options; separately parse `--help`. | Defaults select analysis mode and the documented default values; help is reported as a successful help request without starting a workflow. |
| T2 — CLI validation | R1, `CommandLineParser` | Try count values `0`, `101`, and nonnumeric text; an unsupported sort key; an unknown option; and a missing option value. | Each invalid argument set is rejected with a useful diagnostic; valid boundary counts `1` and `100` are accepted. |
| T3 — Crawl request and API mapping | R2, `GitHubClient`, `RepositoryParser` | Use a fake transport to return a valid API search response containing all repository fields, including null description and language. | The requested query and count are sent; one correctly mapped repository is returned, with null optional text represented as empty text. |
| T4 — Crawl failures | R2, R3, `GitHubClient`, `RepositoryParser` | Fake a network/HTTP error, malformed JSON, missing `items`, non-array `items`, and an item missing a required field. | Each failure is reported and does not produce a successful crawl result. |
| T5 — Crawl persistence | R3, `RepositoryStore` | Save representative crawler results to a temporary JSON path, then read the file. Also use a path whose parent does not exist. | The valid file is a JSON array with all repository fields and values; an unwritable path reports failure. |
| T6 — Dataset loading | R4, `RepositoryStore` | Load a valid array with complete and missing fields, an array containing a non-object element, and an empty array. | Complete values are preserved; missing fields use empty/zero defaults; non-objects are skipped; an empty array loads as empty. |
| T7 — Invalid dataset errors | R4, R8, `RepositoryStore` | Attempt to load a nonexistent path, malformed JSON, and a JSON object instead of an array. | Each input causes a clear loading error; no malformed dataset is treated as an empty successful dataset. |
| T8 — Filter boundaries | R5, `RepositoryAnalyzer` | Provide repositories below, equal to, and above the minimum star count; specify a language with different capitalization; repeat with no language filter. | The minimum is inclusive, language matching is case-insensitive, and an empty language filter allows every repository meeting the star threshold. |
| T9 — Sorting and ties | R5, `RepositoryAnalyzer` | Analyze records with different stars, forks, and update times, plus ties with distinct owners/names; try an invalid sort key. | Each supported key sorts descending and ties sort by owner then name ascending; an unsupported key is rejected. |
| T10 — Top-N edges | R6, `RepositoryAnalyzer` | Request top N as zero, less than the number of matches, equal to it, and greater than it. | Results contain respectively zero, N, all N, or all available matching records, without changing the source collection. |
| T11 — Report content | R7, `Reporter` | Capture output for a dataset with selected records and an empty language filter. | Output includes dataset path, loaded and selected counts, filters, sort, requested top N, and the selected repository details. |
| T12 — Export formats and errors | R7, R8, `Exporter` | Export multiple records and an empty selection as JSON and CSV; include comma, quote, and newline characters in CSV text; test extension-based selection, explicit format, and an unwritable path. | JSON is a valid array; CSV has the expected header and correctly escaped fields; empty exports have no data rows; format selection follows the requested rule; write failure is returned to the application. |
| T13 — End-to-end workflow coordination | R3, R7, R8, `CrawlerApplication` | Run analysis with a temporary dataset and export path; run crawl with a fake transport; then simulate a load or save failure. | Analysis reports and exports the selected data; crawl saves and reports mapped data; failures produce nonzero status and are not reported as successes. |

Together, T1–T2 verify command configuration, T3–T5 exercise the crawl pipeline and its I/O boundaries, T6–T10 cover dataset handling and analysis rules, and T11–T12 validate user-visible output and exports. T13 checks that the application connects the independently tested classes and propagates errors correctly.

## 4. Evaluation Results

Building and testing were executed via `./build.sh` (CMake + `clang++`, C++20, `-Wall -Wextra -Wpedantic`, followed by `ctest --test-dir build --output-on-failure`). All **42 GoogleTest cases** across all 7 test targets compiled without warnings and passed (`0` failures).

| Test | GoogleTest Suite (`tests/`) | Expected Result | Actual Result | Status |
|---|---|---|---|---|
| T1 — CLI defaults and help | `CommandLineParserTest` (`test_command_line_parser.cpp`, 2 cases) | Defaults select analysis mode with documented defaults; `--help` reports help without running a workflow | Defaults verified; `--help` printed usage and returned `ParseResult::HelpRequested` | Pass |
| T2 — CLI validation | `CommandLineParserTest` (`test_command_line_parser.cpp`, 3 cases) | Invalid counts (`0`, `101`, nonnumeric), unsupported sort key, unknown option, and missing value rejected; `1` and `100` accepted; explicit `--format` overrides extension | All invalid inputs returned `ParseResult::Error` with diagnostics; `1`, `100`, and `--format json --export out.csv` accepted | Pass |
| T3 — Crawl request and API mapping | `GitHubClientTest` (`test_github_client.cpp`, 1 case) | Encoded query, `per_page`, and headers sent; all 9 fields mapped with `null` description/language as `""` | Verified encoded path `/search/repositories?q=c%2B%2B%20stl&per_page=25`, headers, and mapped `Repository` fields | Pass |
| T4 — Crawl failures | `GitHubClientTest` (`test_github_client.cpp`, 6 cases) | Transport errors, non-200 HTTP status, malformed JSON, missing/non-array `items`, and missing required item fields throw errors | All 6 failure modes threw exceptions as expected | Pass |
| T5 — Crawl persistence | `RepositoryStoreTest` (`test_repository_store.cpp`, 2 cases) | Saved JSON array preserves all fields; unwritable parent directory returns `false` | Round-trip JSON array verified; missing parent directory returned `false` | Pass |
| T6 — Dataset loading | `RepositoryStoreTest` (`test_repository_store.cpp`, 4 cases) | Complete/missing fields loaded with defaults, non-objects skipped, empty array returns empty, `repositories.json` (100 entries) loads | All 4 cases passed (including loading all 100 entries in `repositories.json`) | Pass |
| T7 — Invalid dataset errors | `RepositoryStoreTest` (`test_repository_store.cpp`, 3 cases) | Nonexistent path, malformed JSON, and non-array root throw `std::runtime_error` | All 3 invalid dataset inputs threw `std::runtime_error` | Pass |
| T8 — Filter boundaries | `AnalyzerTest` (`test_analyzer.cpp`, 2 cases) | Inclusive `min_stars`, case-insensitive language filter, and empty language matching all | Stars `99`/`100`/`101`, `"c++"`/`"PYTHON"`, and `""` filtered accurately | Pass |
| T9 — Sorting and ties | `AnalyzerTest` (`test_analyzer.cpp`, 4 cases) | Descending sort by `stars`, `forks`, `updated` with `owner` then `name` ASC tie-breaking; invalid key throws | All 3 sort keys and tie-breakers verified; invalid sort key threw `std::invalid_argument` | Pass |
| T10 — Top-N edges | `AnalyzerTest` (`test_analyzer.cpp`, 5 cases) | `top_n` = `0`, `< matches`, `== matches`, `> matches` return expected sizes without mutating input | All 5 edge cases passed and input vector remained unmodified | Pass |
| T11 — Report content | `ReporterTest` (`test_reporter.cpp`, 2 cases) | Analysis report includes dataset, counts, filters, sort, top N, and rows; crawl results display all fields | Both `print_report` and `print_crawl_results` outputs matched expectations | Pass |
| T12 — Export formats and errors | `ExporterTest` (`test_exporter.cpp`, 5 cases) | Valid JSON/CSV, escaping commas/quotes/newlines, empty collections, extension/explicit format selection, unwritable path returns `false` | All 5 export cases passed, including RFC-4180 escaping and write-failure reporting | Pass |
| T13 — End-to-end workflow coordination | `CrawlerApplicationTest` (`test_crawler_application.cpp`, 3 cases) | Analysis loads/reports/exports; crawl queries/saves/prints; load and save failures return exit code `1` with error diagnostics | All 3 end-to-end workflow cases passed with expected exit codes and stream outputs | Pass |

### Remaining Limitations

- **Offline API testing**: Live GitHub REST API requests via `HttplibTransport` depend on external network access and `GITHUB_TOKEN` rate limits, so the automated suite exercises `GitHubClient` and `CrawlerApplication` deterministically offline using `FakeHttpTransport`.
- **Lenient dataset fields**: Per R4, `RepositoryStore::load` skips non-object array entries and substitutes empty/zero defaults for omitted or `null` fields rather than rejecting partial records.
- **Dash-prefixed option values**: `CommandLineParser` treats an option argument beginning with `'-'` as a missing value, which rejects literal leading-dash values (e.g., negative integers or dash-prefixed search queries).
