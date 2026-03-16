#include "server/Server.h"

#include "shared/Protocol.h"
#include "server/Logger.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QUuid>
#include <QThread>
#include <QDateTime>

namespace {
QString normalizeStatus(const QString &status) {
    const QString lowered = status.trimmed().toLower();
    if (lowered == "inprogress") {
        return "inprogress";
    }
    if (lowered == "done") {
        return "done";
    }
    return "todo";
}
}

Server::Server(QObject *parent) : QTcpServer(parent) {}

void Server::setTlsConfig(const TlsConfig &config) {
    m_tls = config;
}

void Server::setUploadsPath(const QString &path) {
    m_uploadsPath = path;
}

bool Server::initUserStore(const QString &dbPath) {
    return m_users.load(dbPath);
}

bool Server::initTaskStore(const QString &dbPath) {
    return m_tasks.init(dbPath);
}

bool Server::initChatStore(const QString &dbPath) {
    return m_chatFiles.init(dbPath);
}

bool Server::start(quint16 port) {
    // Start listening on the given port.
    const bool ok = listen(QHostAddress::Any, port);
    if (ok) {
        Logger::instance().info(QString("Server listening on port %1").arg(port));
    }
    return ok;
}

void Server::incomingConnection(qintptr socketDescriptor) {
    // Create a thread + session for each incoming client.
    auto *thread = new QThread(this);
    auto *session = new ClientSession(socketDescriptor, m_tls);
    session->moveToThread(thread);

    connect(thread, &QThread::started, session, &ClientSession::start);
    connect(session, &ClientSession::loginRequested, this, &Server::onLogin, Qt::QueuedConnection);
    connect(session, &ClientSession::chatReceived, this, &Server::onChat, Qt::QueuedConnection);
    connect(session, &ClientSession::taskAddReceived, this, &Server::onTaskAdd, Qt::QueuedConnection);
    connect(session, &ClientSession::taskUpdateReceived, this, &Server::onTaskUpdate, Qt::QueuedConnection);
    connect(session, &ClientSession::taskEditReceived, this, &Server::onTaskEdit, Qt::QueuedConnection);
    connect(session, &ClientSession::taskDeleteReceived, this, &Server::onTaskDelete, Qt::QueuedConnection);
    connect(session, &ClientSession::taskFileRequest, this, &Server::onTaskFileRequest, Qt::QueuedConnection);
    connect(session, &ClientSession::chatFileRequest, this, &Server::onChatFileRequest, Qt::QueuedConnection);
    connect(session, &ClientSession::disconnected, this, &Server::onDisconnected, Qt::QueuedConnection);
    connect(session, &ClientSession::profileUpdateRequested, this, &Server::onProfileUpdate, Qt::QueuedConnection);
    connect(session, &ClientSession::passwordChangeRequested, this, &Server::onPasswordChange, Qt::QueuedConnection);
    connect(session, &ClientSession::adminCreateUserRequested, this, &Server::onAdminCreateUser, Qt::QueuedConnection);
    connect(session, &ClientSession::adminListUsersRequested, this, &Server::onAdminListUsers, Qt::QueuedConnection);
    connect(session, &ClientSession::adminSetUserStatusRequested, this, &Server::onAdminSetUserStatus, Qt::QueuedConnection);
    connect(session, &ClientSession::disconnected, thread, &QThread::quit, Qt::QueuedConnection);

    connect(thread, &QThread::finished, session, &QObject::deleteLater);
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);

    {
        QMutexLocker lock(&m_mutex);
        m_sessions.append(session);
    }

    thread->start();
}

void Server::onLogin(ClientSession *session, const QString &userId, const QString &password) {
    // Validate credentials and return login result.
    UserRecord record;
    const auto status = m_users.validateLogin(userId, password, record);
    if (status != UserStore::LoginStatus::Ok) {
        QString message = "Invalid credentials";
        if (status == UserStore::LoginStatus::UserNotFound) {
            message = "Invalid user id";
        } else if (status == UserStore::LoginStatus::WrongPassword) {
            message = "Incorrect password";
        } else if (status == UserStore::LoginStatus::Disabled) {
            message = "Account disabled";
        }
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makeLoginResult(false, message,
                                                                              "", "", true, "")));
        return;
    }

    session->setAuthenticated(record.userId, record.nickname, record.role, record.mustChangePassword);
    Logger::instance().info(QString("Client logged in: %1").arg(record.userId));

    QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                              Q_ARG(QJsonObject, Protocol::makeLoginResult(true, "OK",
                                                                          record.nickname, record.bio,
                                                                          record.mustChangePassword,
                                                                          record.role)));

    if (!record.mustChangePassword) {
        sendTaskList(session);
        broadcast(Protocol::makeSystem(QString("%1 joined").arg(record.nickname)));
    }
}

