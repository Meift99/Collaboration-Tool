#include "client/ChatClient.h"

#include "shared/Protocol.h"

#include <QJsonObject>
#include <QTimer>
#include <QSslConfiguration>
#include <QFile>
#include <QSslCertificate>

#include "shared/Config.h"

ChatClient::ChatClient(QObject *parent) : QObject(parent) {
    // Wire socket signals to client handlers.
    connect(&m_socket, &QTcpSocket::readyRead, this, &ChatClient::onReadyRead);
    connect(&m_socket, &QTcpSocket::connected, this, &ChatClient::onConnected);
    connect(&m_socket, &QTcpSocket::disconnected, this, &ChatClient::onDisconnected);
    connect(&m_socket, &QTcpSocket::errorOccurred, this, &ChatClient::onError);

    // Timer protects against hanging connections.
    m_connectTimer = new QTimer(this);
    m_connectTimer->setSingleShot(true);
    connect(m_connectTimer, &QTimer::timeout, this, &ChatClient::onConnectTimeout);
}

void ChatClient::connectToHost(const QString &host, quint16 port) {
    // Guard against duplicate connect attempts.
    if (m_socket.state() != QAbstractSocket::UnconnectedState) {
        return;
    }
    m_connectTimer->start(5000);
    QJsonObject config = Config::loadJson("config/client.json");
    QSslConfiguration sslConfig = m_socket.sslConfiguration();
    const QString caPath = Config::getString(config, "ca_path", "");
    if (caPath.isEmpty()) {
        emit connectionError("TLS is required but ca_path is missing");
        emit connectionStateChanged(false);
        return;
    }
    QFile caFile(caPath);
    if (!caFile.open(QIODevice::ReadOnly)) {
        emit connectionError("TLS CA certificate cannot be opened");
        emit connectionStateChanged(false);
        return;
    }
    QSslCertificate caCert(&caFile, QSsl::Pem);
    sslConfig.addCaCertificate(caCert);
    sslConfig.setPeerVerifyMode(QSslSocket::VerifyPeer);
    m_socket.setSslConfiguration(sslConfig);
    m_socket.connectToHostEncrypted(host, port);
}

void ChatClient::reconnectToHost(const QString &host, quint16 port) {
    // Force a clean reconnect after logout or errors.
    m_connectTimer->stop();
    if (m_socket.state() != QAbstractSocket::UnconnectedState) {
        m_socket.abort();
    }
    connectToHost(host, port);
}

void ChatClient::login(const QString &userId, const QString &password) {
    // Send login request to the server.
    m_userId = userId;
    m_socket.write(Protocol::serialize(Protocol::makeLogin(userId, password)));
}

void ChatClient::disconnectFromHost() {
    // Gracefully disconnect if connected or still connecting.
    if (m_socket.state() == QAbstractSocket::ConnectedState ||
        m_socket.state() == QAbstractSocket::ConnectingState) {
        m_connectTimer->stop();
        m_socket.disconnectFromHost();
    }
}

QAbstractSocket::SocketState ChatClient::state() const {
    return m_socket.state();
}

void ChatClient::sendChat(const QString &text, const QJsonArray &files) {
    // Send a chat message to the server.
    m_socket.write(Protocol::serialize(Protocol::makeChatSend(text, files)));
}

void ChatClient::sendTaskAdd(const QString &title, const QString &details, const QString &status,
                             int priority, const QJsonArray &files) {
    // Send a task creation request to the server.
    QJsonObject obj;
    obj["type"] = "task_add";
    obj["title"] = title;
    obj["details"] = details;
    obj["status"] = status;
    obj["priority"] = priority;
    obj["files"] = files;
    m_socket.write(Protocol::serialize(obj));
}

void ChatClient::sendTaskUpdate(int id, const QString &status) {
    // Send a task status update to the server.
    m_socket.write(Protocol::serialize(Protocol::makeTaskStatusUpdate(id, status)));
}

void ChatClient::sendTaskEdit(int id, const QString &title, const QString &details,
                              const QString &status, int priority, const QJsonArray &files,
                              const QJsonArray &removeFiles) {
    QJsonObject obj;
    obj["type"] = "task_edit";
    obj["id"] = id;
    obj["title"] = title;
    obj["details"] = details;
    obj["status"] = status;
    obj["priority"] = priority;
    obj["files"] = files;
    obj["remove_files"] = removeFiles;
    m_socket.write(Protocol::serialize(obj));
}

void ChatClient::sendTaskDelete(int id) {
    QJsonObject obj;
    obj["type"] = "task_delete";
    obj["id"] = id;
    m_socket.write(Protocol::serialize(obj));
}

