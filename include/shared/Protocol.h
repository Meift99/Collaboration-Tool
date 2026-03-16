#pragma once

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

namespace Protocol {

// Serialize a JSON message as a single-line payload.
inline QByteArray serialize(const QJsonObject &obj) {
    QJsonDocument doc(obj);
    QByteArray data = doc.toJson(QJsonDocument::Compact);
    data.append('\n');
    return data;
}

// Parse a single JSON line into an object.
inline bool tryParseLine(const QByteArray &line, QJsonObject &out) {
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(line, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return false;
    }
    out = doc.object();
    return true;
}

// Server -> client: chat message with resolved display name.
inline QJsonObject makeChat(const QString &user, const QString &text, const QString &timestamp,
                            const QJsonArray &files) {
    QJsonObject obj;
    obj["type"] = "message";
    obj["user"] = user;
    obj["text"] = text;
    obj["ts"] = timestamp;
    obj["files"] = files;
    return obj;
}

// Client -> server: chat message payload.
inline QJsonObject makeChatSend(const QString &text, const QJsonArray &files) {
    QJsonObject obj;
    obj["type"] = "message";
    obj["text"] = text;
    obj["files"] = files;
    return obj;
}

// Client -> server: login request.
inline QJsonObject makeLogin(const QString &userId, const QString &password) {
    QJsonObject obj;
    obj["type"] = "login";
    obj["user_id"] = userId;
    obj["password"] = password;
    return obj;
}

// Server -> client: login result.
inline QJsonObject makeLoginResult(bool ok, const QString &message, const QString &nickname,
                                   const QString &bio, bool mustChangePassword, const QString &role) {
    QJsonObject obj;
    obj["type"] = "login_result";
    obj["ok"] = ok;
    obj["message"] = message;
    obj["nickname"] = nickname;
    obj["bio"] = bio;
    obj["must_change_password"] = mustChangePassword;
    obj["role"] = role;
    return obj;
}

// Client -> server: update profile.
inline QJsonObject makeProfileUpdate(const QString &nickname, const QString &bio) {
    QJsonObject obj;
    obj["type"] = "profile_update";
    obj["nickname"] = nickname;
    obj["bio"] = bio;
    return obj;
}

// Server -> client: profile update result.
inline QJsonObject makeProfileResult(bool ok, const QString &message, const QString &nickname,
                                     const QString &bio) {
    QJsonObject obj;
    obj["type"] = "profile_result";
    obj["ok"] = ok;
    obj["message"] = message;
    obj["nickname"] = nickname;
    obj["bio"] = bio;
    return obj;
}

// Client -> server: change password.
inline QJsonObject makePasswordChange(const QString &oldPassword, const QString &newPassword) {
    QJsonObject obj;
    obj["type"] = "password_change";
    obj["old_password"] = oldPassword;
    obj["new_password"] = newPassword;
    return obj;
}

// Server -> client: change password result.
inline QJsonObject makePasswordResult(bool ok, const QString &message, bool mustChangePassword) {
    QJsonObject obj;
    obj["type"] = "password_result";
    obj["ok"] = ok;
    obj["message"] = message;
    obj["must_change_password"] = mustChangePassword;
    return obj;
}

// Admin -> server: create user.
inline QJsonObject makeAdminCreateUser(const QString &userId, const QString &role) {
    QJsonObject obj;
    obj["type"] = "admin_create_user";
    obj["user_id"] = userId;
    obj["role"] = role;
    return obj;
}

// Server -> admin: create user result.
inline QJsonObject makeAdminCreateUserResult(bool ok, const QString &message) {
    QJsonObject obj;
    obj["type"] = "admin_create_user_result";
    obj["ok"] = ok;
    obj["message"] = message;
    return obj;
}

// Admin -> server: request user list.
inline QJsonObject makeAdminUserListRequest() {
    QJsonObject obj;
    obj["type"] = "admin_user_list";
    return obj;
}

// Server -> admin: user list response.
inline QJsonObject makeAdminUserListResult(const QJsonArray &users) {
    QJsonObject obj;
    obj["type"] = "admin_user_list_result";
    obj["users"] = users;
    return obj;
}

// Admin -> server: enable/disable user.
inline QJsonObject makeAdminSetUserStatus(const QString &userId, bool enabled) {
    QJsonObject obj;
    obj["type"] = "admin_set_user_status";
    obj["user_id"] = userId;
    obj["enabled"] = enabled;
    return obj;
}

// Server -> admin: set status result.
inline QJsonObject makeAdminSetUserStatusResult(bool ok, const QString &message) {
    QJsonObject obj;
    obj["type"] = "admin_set_user_status_result";
    obj["ok"] = ok;
    obj["message"] = message;
    return obj;
}

// Server -> client: full task list snapshot.
inline QJsonObject makeTaskList(const QJsonArray &tasks) {
    QJsonObject obj;
    obj["type"] = "task_list";
    obj["tasks"] = tasks;
    return obj;
}

// Client -> server: update task status request.
inline QJsonObject makeTaskStatusUpdate(int id, const QString &status) {
    QJsonObject obj;
    obj["type"] = "task_update";
    obj["id"] = id;
    obj["status"] = status;
    return obj;
}

// Server -> client: task updated.
inline QJsonObject makeTaskUpdate(const QJsonObject &task) {
    QJsonObject obj;
    obj["type"] = "task_update";
    obj["task"] = task;
    return obj;
}

// Server -> client: task added.
inline QJsonObject makeTaskAdd(const QJsonObject &task) {
    QJsonObject obj;
    obj["type"] = "task_add";
    obj["task"] = task;
    return obj;
}

// Server -> client: system message (join/leave/etc).
inline QJsonObject makeSystem(const QString &text) {
    QJsonObject obj;
    obj["type"] = "system";
    obj["text"] = text;
    return obj;
}

} // namespace Protocol
