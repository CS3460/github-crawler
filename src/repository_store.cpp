#include "repository_store.hpp"

#include <cstdint>
#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace
{
    std::string read_string_or_default(const nlohmann::json &item, const char *key)
    {
        if (!item.contains(key) || item.at(key).is_null())
        {
            return "";
        }
        return item.at(key).get<std::string>();
    }

    std::uint64_t read_uint64_or_default(const nlohmann::json &item, const char *key)
    {
        if (!item.contains(key) || item.at(key).is_null())
        {
            return 0;
        }
        return item.at(key).get<std::uint64_t>();
    }
} // namespace

std::vector<Repository> RepositoryStore::load(const std::filesystem::path &path) const
{
    std::ifstream input(path);
    if (!input.is_open())
    {
        throw std::runtime_error("Cannot open repository dataset: " + path.string());
    }

    nlohmann::json root;
    try
    {
        input >> root;
    }
    catch (const nlohmann::json::parse_error &e)
    {
        throw std::runtime_error("Failed to parse JSON dataset: " + std::string(e.what()));
    }

    if (!root.is_array())
    {
        throw std::runtime_error("Repository dataset must be a JSON array");
    }

    std::vector<Repository> repositories;
    repositories.reserve(root.size());

    for (const auto &item : root)
    {
        if (!item.is_object())
        {
            continue;
        }

        Repository r;
        r.owner = read_string_or_default(item, "owner");
        r.name = read_string_or_default(item, "name");
        r.description = read_string_or_default(item, "description");
        r.stars = read_uint64_or_default(item, "stars");
        r.forks = read_uint64_or_default(item, "forks");
        r.language = read_string_or_default(item, "language");
        r.size = read_uint64_or_default(item, "size");
        r.updated_at = read_string_or_default(item, "updated_at");
        r.url = read_string_or_default(item, "url");

        repositories.push_back(std::move(r));
    }

    return repositories;
}

bool RepositoryStore::save(const std::vector<Repository> &repositories,
                           const std::filesystem::path &path) const
{
    nlohmann::json output = nlohmann::json::array();
    for (const auto &repository : repositories)
    {
        output.push_back({{"owner", repository.owner},
                          {"name", repository.name},
                          {"description", repository.description},
                          {"stars", repository.stars},
                          {"forks", repository.forks},
                          {"language", repository.language},
                          {"size", repository.size},
                          {"updated_at", repository.updated_at},
                          {"url", repository.url}});
    }

    std::ofstream file(path);
    if (!file.is_open())
    {
        return false;
    }
    file << output.dump(2) << '\n';
    return file.good();
}
