#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

class BranchEntry;

std::filesystem::path get_app_config_path();
std::string get_config_file_content(const std::string& config_file_name);
void write_config_file_content(const std::string& config_file_name, std::string_view content);
std::vector<std::string> get_repo_list();
std::vector<BranchEntry> get_branch_list();

inline void null_print(const std::string str) {
    std::ofstream null_stream; null_stream << str;
}
