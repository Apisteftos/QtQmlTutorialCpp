#pragma once

// The report of the dashboard as a CSV file. Plain C++23, no Qt.

#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace dash {

struct SensorSummary {
    std::string name;
    std::string unit;
    std::size_t samples = 0;
    double mean = 0.0;
    double minimum = 0.0;
    double maximum = 0.0;
    bool alarm = false;
    std::uint64_t dropped = 0;
};

// The text of the file: a header line and one line per sensor. A name with a
// comma or a quote is put in quotes, as CSV requires.
std::string toCsv(const std::vector<SensorSummary>& summaries);

// Creates the folder when needed and writes the file. Returns the path of the
// file, or a readable error. It blocks, so call it from a worker thread.
std::expected<std::filesystem::path, std::string> writeCsv(const std::filesystem::path& folder,
                                                           std::string_view fileName,
                                                           const std::vector<SensorSummary>& summaries);

}  // namespace dash
