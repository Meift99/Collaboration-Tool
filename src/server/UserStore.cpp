#include "server/UserStore.h"

#include "shared/Auth.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlQuery>
#include <QJsonArray>
#include <QJsonObject>

namespace {
const QString kDefaultPassword = "11111111";
const QString kConnectionName = "collab_users_db";
}

bool UserStore::load(const QString &dbPath) {
    // Initialize database storage and ensure admin exists.
    QMutexLocker lock(&m_mutex);
    m_dbPath = dbPath;

    if (!openDatabase()) {
        return false;
    }
    if (!ensureSchema()) {
        return false;
    }
    ensureAdmin();
    return true;
}

bool UserStore::save() const {
    // DB-backed storage persists immediately.
    return true;
}

UserStore::LoginStatus UserStore::validateLogin(const QString &userId, const QString &password,
                                                UserRecord &out) const {
    // Check the provided credentials against the stored hash.
    QMutexLocker lock(&m_mutex);
    if (!fetchUser(userId, out)) {
        return LoginStatus::UserNotFound;
    }
    if (out.disabled) {
        return LoginStatus::Disabled;
    }
    const QString hash = Auth::hashPassword(password);
    if (out.passwordHash != hash) {
        return LoginStatus::WrongPassword;
    }
    return LoginStatus::Ok;
}

bool UserStore::updateProfile(const QString &userId, const QString &nickname, const QString &bio,
                              UserRecord &out) {
    // Update nickname and bio for a user.
    QMutexLocker lock(&m_mutex);
    if (!m_db.isOpen()) {
        return false;
    }
    const QString safeNickname = nickname.trimmed().isEmpty() ? userId : nickname.trimmed();
    QSqlQuery query(m_db);
    query.prepare("UPDATE users SET nickname = ?, bio = ?, updated_at = datetime('now') "
                  "WHERE user_id = ?");
    query.addBindValue(safeNickname);
    query.addBindValue(bio);
    query.addBindValue(userId);
    if (!query.exec()) {
        return false;
    }
    return fetchUser(userId, out);
}

bool UserStore::changePassword(const QString &userId, const QString &oldPassword,
                               const QString &newPassword, QString &error, UserRecord &out) {
    // Validate current password, enforce policy, then save new hash.
    QMutexLocker lock(&m_mutex);
    UserRecord record;
    if (!fetchUser(userId, record)) {
        error = "User not found";
        return false;
    }
    if (record.passwordHash != Auth::hashPassword(oldPassword)) {
        error = "Old password incorrect";
        return false;
    }
    if (!Auth::isPasswordValid(newPassword)) {
        error = "Password must be 8-16 chars with uppercase, lowercase and digit";
        return false;
    }
    QSqlQuery query(m_db);
    query.prepare("UPDATE users SET password_hash = ?, must_change_password = 0, "
                  "updated_at = datetime('now') WHERE user_id = ?");
    query.addBindValue(Auth::hashPassword(newPassword));
    query.addBindValue(userId);
    if (!query.exec()) {
        error = "Failed to update password";
        return false;
    }
    return fetchUser(userId, out);
}

