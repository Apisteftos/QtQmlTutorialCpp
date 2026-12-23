#include "backend/json_store.hpp"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace storage {

namespace {
constexpr int formatVersion = 1;
}

std::expected<void, QString> saveJson(const QString& path, const std::vector<notes::Note>& list)
{
    QJsonArray array;
    for (const notes::Note& note : list) {
        array.append(QJsonObject{
            {QStringLiteral("id"), static_cast<qint64>(note.id)},
            {QStringLiteral("title"), QString::fromStdString(note.title)},
            {QStringLiteral("body"), QString::fromStdString(note.body)},
            {QStringLiteral("created"), static_cast<qint64>(note.created)},
        });
    }
    const QJsonObject root{{QStringLiteral("version"), formatVersion}, {QStringLiteral("notes"), array}};

    // QSaveFile writes to a temporary file and renames it when commit() succeeds.
    // A crash or a full disk never leaves a half written file in place of the old one.
    QSaveFile file{path};
    if (!file.open(QIODevice::WriteOnly)) {
        return std::unexpected{QStringLiteral("Cannot write %1: %2").arg(path, file.errorString())};
    }
    file.write(QJsonDocument{root}.toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        return std::unexpected{QStringLiteral("Cannot finish writing %1: %2").arg(path, file.errorString())};
    }
    return {};
}

std::expected<std::vector<notes::Note>, QString> loadJson(const QString& path)
{
    QFile file{path};
    if (!file.open(QIODevice::ReadOnly)) {
        return std::unexpected{QStringLiteral("Cannot read %1: %2").arg(path, file.errorString())};
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        return std::unexpected{QStringLiteral("The file is not valid JSON (%1 at byte %2)")
                                   .arg(parseError.errorString())
                                   .arg(parseError.offset)};
    }

    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("version")).toInt() != formatVersion) {
        return std::unexpected{QStringLiteral("Unsupported file version")};
    }
    if (!root.value(QStringLiteral("notes")).isArray()) {
        return std::unexpected{QStringLiteral("The file has no list of notes")};
    }

    std::vector<notes::Note> result;
    for (const QJsonValue& value : root.value(QStringLiteral("notes")).toArray()) {
        const QJsonObject object = value.toObject();
        notes::Note note;
        note.id = object.value(QStringLiteral("id")).toInteger();
        note.title = object.value(QStringLiteral("title")).toString().toStdString();
        note.body = object.value(QStringLiteral("body")).toString().toStdString();
        note.created = object.value(QStringLiteral("created")).toInteger();
        if (!notes::isValid(note)) {
            return std::unexpected{QStringLiteral("A note in the file has no title")};
        }
        result.push_back(std::move(note));
    }
    return result;
}

}  // namespace storage
