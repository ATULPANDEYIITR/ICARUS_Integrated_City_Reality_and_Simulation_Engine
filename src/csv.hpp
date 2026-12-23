#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace icarus::detail {

struct CsvTable {
    std::unordered_map<std::string, std::size_t> columns;
    std::vector<std::vector<std::string>> rows;
};

CsvTable read_csv(const std::filesystem::path& path, const std::vector<std::string>& required_columns);
std::string trim(std::string value);

}  // namespace icarus::detail
