#include "csv.hpp"

#include <fstream>
#include <stdexcept>
#include <utility>

namespace icarus::detail {
namespace {

std::vector<std::string> parse_row(const std::string& line, const std::filesystem::path& path,
                                   std::size_t line_number) {
    std::vector<std::string> fields;
    std::string field;
    bool quoted = false;
    bool quote_closed = false;

    for (std::size_t index = 0; index < line.size(); ++index) {
        const char character = line[index];
        if (quoted) {
            if (character == '"') {
                if (index + 1 < line.size() && line[index + 1] == '"') {
                    field.push_back('"');
                    ++index;
                } else {
                    quoted = false;
                    quote_closed = true;
                }
            } else {
                field.push_back(character);
            }
        } else if (character == ',') {
            fields.push_back(trim(std::move(field)));
            field.clear();
            quote_closed = false;
        } else if (character == '"') {
            if (!trim(field).empty() || quote_closed) {
                throw std::runtime_error(path.string() + ":" + std::to_string(line_number) +
                                         ": unexpected quote in CSV field");
            }
            field.clear();
            quoted = true;
        } else {
            if (quote_closed && character != '\r' && character != ' ' && character != '\t') {
                throw std::runtime_error(path.string() + ":" + std::to_string(line_number) +
                                         ": unexpected text after closing quote");
            }
            if (!quote_closed) {
                field.push_back(character);
            }
        }
    }

    if (quoted) {
        throw std::runtime_error(path.string() + ":" + std::to_string(line_number) +
                                 ": unterminated quoted CSV field");
    }
    fields.push_back(trim(std::move(field)));
    return fields;
}

}  // namespace

std::string trim(std::string value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

CsvTable read_csv(const std::filesystem::path& path, const std::vector<std::string>& required_columns) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Cannot open scenario file: " + path.string());
    }

    CsvTable table;
    std::string line;
    std::size_t line_number = 0;
    bool header_read = false;
    while (std::getline(input, line)) {
        ++line_number;
        if (trim(line).empty()) {
            continue;
        }
        auto fields = parse_row(line, path, line_number);
        if (!header_read) {
            if (!fields.empty() && fields.front().size() >= 3 &&
                fields.front().compare(0, 3, "\xEF\xBB\xBF") == 0) {
                fields.front().erase(0, 3);
            }
            for (std::size_t index = 0; index < fields.size(); ++index) {
                const auto name = trim(fields[index]);
                if (name.empty() || !table.columns.emplace(name, index).second) {
                    throw std::runtime_error(path.string() + ": invalid or duplicate CSV header");
                }
            }
            for (const auto& required : required_columns) {
                if (table.columns.find(required) == table.columns.end()) {
                    throw std::runtime_error(path.string() + ": missing required column '" + required + "'");
                }
            }
            if (table.columns.size() != required_columns.size()) {
                throw std::runtime_error(path.string() + ": unexpected CSV columns; see scenario schema");
            }
            header_read = true;
            continue;
        }
        if (fields.size() != table.columns.size()) {
            throw std::runtime_error(path.string() + ":" + std::to_string(line_number) +
                                     ": expected " + std::to_string(table.columns.size()) +
                                     " fields, received " + std::to_string(fields.size()));
        }
        table.rows.push_back(std::move(fields));
    }

    if (!input.eof() && input.fail()) {
        throw std::runtime_error("Failed while reading scenario file: " + path.string());
    }
    if (!header_read) {
        throw std::runtime_error("Scenario file is empty or has no header: " + path.string());
    }
    return table;
}

}  // namespace icarus::detail
