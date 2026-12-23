#pragma once

// Notes as a JSON file. Every function returns std::expected: either the
// value or a text that says what went wrong. Nothing throws and nothing is
// ignored.

#include "core/note.hpp"

#include <QString>

#include <expected>
#include <vector>

namespace storage {

std::expected<void, QString> saveJson(const QString& path, const std::vector<notes::Note>& list);
std::expected<std::vector<notes::Note>, QString> loadJson(const QString& path);

}  // namespace storage
