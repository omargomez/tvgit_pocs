#pragma once

#include <memory>

#include "root_repo_data_access.hpp"

class AppModel
{
private:
    std::unique_ptr<RootRepoDataAccess> root_repo_data_access;

public:
    explicit AppModel(std::unique_ptr<RootRepoDataAccess> root_repo_data_access_value);

    // wrapper utilities
    std::vector<RootRepo> get_root_repos() const {
        return root_repo_data_access->get_root_repos();
    }
    
    void add_root_repo(const RootRepo &repo) const {
        root_repo_data_access->add_root_repo(repo);
    }
};
