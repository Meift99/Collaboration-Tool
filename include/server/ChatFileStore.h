#pragma once

#include <QMutex>
#include <QSqlDatabase>
#include <QString>

class ChatFileStore {
public:
    // DB-backed metadata store for chat attachments.
    ChatFileStore();
    bool init(const QString &dbPath);
    bool addFile(const QString &kind, const QString &fileId, const QString &fileName);
    bool getFileMeta(const QString &fileId, QString &fileName, QString &kind) const;

private:
    bool openDatabase();
    bool ensureSchema();

    mutable QMutex m_mutex;
    QString m_dbPath;
    QSqlDatabase m_db;
};
