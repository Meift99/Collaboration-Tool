#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QMutex>
#include <QString>
#include <QSqlDatabase>

struct TaskItem {
    int id;
    QString title;
    QString details;
    QString status;
    int priority = 3;
    QString createdAt;
    QString updatedAt;
};

class TaskStore {
public:
    // DB-backed task store with simple concurrency control.
    TaskStore();
    bool init(const QString &dbPath);
    QJsonArray snapshot() const;
    TaskItem addTask(const QString &title, const QString &details, const QString &status,
                     int priority);
    bool updateStatus(int id, const QString &status, TaskItem &out);
    bool updateTask(int id, const QString &title, const QString &details, const QString &status,
                    int priority, TaskItem &out);
    bool deleteTask(int id);
    bool getTask(int id, TaskItem &out) const;
    bool addTaskFile(int taskId, const QString &kind, const QString &fileId,
                     const QString &fileName);
    QJsonArray listTaskFiles(int taskId) const;
    bool removeTaskFile(const QString &fileId, QString &fileName);
    QJsonObject toJson(const TaskItem &item) const;

private:
    bool openDatabase();
    bool ensureSchema();
    bool fetchTask(int id, TaskItem &out) const;
    QJsonArray listTaskFilesLocked(int taskId) const;

    mutable QMutex m_mutex;
    QString m_dbPath;
    QSqlDatabase m_db;
};
