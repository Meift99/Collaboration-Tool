#include "server/TaskStore.h"

#include <QDir>
#include <QFileInfo>
#include <QSqlQuery>
#include <QJsonArray>
#include <QJsonObject>
#include <QSet>

namespace {
const QString kTaskConnectionName = "collab_tasks_db";

int statusRank(const QString &status) {
    if (status == "inprogress") {
        return 0;
    }
    if (status == "todo") {
        return 1;
    }
    if (status == "done") {
        return 2;
    }
    return 3;
}
}

TaskStore::TaskStore() {}

bool TaskStore::init(const QString &dbPath) {
    QMutexLocker lock(&m_mutex);
    m_dbPath = dbPath;
    if (!openDatabase()) {
        return false;
    }
    return ensureSchema();
}

QJsonArray TaskStore::snapshot() const {
    // Snapshot tasks from DB (sorted, with done tasks older than 7 days hidden).
    QMutexLocker lock(&m_mutex);
    QJsonArray arr;
    QSqlQuery query(m_db);
    query.exec(
        "SELECT id, title, details, status, priority, created_at, updated_at "
        "FROM tasks "
        "WHERE NOT (status = 'done' AND datetime(updated_at) <= datetime('now','-7 days')) "
        "ORDER BY "
        "CASE status "
        " WHEN 'inprogress' THEN 0 "
        " WHEN 'todo' THEN 1 "
        " WHEN 'done' THEN 2 "
        " ELSE 3 END, "
        "priority DESC, datetime(updated_at) DESC"
    );
    while (query.next()) {
        TaskItem item;
        item.id = query.value(0).toInt();
        item.title = query.value(1).toString();
        item.details = query.value(2).toString();
        item.status = query.value(3).toString();
        item.priority = query.value(4).toInt();
        item.createdAt = query.value(5).toString();
        item.updatedAt = query.value(6).toString();
        QJsonObject obj = toJson(item);
        obj["files"] = listTaskFilesLocked(item.id);
        arr.append(obj);
    }
    return arr;
}

TaskItem TaskStore::addTask(const QString &title, const QString &details, const QString &status,
                            int priority) {
    // Insert new task into DB.
    QMutexLocker lock(&m_mutex);
    TaskItem item;
    item.title = title;
    item.details = details;
    item.status = status;
    item.priority = priority;

    QSqlQuery query(m_db);
    query.prepare(
        "INSERT INTO tasks "
        "(title, details, status, priority, created_at, updated_at) "
        "VALUES (?, ?, ?, ?, datetime('now'), datetime('now'))"
    );
    query.addBindValue(title);
    query.addBindValue(details);
    query.addBindValue(status);
    query.addBindValue(priority);
    if (!query.exec()) {
        return item;
    }
    item.id = query.lastInsertId().toInt();

    QSqlQuery fetch(m_db);
    fetch.prepare(
        "SELECT created_at, updated_at FROM tasks WHERE id = ?"
    );
    fetch.addBindValue(item.id);
    if (fetch.exec() && fetch.next()) {
        item.createdAt = fetch.value(0).toString();
        item.updatedAt = fetch.value(1).toString();
    }
    return item;
}

bool TaskStore::updateStatus(int id, const QString &status, TaskItem &out) {
    // Update task status by id.
    QMutexLocker lock(&m_mutex);
    QSqlQuery query(m_db);
    query.prepare("UPDATE tasks SET status = ?, updated_at = datetime('now') WHERE id = ?");
    query.addBindValue(status);
    query.addBindValue(id);
    if (!query.exec()) {
        return false;
    }
    return fetchTask(id, out);
}

bool TaskStore::updateTask(int id, const QString &title, const QString &details, const QString &status,
                           int priority, TaskItem &out) {
    QMutexLocker lock(&m_mutex);
    QSqlQuery query(m_db);
    query.prepare(
        "UPDATE tasks SET title = ?, details = ?, status = ?, priority = ?, "
        "updated_at = datetime('now') WHERE id = ?"
    );
    query.addBindValue(title);
    query.addBindValue(details);
    query.addBindValue(status);
    query.addBindValue(priority);
    query.addBindValue(id);
    if (!query.exec()) {
        return false;
    }
    return fetchTask(id, out);
}

bool TaskStore::deleteTask(int id) {
    QMutexLocker lock(&m_mutex);
    QSqlQuery query(m_db);
    QSqlQuery files(m_db);
    files.prepare("DELETE FROM task_files WHERE task_id = ?");
    files.addBindValue(id);
    files.exec();
    query.prepare("DELETE FROM tasks WHERE id = ?");
    query.addBindValue(id);
    return query.exec();
}

bool TaskStore::getTask(int id, TaskItem &out) const {
    QMutexLocker lock(&m_mutex);
    return fetchTask(id, out);
}

bool TaskStore::addTaskFile(int taskId, const QString &kind, const QString &fileId,
                            const QString &fileName) {
    QMutexLocker lock(&m_mutex);
    QSqlQuery query(m_db);
    query.prepare(
        "INSERT INTO task_files (task_id, kind, file_id, file_name, created_at) "
        "VALUES (?, ?, ?, ?, datetime('now'))"
    );
    query.addBindValue(taskId);
    query.addBindValue(kind);
    query.addBindValue(fileId);
    query.addBindValue(fileName);
    return query.exec();
}