void Server::onChat(ClientSession *session, const QString &text, const QJsonArray &files) {
    // Broadcast chat messages.
    if (!session->isAuthenticated() || session->mustChangePassword()) {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makeSystem("Please change your password first")));
        return;
    }
    if (text.trimmed().isEmpty() && files.isEmpty()) {
        return;
    }
    QJsonArray filePayload;
    for (const QJsonValue &val : files) {
        const QJsonObject obj = val.toObject();
        const QString kind = obj.value("kind").toString();
        if (kind != "image" && kind != "attachment") {
            continue;
        }
        QString savedName;
        const QString fileId = saveUploadedFile(obj.value("data").toString(),
                                                obj.value("file_name").toString(),
                                                savedName);
        if (fileId.isEmpty()) {
            continue;
        }
        m_chatFiles.addFile(kind, fileId, savedName);
        QJsonObject out;
        out["kind"] = kind;
        out["file_id"] = fileId;
        out["file_name"] = savedName;
        filePayload.append(out);
    }
    Logger::instance().info(QString("Message from %1: %2").arg(session->userId(), text));
    const QString ts = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    broadcast(Protocol::makeChat(session->nickname(), text, ts, filePayload));
}

void Server::onTaskAdd(ClientSession *session, const QString &title, const QString &details,
                       const QString &status, int priority, const QJsonArray &files) {
    // Add a task and broadcast it.
    if (!session->isAuthenticated() || session->mustChangePassword()) {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makeSystem("Please change your password first")));
        return;
    }
    if (session->role() != "admin") {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makeSystem("Admin role required")));
        return;
    }
    const QString safeTitle = title.trimmed();
    if (safeTitle.isEmpty()) {
        return;
    }
    const QString safeStatus = normalizeStatus(status);
    int safePriority = priority;
    if (safePriority < 1) {
        safePriority = 1;
    } else if (safePriority > 5) {
        safePriority = 5;
    }
    TaskItem item = m_tasks.addTask(safeTitle, details, safeStatus, safePriority);
    for (const QJsonValue &val : files) {
        const QJsonObject obj = val.toObject();
        const QString kind = obj.value("kind").toString();
        if (kind != "image" && kind != "attachment") {
            continue;
        }
        QString savedName;
        const QString fileId = saveUploadedFile(obj.value("data").toString(),
                                                obj.value("file_name").toString(),
                                                savedName);
        if (!fileId.isEmpty()) {
            m_tasks.addTaskFile(item.id, kind, fileId, savedName);
        }
    }
    Logger::instance().info(QString("Task added: %1").arg(safeTitle));
    QJsonObject payload = m_tasks.toJson(item);
    payload["files"] = m_tasks.listTaskFiles(item.id);
    broadcast(Protocol::makeTaskAdd(payload));
}

void Server::onTaskUpdate(ClientSession *session, int id, const QString &status) {
    // Update task status and broadcast changes.
    if (!session->isAuthenticated() || session->mustChangePassword()) {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makeSystem("Please change your password first")));
        return;
    }
    if (session->role() != "admin") {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makeSystem("Admin role required")));
        return;
    }
    TaskItem updated;
    const QString safeStatus = normalizeStatus(status);
    if (m_tasks.updateStatus(id, safeStatus, updated)) {
        Logger::instance().info(QString("Task %1 updated to %2").arg(id).arg(safeStatus));
        QJsonObject payload = m_tasks.toJson(updated);
        payload["files"] = m_tasks.listTaskFiles(updated.id);
        broadcast(Protocol::makeTaskUpdate(payload));
    }
}

