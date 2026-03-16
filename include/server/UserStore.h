#pragma once

#include <QMutex>
#include <QString>
#include <QSqlDatabase>
#include <QJsonArray>
#include <QJsonObject>

struct UserRecord {
    QString userId;
    QString passwordHash;
    QString nickname;
    QString bio;
    QString role;
    bool mustChangePassword = true;
    bool disabled = false;
};

class UserStore {
public:
    // Load users from a database and ensure admin exists.
    bool load(const QString &dbPath);
    // No-op for DB-backed storage (kept for API symmetry).
    bool save() const;

    enum class LoginStatus {
        Ok,
        UserNotFound,
        WrongPassword,
        Disabled
    };

    // Validate login credentials.
    LoginStatus validateLogin(const QString &userId, const QString &password, UserRecord &out) const;
    // Update profile fields for a user.
    bool updateProfile(const QString &userId, const QString &nickname, const QString &bio,
                       UserRecord &out);
    // Change password with validation.
    bool changePassword(const QString &userId, const QString &oldPassword,
                        const QString &newPassword, QString &error, UserRecord &out);
    // Admin: create a new user with default password.
    bool createUser(const QString &userId, const QString &role, QString &error);
    // Admin: list all users.
    QJsonArray listUsers() const;
    // Admin: enable or disable a user.
    bool setUserEnabled(const QString &userId, bool enabled, QString &error);

private:
    bool openDatabase();
    bool ensureSchema();
    bool fetchUser(const QString &userId, UserRecord &out) const;
    void ensureAdmin();

    QString m_dbPath;
    QSqlDatabase m_db;
    mutable QMutex m_mutex;
};