QJsonArray TaskStore::listTaskFiles(int taskId) const {
    QMutexLocker lock(&m_mutex);
    return listTaskFilesLocked(taskId);
}

QJsonArray TaskStore::listTaskFilesLocked(int taskId) const {
    QJsonArray files;
    QSqlQuery query(m_db);
    query.prepare("SELECT kind, file_id, file_name FROM task_files WHERE task_id = ? ORDER BY id ASC");
    query.addBindValue(taskId);
    if (!query.exec()) {
        return files;
    }
    while (query.next()) {
        QJsonObject obj;
        obj["kind"] = query.value(0).toString();
        obj["file_id"] = query.value(1).toString();
        obj["file_name"] = query.value(2).toString();
        files.append(obj);
    }
    return files;
}

bool TaskStore::removeTaskFile(const QString &fileId, QString &fileName) {
    QMutexLocker lock(&m_mutex);
    QSqlQuery find(m_db);
    find.prepare("SELECT file_name FROM task_files WHERE file_id = ?");
    find.addBindValue(fileId);
    if (!find.exec() || !find.next()) {
        return false;
    }
    fileName = find.value(0).toString();
    QSqlQuery del(m_db);
    del.prepare("DELETE FROM task_files WHERE file_id = ?");
    del.addBindValue(fileId);
    return del.exec();
}

bool TaskStore::openDatabase() {
    if (m_dbPath.isEmpty()) {
        return false;
    }
    QFileInfo info(m_dbPath);
    QDir().mkpath(info.absolutePath());

    if (QSqlDatabase::contains(kTaskConnectionName)) {
        m_db = QSqlDatabase::database(kTaskConnectionName);
    } else {
        m_db = QSqlDatabase::addDatabase("QSQLITE", kTaskConnectionName);
    }
    m_db.setDatabaseName(m_dbPath);
    return m_db.open();
}

bool TaskStore::ensureSchema() {
    QSqlQuery query(m_db);
    if (!query.exec(
        "CREATE TABLE IF NOT EXISTS tasks ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "title TEXT, "
        "details TEXT, "
        "status TEXT, "
        "priority INTEGER, "
        "created_at TEXT, "
        "updated_at TEXT"
        ")"
    )) {
        return false;
    }
    QSqlQuery files(m_db);
    if (!files.exec(
        "CREATE TABLE IF NOT EXISTS task_files ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "task_id INTEGER, "
        "kind TEXT, "
        "file_id TEXT, "
        "file_name TEXT, "
        "created_at TEXT"
        ")"
    )) {
        return false;
    }

    QSet<QString> columns;
    QSqlQuery pragma(m_db);
    if (pragma.exec("PRAGMA table_info(tasks)")) {
        while (pragma.next()) {
            columns.insert(pragma.value(1).toString());
        }
    }
    const QStringList required = {
        "id", "title", "details", "status", "priority",
        "created_at", "updated_at"
    };
    bool missing = false;
    for (const QString &col : required) {
        if (!columns.contains(col)) {
            missing = true;
            break;
        }
    }
    if (missing) {
        QSqlQuery drop(m_db);
        if (!drop.exec("DROP TABLE IF EXISTS tasks")) {
            return false;
        }
        QSqlQuery dropFiles(m_db);
        if (!dropFiles.exec("DROP TABLE IF EXISTS task_files")) {
            return false;
        }
        QSqlQuery recreate(m_db);
        if (!recreate.exec(
            "CREATE TABLE tasks ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "title TEXT, "
            "details TEXT, "
            "status TEXT, "
            "priority INTEGER, "
            "created_at TEXT, "
            "updated_at TEXT"
            ")"
        )) {
            return false;
        }
        QSqlQuery recreateFiles(m_db);
        return recreateFiles.exec(
            "CREATE TABLE task_files ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "task_id INTEGER, "
            "kind TEXT, "
            "file_id TEXT, "
            "file_name TEXT, "
            "created_at TEXT"
            ")"
        );
    }
    return true;
}

bool TaskStore::fetchTask(int id, TaskItem &out) const {
    QSqlQuery query(m_db);
    query.prepare(
        "SELECT id, title, details, status, priority, created_at, updated_at FROM tasks WHERE id = ?"
    );
    query.addBindValue(id);
    if (!query.exec() || !query.next()) {
        return false;
    }
    out.id = query.value(0).toInt();
    out.title = query.value(1).toString();
    out.details = query.value(2).toString();
    out.status = query.value(3).toString();
    out.priority = query.value(4).toInt();
    out.createdAt = query.value(5).toString();
    out.updatedAt = query.value(6).toString();
    return true;
}

QJsonObject TaskStore::toJson(const TaskItem &item) const {
    QJsonObject obj;
    obj["id"] = item.id;
    obj["title"] = item.title;
    obj["details"] = item.details;
    obj["status"] = item.status;
    obj["priority"] = item.priority;
    obj["created_at"] = item.createdAt;
    obj["updated_at"] = item.updatedAt;
    obj["status_rank"] = statusRank(item.status);
    return obj;
}
