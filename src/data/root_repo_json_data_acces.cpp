#include "root_repo_json_data_acces.hpp"

#include <string>
#include <vector>
#include <nlohmann/json.hpp>

#include "root_repo.hpp"
#include "util.hpp"

std::vector<RootRepo> RootRepoJsonDataAccess::get_root_repos() const
{
    const std::string repo_json = get_config_file_content("repo_list.json");
    const nlohmann::json parsed = nlohmann::json::parse(repo_json);

    std::vector<RootRepo> repos;
    repos.reserve(parsed.size());

    for (const auto& item : parsed) {
        repos.push_back(map_root_repo(item));
    }

    return repos;
}

void RootRepoJsonDataAccess::add_root_repo(const RootRepo &value) const {
    // TODO: Validate that the repo doesn't already exist in the list
    // and that the path is valid and points to a git repository
    auto repoVector = get_root_repos();
    repoVector.push_back(value);
    nlohmann::json j = repoVector;
    auto s = j.dump(2);
    write_config_file_content("repo_list.json", s);
}