void ChatClient::requestTaskFile(const QString &fileId, const QString &fileName) {
    QJsonObject obj;
    obj["type"] = "task_file_request";
    obj["file_id"] = fileId;
    obj["file_name"] = fileName;
    m_socket.write(Protocol::serialize(obj));
}

void ChatClient::requestChatFile(const QString &fileId, const QString &fileName) {
    QJsonObject obj;
    obj["type"] = "chat_file_request";
    obj["file_id"] = fileId;
    obj["file_name"] = fileName;
    m_socket.write(Protocol::serialize(obj));
}

void ChatClient::sendProfileUpdate(const QString &nickname, const QString &bio) {
    // Send profile updates to the server.
    m_socket.write(Protocol::serialize(Protocol::makeProfileUpdate(nickname, bio)));
}

void ChatClient::sendPasswordChange(const QString &oldPassword, const QString &newPassword) {
    // Send a password change request.
    m_socket.write(Protocol::serialize(Protocol::makePasswordChange(oldPassword, newPassword)));
}

void ChatClient::sendAdminCreateUser(const QString &userId, const QString &role) {
    // Admin: create a new user account.
    m_socket.write(Protocol::serialize(Protocol::makeAdminCreateUser(userId, role)));
}

void ChatClient::onConnected() {
    // Identify the user when the socket connects.
    m_connectTimer->stop();
    emit connectionStateChanged(true);
}

void ChatClient::onDisconnected() {
    // Update UI when the socket closes.
    m_connectTimer->stop();
    emit connectionStateChanged(false);
}

void ChatClient::onReadyRead() {
    // Accumulate bytes and parse line-delimited JSON messages.
    m_buffer.append(m_socket.readAll());
    int index = -1;
    while ((index = m_buffer.indexOf('\n')) >= 0) {
        QByteArray line = m_buffer.left(index);
        m_buffer.remove(0, index + 1);
        if (!line.isEmpty()) {
            handleLine(line);
        }
    }
}

void ChatClient::handleLine(const QByteArray &line) {
    // Dispatch messages based on their type.
    QJsonObject obj;
    if (!Protocol::tryParseLine(line, obj)) {
        return;
    }
    const QString type = obj.value("type").toString();
    if (type == "login_result") {
        emit loginResult(obj.value("ok").toBool(), obj.value("message").toString(),
                         obj.value("nickname").toString(), obj.value("bio").toString(),
                         obj.value("must_change_password").toBool(),
                         obj.value("role").toString());
    } else if (type == "profile_result") {
        emit profileResult(obj.value("ok").toBool(), obj.value("message").toString(),
                           obj.value("nickname").toString(), obj.value("bio").toString());
    } else if (type == "password_result") {
        emit passwordResult(obj.value("ok").toBool(), obj.value("message").toString(),
                            obj.value("must_change_password").toBool());
    } else if (type == "admin_create_user_result") {
        emit adminCreateUserResult(obj.value("ok").toBool(), obj.value("message").toString());
    } else if (type == "system") {
        emit systemMessage(obj.value("text").toString());
    } else if (type == "message") {
        emit chatMessage(obj.value("user").toString(),
                         obj.value("text").toString(),
                         obj.value("ts").toString(),
                         obj.value("files").toArray());
    } else if (type == "task_list") {
        emit taskListReceived(obj.value("tasks").toArray());
    } else if (type == "task_add") {
        emit taskAdded(obj.value("task").toObject());
    } else if (type == "task_update") {
        emit taskUpdated(obj.value("task").toObject());
    } else if (type == "task_delete") {
        emit taskDeleted(obj.value("id").toInt());
    } else if (type == "task_file_data") {
        const QByteArray raw = QByteArray::fromBase64(obj.value("data").toString().toLatin1());
        emit taskFileReceived(obj.value("file_id").toString(),
                              obj.value("file_name").toString(),
                              raw);
    } else if (type == "chat_file_data") {
        const QByteArray raw = QByteArray::fromBase64(obj.value("data").toString().toLatin1());
        emit chatFileReceived(obj.value("file_id").toString(),
                              obj.value("file_name").toString(),
                              obj.value("kind").toString(),
                              raw);
    }
}

void ChatClient::onError(QAbstractSocket::SocketError error) {
    // Emit a user-friendly error and reset the socket.
    Q_UNUSED(error);
    m_connectTimer->stop();
    emit connectionError(m_socket.errorString());
    if (m_socket.state() != QAbstractSocket::UnconnectedState) {
        m_socket.abort();
    }
    emit connectionStateChanged(false);
}

void ChatClient::onConnectTimeout() {
    // Abort long-running connection attempts.
    if (m_socket.state() == QAbstractSocket::ConnectingState) {
        m_socket.abort();
        emit connectionError(QStringLiteral("Connection timed out"));
        emit connectionStateChanged(false);
    }
}