void Server::onTaskEdit(ClientSession *session, int id, const QString &title, const QString &details,
                        const QString &status, int priority, const QJsonArray &files,
                        const QJsonArray &removeFiles) {
    if (!session->isAuthenticated() || session->mustChangePassword()) {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makeSystem("Please change your password first")));
        return;
    }
    if (session->role() != "admin") {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makeSystem("Admin role required")));
        return;
    }
    TaskItem existing;
    if (!m_tasks.getTask(id, existing)) {
        return;
    }

    const QString safeTitle = title.trimmed().isEmpty() ? existing.title : title.trimmed();
    const QString safeStatus = normalizeStatus(status);
    int safePriority = priority;
    if (safePriority < 1) {
        safePriority = 1;
    } else if (safePriority > 5) {
        safePriority = 5;
    }

    TaskItem updated;
    if (m_tasks.updateTask(id, safeTitle, details, safeStatus, safePriority, updated)) {
        for (const QJsonValue &val : removeFiles) {
            const QJsonObject obj = val.toObject();
            const QString fileId = obj.value("file_id").toString();
            if (fileId.isEmpty()) {
                continue;
            }
            QString fileName;
            if (m_tasks.removeTaskFile(fileId, fileName)) {
                if (!fileName.isEmpty()) {
                    QFile::remove(buildFilePath(fileId, fileName));
                }
            }
        }
        for (const QJsonValue &val : files) {
            const QJsonObject obj = val.toObject();
            const QString kind = obj.value("kind").toString();
            if (kind != "image" && kind != "attachment") {
                continue;
            }
            QString savedName;
            const QString fileId = saveUploadedFile(obj.value("data").toString(),
                                                    obj.value("file_name").toString(),
                                                    savedName);
            if (!fileId.isEmpty()) {
                m_tasks.addTaskFile(id, kind, fileId, savedName);
            }
        }
        QJsonObject payload = m_tasks.toJson(updated);
        payload["files"] = m_tasks.listTaskFiles(updated.id);
        broadcast(Protocol::makeTaskUpdate(payload));
    }
}

void Server::onTaskDelete(ClientSession *session, int id) {
    if (!session->isAuthenticated() || session->mustChangePassword()) {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makeSystem("Please change your password first")));
        return;
    }
    if (session->role() != "admin") {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makeSystem("Admin role required")));
        return;
    }
    TaskItem existing;
    if (!m_tasks.getTask(id, existing)) {
        return;
    }
    const QJsonArray files = m_tasks.listTaskFiles(id);
    if (m_tasks.deleteTask(id)) {
        for (const QJsonValue &val : files) {
            const QJsonObject obj = val.toObject();
            const QString fileId = obj.value("file_id").toString();
            const QString fileName = obj.value("file_name").toString();
            if (!fileId.isEmpty() && !fileName.isEmpty()) {
                QFile::remove(buildFilePath(fileId, fileName));
            }
        }
        QJsonObject msg;
        msg["type"] = "task_delete";
        msg["id"] = id;
        broadcast(msg);
    }
}

void Server::onTaskFileRequest(ClientSession *session, const QString &fileId,
                               const QString &fileName) {
    if (!session->isAuthenticated() || session->mustChangePassword()) {
        return;
    }
    if (fileId.isEmpty() || fileName.isEmpty()) {
        return;
    }
    const QByteArray data = loadFileData(fileId, fileName);
    if (data.isEmpty()) {
        return;
    }
    QJsonObject obj;
    obj["type"] = "task_file_data";
    obj["file_id"] = fileId;
    obj["file_name"] = fileName;
    obj["data"] = QString::fromLatin1(data.toBase64());
    QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection, Q_ARG(QJsonObject, obj));
}

void Server::onChatFileRequest(ClientSession *session, const QString &fileId,
                               const QString &fileName) {
    if (!session->isAuthenticated() || session->mustChangePassword()) {
        return;
    }
    if (fileId.isEmpty()) {
        return;
    }
    QString storedName;
    QString kind;
    if (!m_chatFiles.getFileMeta(fileId, storedName, kind)) {
        return;
    }
    if (!fileName.isEmpty() && fileName != storedName) {
        return;
    }
    const QByteArray data = loadFileData(fileId, storedName);
    if (data.isEmpty()) {
        return;
    }
    QJsonObject obj;
    obj["type"] = "chat_file_data";
    obj["file_id"] = fileId;
    obj["file_name"] = storedName;
    obj["kind"] = kind;
    obj["data"] = QString::fromLatin1(data.toBase64());
    QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection, Q_ARG(QJsonObject, obj));
}

void Server::onDisconnected(ClientSession *session, const QString &user) {
    // Remove the session and notify others.
    Logger::instance().info(QString("Client disconnected: %1").arg(user));
    {
        QMutexLocker lock(&m_mutex);
        m_sessions.removeAll(session);
    }
    if (!user.trimmed().isEmpty()) {
        broadcast(Protocol::makeSystem(QString("%1 left").arg(user)));
    }
}

