#include "server/ChatFileStore.h"

#include <QDir>
#include <QFileInfo>
#include <QMutexLocker>
#include <QSqlQuery>
#include <QVariant>

namespace {
const QString kChatConnectionName = "collab_chat_db";
}

ChatFileStore::ChatFileStore() {}

bool ChatFileStore::init(const QString &dbPath) {
    // Initialize the chat attachment metadata database.
    QMutexLocker lock(&m_mutex);
    m_dbPath = dbPath;
    if (!openDatabase()) {
        return false;
    }
    return ensureSchema();
}

bool ChatFileStore::addFile(const QString &kind, const QString &fileId, const QString &fileName) {
    // Record a chat attachment row.
    QMutexLocker lock(&m_mutex);
    QSqlQuery query(m_db);
    query.prepare(
        "INSERT INTO chat_files (kind, file_id, file_name, created_at) "
        "VALUES (?, ?, ?, datetime('now'))"
    );
    query.addBindValue(kind);
    query.addBindValue(fileId);
    query.addBindValue(fileName);
    return query.exec();
}

bool ChatFileStore::getFileMeta(const QString &fileId, QString &fileName, QString &kind) const {
    // Fetch attachment metadata for validation.
    QMutexLocker lock(&m_mutex);
    QSqlQuery query(m_db);
    query.prepare("SELECT file_name, kind FROM chat_files WHERE file_id = ? LIMIT 1");
    query.addBindValue(fileId);
    if (!query.exec() || !query.next()) {
        return false;
    }
    fileName = query.value(0).toString();
    kind = query.value(1).toString();
    return true;
}

bool ChatFileStore::openDatabase() {
    if (m_dbPath.isEmpty()) {
        return false;
    }
    QFileInfo info(m_dbPath);
    QDir().mkpath(info.absolutePath());

    if (QSqlDatabase::contains(kChatConnectionName)) {
        m_db = QSqlDatabase::database(kChatConnectionName);
    } else {
        m_db = QSqlDatabase::addDatabase("QSQLITE", kChatConnectionName);
    }
    m_db.setDatabaseName(m_dbPath);
    return m_db.open();
}

bool ChatFileStore::ensureSchema() {
    QSqlQuery query(m_db);
    return query.exec(
        "CREATE TABLE IF NOT EXISTS chat_files ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "kind TEXT, "
        "file_id TEXT, "
        "file_name TEXT, "
        "created_at TEXT"
        ")"
    );
}
