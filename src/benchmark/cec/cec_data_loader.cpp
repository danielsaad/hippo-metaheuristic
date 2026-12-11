#include "benchmark/cec/cec_data_loader.hpp"

#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <initializer_list>
#include <limits>
#include <map>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <tuple>
#include <unistd.h>
#include <utility>

namespace cec {

namespace {

namespace fs = std::filesystem;

uint32_t composition_component_count(CecSuite suite, int function_id) noexcept {
    if (suite == CecSuite::Cec2017) {
        switch (function_id) {
        case 21:
        case 22:
        case 29:
        case 30:
            return 3;
        case 23:
        case 24:
            return 4;
        case 25:
        case 26:
            return 5;
        case 27:
        case 28:
            return 6;
        default:
            return 1;
        }
    }
    switch (function_id) {
    case 9:
    case 11:
        return 5;
    case 10:
        return 3;
    case 12:
        return 6;
    default:
        return 1;
    }
}

std::string_view suite_folder(CecSuite suite) noexcept {
    return suite == CecSuite::Cec2017 ? "cec2017" : "cec2022";
}

bool has_cec_data_files(const fs::path &dir) {
    return fs::is_directory(dir) and fs::is_regular_file(dir / "shift_data_1.txt");
}

std::optional<fs::path> executable_directory() {
    std::vector<char> buf(4096, '\0');
    const ssize_t len = ::readlink("/proc/self/exe", buf.data(), buf.size() - 1);
    if (len <= 0) {
        return std::nullopt;
    }
    buf[static_cast<std::size_t>(len)] = '\0';
    return fs::path(buf.data()).parent_path();
}

void load_rotation_file(const fs::path &file_path, std::size_t count, std::vector<double> &out) {
    std::ifstream in(file_path);
    if (not in) {
        throw std::runtime_error(std::format("Cannot open CEC rotation file '{}'", file_path.string()));
    }
    out.resize(count);
    for (std::size_t i = 0; i < count; ++i) {
        if (not(in >> out[i])) {
            throw std::runtime_error(std::format(
                "Unexpected EOF while reading CEC rotation file '{}' at element {}", file_path.string(), i));
        }
    }
}

std::optional<std::string> find_first_valid_cec_dir(std::initializer_list<fs::path> candidates) {
    for (const fs::path &candidate : candidates) {
        if (has_cec_data_files(candidate)) {
            return fs::weakly_canonical(candidate).string();
        }
    }
    return std::nullopt;
}

bool parse_shift_row(const std::string &line, uint32_t dim, uint32_t row, const fs::path &file_path,
                     std::vector<double> &out) {
    std::istringstream iss(line);
    double first = 0.0;
    if (not(iss >> first)) {
        return false;
    }
    const std::size_t base = static_cast<std::size_t>(row) * dim;
    out[base] = first;
    for (uint32_t j = 1; j < dim; ++j) {
        if (not(iss >> out[base + j])) {
            throw std::runtime_error(
                std::format("Incomplete row {} in CEC shift file '{}'", row, file_path.string()));
        }
    }
    return true;
}

void load_shift_file(const fs::path &file_path, uint32_t dim, uint32_t rows, std::vector<double> &out) {
    std::ifstream in(file_path);
    if (not in) {
        throw std::runtime_error(std::format("Cannot open CEC shift file '{}'", file_path.string()));
    }
    out.resize(static_cast<std::size_t>(rows) * dim);
    if (rows == 1) {
        for (uint32_t j = 0; j < dim; ++j) {
            if (not(in >> out[j])) {
                throw std::runtime_error(
                    std::format("Unexpected EOF reading CEC shift file '{}'", file_path.string()));
            }
        }
        return;
    }

    std::string line;
    uint32_t row = 0;
    while (row < rows and std::getline(in, line)) {
        if (parse_shift_row(line, dim, row, file_path, out)) {
            ++row;
        }
    }
    if (row < rows) {
        throw std::runtime_error(
            std::format("Expected {} shift rows in '{}', found {}", rows, file_path.string(), row));
    }
}

void load_shuffle_file(const fs::path &file_path, std::size_t count, uint32_t dim, std::vector<int> &out) {
    std::ifstream in(file_path);
    if (not in) {
        throw std::runtime_error(std::format("Cannot open CEC shuffle file '{}'", file_path.string()));
    }
    out.resize(count);
    for (std::size_t i = 0; i < count; ++i) {
        int val = 0;
        if (not(in >> val)) {
            throw std::runtime_error(
                std::format("Unexpected EOF reading CEC shuffle file '{}'", file_path.string()));
        }
        if (val < 1 or std::cmp_greater(val, dim)) {
            throw std::runtime_error(std::format("Invalid 1-based shuffle index {} for D={} in '{}'", val,
                                                 dim, file_path.string()));
        }
        out[i] = val - 1;
    }
}

uint32_t shuffle_row_count(CecSuite suite, int function_id) noexcept {
    if (suite == CecSuite::Cec2017) {
        if (function_id >= 11 and function_id <= 20) {
            return 1;
        }
        if (function_id == 29 or function_id == 30) {
            return composition_component_count(suite, function_id);
        }
        return 0;
    }
    return (function_id >= 6 and function_id <= 8) ? 1U : 0U;
}

} // namespace

std::string resolve_cec_data_dir(CecSuite suite, std::string_view override_dir) {
    const std::string_view folder = suite_folder(suite);

    if (not override_dir.empty()) {
        const fs::path base(override_dir);
        if (const auto found = find_first_valid_cec_dir(
                {base, base / folder / "input_data", base / "input_data", base / folder});
            found.has_value()) {
            return *found;
        }
        throw std::runtime_error(
            std::format("CEC input_data not found under --cec-data-dir '{}'", override_dir));
    }

    if (const char *env_dir = std::getenv("HIPPO_CEC_DATA_DIR"); env_dir != nullptr and *env_dir != '\0') {
        const fs::path base(env_dir);
        if (const auto found = find_first_valid_cec_dir({base / folder / "input_data", base / folder, base});
            found.has_value()) {
            return *found;
        }
    }

    const fs::path rel = fs::path("third_party") / folder / "input_data";
    if (has_cec_data_files(rel)) {
        return fs::weakly_canonical(rel).string();
    }

    if (const auto exe_dir = executable_directory(); exe_dir.has_value()) {
        const fs::path exe_rel = *exe_dir / ".." / "third_party" / folder / "input_data";
        if (has_cec_data_files(exe_rel)) {
            return fs::weakly_canonical(exe_rel).string();
        }
    }

    throw std::runtime_error(std::format("Unable to locate {} input_data directory. Expected "
                                         "third_party/{}/input_data or pass --cec-data-dir.",
                                         folder, folder));
}

std::shared_ptr<const CecTransformData>
load_cec_transform_data(CecSuite suite, int function_id, uint32_t dimension, std::string_view override_dir) {
    const std::string resolved_dir = resolve_cec_data_dir(suite, override_dir);

    using CacheKey = std::tuple<CecSuite, int, uint32_t, std::string>;
    static std::mutex cache_mutex;
    static std::map<CacheKey, std::shared_ptr<const CecTransformData>> cache;

    const CacheKey key{suite, function_id, dimension, resolved_dir};
    {
        const std::scoped_lock lock(cache_mutex);
        if (const auto it = cache.find(key); it != cache.end()) {
            return it->second;
        }
    }

    auto data = std::make_shared<CecTransformData>();
    data->dimension = dimension;
    data->component_count = composition_component_count(suite, function_id);

    const fs::path dir(resolved_dir);
    const std::size_t mat_count = static_cast<std::size_t>(data->component_count) * dimension * dimension;
    load_rotation_file(dir / std::format("M_{}_D{}.txt", function_id, dimension), mat_count, data->rotation);
    load_shift_file(dir / std::format("shift_data_{}.txt", function_id), dimension, data->component_count,
                    data->shift);

    const uint32_t shuffle_rows = shuffle_row_count(suite, function_id);
    if (shuffle_rows > 0) {
        load_shuffle_file(dir / std::format("shuffle_data_{}_D{}.txt", function_id, dimension),
                          static_cast<std::size_t>(shuffle_rows) * dimension, dimension, data->shuffle);
    }

    const std::scoped_lock lock(cache_mutex);
    auto [it, inserted] = cache.emplace(key, data);
    return it->second;
}

} // namespace cec
