#pragma once

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

namespace Config {

// Load a JSON object from disk; returns empty object on error.
inline QJsonObject loadJson(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    const QByteArray data = file.readAll();
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return {};
    }
    return doc.object();
}

// Read a string with a fallback default.
inline QString getString(const QJsonObject &obj, const QString &key, const QString &fallback) {
    const auto val = obj.value(key);
    return val.isString() ? val.toString() : fallback;
}

// Read an integer with a fallback default.
inline int getInt(const QJsonObject &obj, const QString &key, int fallback) {
    const auto val = obj.value(key);
    return val.isDouble() ? val.toInt() : fallback;
}

} // namespace Config
