#pragma once

#include "repository.hpp"

#include <filesystem>
#include <vector>

// Reads analysis datasets and saves crawled repositories in JSON-array format.
class RepositoryStore
{
public:
    // Loads repository records from a JSON array file.
    // Throws std::runtime_error if the file cannot be opened, is malformed JSON, or is not an array.
    std::vector<Repository> load(const std::filesystem::path &path) const;

    // Saves repository records to a JSON array file at the specified path.
    bool save(const std::vector<Repository> &repositories,
              const std::filesystem::path &path) const;
};
