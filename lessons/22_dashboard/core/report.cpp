#include "core/report.hpp"

#include <format>
#include <fstream>
#include <system_error>

namespace dash {

namespace {

std::string quoted(const std::string& text)
{
    if (text.find_first_of(",\"\n") == std::string::npos) {
        return text;
    }
    std::string result = "\"";
    for (const char c : text) {
        result += c;
        if (c == '"') {
            result += '"';  // a quote inside quotes is written twice
        }
    }
    return result + '"';
}

}  // namespace

std::string toCsv(const std::vector<SensorSummary>& summaries)
{
    std::string text = "name,unit,samples,mean,minimum,maximum,alarm,dropped\n";
    for (const SensorSummary& s : summaries) {
        text += std::format("{},{},{},{:.2f},{:.2f},{:.2f},{},{}\n", quoted(s.name), quoted(s.unit), s.samples, s.mean,
                            s.minimum, s.maximum, s.alarm ? "yes" : "no", s.dropped);
    }
    return text;
}

std::expected<std::filesystem::path, std::string> writeCsv(const std::filesystem::path& folder,
                                                           std::string_view fileName,
                                                           const std::vector<SensorSummary>& summaries)
{
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    if (error) {
        return std::unexpected{"The folder could not be created: " + error.message()};
    }

    const std::filesystem::path path = folder / fileName;
    std::ofstream file{path, std::ios::binary | std::ios::trunc};
    if (!file) {
        return std::unexpected{"The file could not be opened for writing"};
    }
    file << toCsv(summaries);
    file.close();
    if (!file) {
        return std::unexpected{"The file could not be written"};
    }
    return path;
}

}  // namespace dash
