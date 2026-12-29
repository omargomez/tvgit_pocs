#pragma once

#include <filesystem>
#include <string>
#include <utility>
#include <nlohmann/json.hpp>
#include "error.hpp"

class RootRepo
{
public:

    static Result<RootRepo> buildFromPath(std::string stringPath) {
        std::filesystem::path path(stringPath);

        // A trailing separator ("/repos/name/") leaves the filename empty
        if (!path.has_filename()) {
            path = path.parent_path();
        }

        std::string name = path.filename().string();
        if (name.empty() || name == "." || name == "..") {
            return Result<RootRepo>::failure({"Unable to get the repository name from path: " + stringPath});
        }

        return Result<RootRepo>::success(RootRepo(std::move(name), std::move(stringPath)));
    }

public:
    explicit RootRepo(std::string name_value = "", std::string path_value = "") :
        name(std::move(name_value)),
        path(std::move(path_value))
    {
    }

    std::string name;
    std::string path;
};

RootRepo map_root_repo(const nlohmann::json& value);

inline void to_json(nlohmann::json &j, const RootRepo &value) {
    j = nlohmann::json{{"name", value.name}, {"path", value.path}};
}

inline void from_json(const nlohmann::json &j, RootRepo &value) {
    value.name = j.at("name").get<std::string>();
    value.path = j.at("path").get<std::string>();
}
