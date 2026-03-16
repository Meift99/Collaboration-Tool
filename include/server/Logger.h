#pragma once

#include <QFile>
#include <QMutex>
#include <QString>

class Logger {
public:
    // Singleton access for thread-safe logging.
    static Logger &instance();
    void init(const QString &path);
    void info(const QString &message);

private:
    // Internal helpers and state.
    Logger() = default;
    void writeLocked(const QString &level, const QString &message);

    QMutex m_mutex;
    QFile m_file;
};
