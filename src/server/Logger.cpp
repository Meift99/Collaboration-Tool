#include "server/Logger.h"

#include <QDateTime>
#include <QTextStream>

Logger &Logger::instance() {
    // Static singleton instance.
    static Logger inst;
    return inst;
}

void Logger::init(const QString &path) {
    // Open the log file once.
    QMutexLocker lock(&m_mutex);
    if (m_file.isOpen()) {
        return;
    }
    m_file.setFileName(path);
    m_file.open(QIODevice::Append | QIODevice::Text);
}

void Logger::info(const QString &message) {
    // Convenience info-level log.
    writeLocked("INFO", message);
}

void Logger::writeLocked(const QString &level, const QString &message) {
    // Write a single log line with a timestamp.
    QMutexLocker lock(&m_mutex);
    if (!m_file.isOpen()) {
        return;
    }
    QTextStream out(&m_file);
    const QString ts = QDateTime::currentDateTime().toString(Qt::ISODate);
    out << ts << " [" << level << "] " << message << "\n";
    out.flush();
}