bool UserStore::createUser(const QString &userId, const QString &role, QString &error) {
    // Create a new user with the default password.
    QMutexLocker lock(&m_mutex);
    if (userId.trimmed().isEmpty()) {
        error = "User id cannot be empty";
        return false;
    }
    UserRecord existing;
    if (fetchUser(userId, existing)) {
        error = "User already exists";
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("INSERT INTO users "
                  "(user_id, password_hash, nickname, bio, role, must_change_password, disabled, "
                  "created_at, updated_at) VALUES (?, ?, ?, ?, ?, ?, ?, datetime('now'), datetime('now'))");
    query.addBindValue(userId);
    query.addBindValue(Auth::hashPassword(kDefaultPassword));
    query.addBindValue(userId);
    query.addBindValue("");
    query.addBindValue(role.isEmpty() ? "user" : role);
    query.addBindValue(1);
    query.addBindValue(0);
    if (!query.exec()) {
        error = "Failed to create user";
        return false;
    }
    return true;
}

QJsonArray UserStore::listUsers() const {
    QMutexLocker lock(&m_mutex);
    QJsonArray users;
    QSqlQuery query(m_db);
    if (!query.exec("SELECT user_id, role, disabled FROM users ORDER BY user_id")) {
        return users;
    }
    while (query.next()) {
        QJsonObject obj;
        obj["user_id"] = query.value(0).toString();
        obj["role"] = query.value(1).toString();
        obj["disabled"] = query.value(2).toInt() != 0;
        users.append(obj);
    }
    return users;
}

bool UserStore::setUserEnabled(const QString &userId, bool enabled, QString &error) {
    QMutexLocker lock(&m_mutex);
    UserRecord record;
    if (!fetchUser(userId, record)) {
        error = "User not found";
        return false;
    }
    if (record.role == "admin") {
        error = "Cannot disable admin";
        return false;
    }
    QSqlQuery query(m_db);
    query.prepare("UPDATE users SET disabled = ?, updated_at = datetime('now') WHERE user_id = ?");
    query.addBindValue(enabled ? 0 : 1);
    query.addBindValue(userId);
    if (!query.exec()) {
        error = "Failed to update user";
        return false;
    }
    return true;
}

bool UserStore::openDatabase() {
    if (m_dbPath.isEmpty()) {
        return false;
    }
    QFileInfo info(m_dbPath);
    QDir().mkpath(info.absolutePath());

    if (QSqlDatabase::contains(kConnectionName)) {
        m_db = QSqlDatabase::database(kConnectionName);
    } else {
        m_db = QSqlDatabase::addDatabase("QSQLITE", kConnectionName);
    }
    m_db.setDatabaseName(m_dbPath);
    return m_db.open();
}

bool UserStore::ensureSchema() {
    if (!m_db.isOpen()) {
        return false;
    }
    QSqlQuery query(m_db);
    return query.exec(
        "CREATE TABLE IF NOT EXISTS users ("
        "user_id TEXT PRIMARY KEY, "
        "password_hash TEXT NOT NULL, "
        "nickname TEXT, "
        "bio TEXT, "
        "role TEXT, "
        "must_change_password INTEGER, "
        "disabled INTEGER, "
        "created_at TEXT, "
        "updated_at TEXT"
        ")"
    );
}

bool UserStore::fetchUser(const QString &userId, UserRecord &out) const {
    if (!m_db.isOpen() || userId.trimmed().isEmpty()) {
        return false;
    }
    QSqlQuery query(m_db);
    query.prepare("SELECT user_id, password_hash, nickname, bio, role, must_change_password, disabled "
                  "FROM users WHERE user_id = ?");
    query.addBindValue(userId);
    if (!query.exec() || !query.next()) {
        return false;
    }
    out.userId = query.value(0).toString();
    out.passwordHash = query.value(1).toString();
    out.nickname = query.value(2).toString();
    out.bio = query.value(3).toString();
    out.role = query.value(4).toString();
    out.mustChangePassword = query.value(5).toInt() != 0;
    out.disabled = query.value(6).toInt() != 0;
    if (out.nickname.trimmed().isEmpty()) {
        out.nickname = out.userId;
    }
    return true;
}

void UserStore::ensureAdmin() {
    // Ensure an admin user exists with default credentials.
    UserRecord record;
    if (fetchUser("admin", record)) {
        return;
    }
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO users "
                  "(user_id, password_hash, nickname, bio, role, must_change_password, disabled, "
                  "created_at, updated_at) VALUES (?, ?, ?, ?, ?, ?, ?, datetime('now'), datetime('now'))");
    query.addBindValue("admin");
    query.addBindValue(Auth::hashPassword(kDefaultPassword));
    query.addBindValue("Administrator");
    query.addBindValue("");
    query.addBindValue("admin");
    query.addBindValue(1);
    query.addBindValue(0);
    query.exec();
}