void Server::onProfileUpdate(ClientSession *session, const QString &nickname, const QString &bio) {
    // Update user profile data.
    if (!session->isAuthenticated()) {
        return;
    }
    UserRecord updated;
    if (!m_users.updateProfile(session->userId(), nickname, bio, updated)) {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makeProfileResult(false, "Failed to update profile",
                                                                                session->nickname(), "")));
        return;
    }
    session->setAuthenticated(updated.userId, updated.nickname, updated.role, updated.mustChangePassword);
    QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                              Q_ARG(QJsonObject, Protocol::makeProfileResult(true, "Profile updated",
                                                                            updated.nickname, updated.bio)));
}

void Server::onPasswordChange(ClientSession *session, const QString &oldPassword,
                              const QString &newPassword) {
    // Change user password and clear must-change flag.
    if (!session->isAuthenticated()) {
        return;
    }
    QString error;
    UserRecord updated;
    if (!m_users.changePassword(session->userId(), oldPassword, newPassword, error, updated)) {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makePasswordResult(false, error, true)));
        return;
    }
    session->setAuthenticated(updated.userId, updated.nickname, updated.role, updated.mustChangePassword);
    QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                              Q_ARG(QJsonObject, Protocol::makePasswordResult(true, "Password updated",
                                                                            updated.mustChangePassword)));

    if (!updated.mustChangePassword) {
        sendTaskList(session);
        broadcast(Protocol::makeSystem(QString("%1 joined").arg(updated.nickname)));
    }
}

void Server::onAdminCreateUser(ClientSession *session, const QString &userId, const QString &role) {
    // Admin-only: create new users with default password.
    if (!session->isAuthenticated() || session->role() != "admin") {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makeAdminCreateUserResult(false, "Unauthorized")));
        return;
    }
    QString error;
    if (!m_users.createUser(userId, role, error)) {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makeAdminCreateUserResult(false, error)));
        return;
    }
    QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                              Q_ARG(QJsonObject, Protocol::makeAdminCreateUserResult(true, "User created")));
}

void Server::onAdminListUsers(ClientSession *session) {
    if (!session->isAuthenticated() || session->role() != "admin") {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makeAdminUserListResult(QJsonArray())));
        return;
    }
    QJsonArray users = m_users.listUsers();
    QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                              Q_ARG(QJsonObject, Protocol::makeAdminUserListResult(users)));
}

void Server::onAdminSetUserStatus(ClientSession *session, const QString &userId, bool enabled) {
    if (!session->isAuthenticated() || session->role() != "admin") {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makeAdminSetUserStatusResult(false, "Unauthorized")));
        return;
    }
    QString error;
    if (!m_users.setUserEnabled(userId, enabled, error)) {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, Protocol::makeAdminSetUserStatusResult(false, error)));
        return;
    }
    QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                              Q_ARG(QJsonObject, Protocol::makeAdminSetUserStatusResult(true, "Updated")));
}

void Server::broadcast(const QJsonObject &obj) {
    // Send a message to all connected sessions.
    QMutexLocker lock(&m_mutex);
    for (ClientSession *session : m_sessions) {
        QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection, Q_ARG(QJsonObject, obj));
    }
}

void Server::sendTaskList(ClientSession *session) {
    // Push a full task snapshot to a newly connected client.
    QJsonArray tasks = m_tasks.snapshot();
    QMetaObject::invokeMethod(session, "sendJson", Qt::QueuedConnection,
                              Q_ARG(QJsonObject, Protocol::makeTaskList(tasks)));
}

QString Server::saveUploadedFile(const QString &base64Data, const QString &fileName,
                                 QString &savedName) {
    savedName = QFileInfo(fileName).fileName();
    if (base64Data.trimmed().isEmpty() || savedName.isEmpty()) {
        return "";
    }
    const QByteArray raw = QByteArray::fromBase64(base64Data.toLatin1());
    if (raw.isEmpty()) {
        return "";
    }
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString path = buildFilePath(id, savedName);
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return "";
    }
    file.write(raw);
    return id;
}

QByteArray Server::loadFileData(const QString &fileId, const QString &fileName) const {
    const QString path = buildFilePath(fileId, fileName);
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}

QString Server::buildFilePath(const QString &fileId, const QString &fileName) const {
    const QString safeName = QFileInfo(fileName).fileName();
    const QString base = m_uploadsPath.isEmpty() ? "data/uploads" : m_uploadsPath;
    return QDir(base).filePath(QString("%1_%2").arg(fileId, safeName));
}
