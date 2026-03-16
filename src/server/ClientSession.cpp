#include "server/ClientSession.h"

#include "shared/Protocol.h"
#include "server/Logger.h"

#include <QFile>
#include <QSslCertificate>
#include <QSslKey>
#include <QSslConfiguration>
#include <QJsonObject>

ClientSession::ClientSession(qintptr socketDescriptor, const TlsConfig &tls, QObject *parent)
    : QObject(parent), m_socketDescriptor(socketDescriptor), m_tls(tls) {}

void ClientSession::start() {
    // Create and attach the socket within the session thread.
    m_socket = new QSslSocket(this);
    if (!m_socket->setSocketDescriptor(m_socketDescriptor)) {
        Logger::instance().info("Failed to set socket descriptor");
        m_socket->deleteLater();
        m_socket = nullptr;
        return;
    }
    if (m_tls.enabled) {
        QSslConfiguration config = m_socket->sslConfiguration();
        if (m_tls.certPath.isEmpty() || m_tls.keyPath.isEmpty()) {
            Logger::instance().info("TLS cert/key missing; refusing connection");
            m_socket->disconnectFromHost();
            return;
        }

        QFile certFile(m_tls.certPath);
        QFile keyFile(m_tls.keyPath);
        if (!certFile.open(QIODevice::ReadOnly) || !keyFile.open(QIODevice::ReadOnly)) {
            Logger::instance().info("TLS cert/key cannot be opened; refusing connection");
            m_socket->disconnectFromHost();
            return;
        }
        QSslCertificate cert(&certFile, QSsl::Pem);
        QSslKey key(&keyFile, QSsl::Rsa, QSsl::Pem);
        config.setLocalCertificate(cert);
        config.setPrivateKey(key);

        if (!m_tls.caPath.isEmpty()) {
            QFile caFile(m_tls.caPath);
            if (caFile.open(QIODevice::ReadOnly)) {
                QSslCertificate caCert(&caFile, QSsl::Pem);
                config.addCaCertificate(caCert);
            }
        }
        config.setPeerVerifyMode(m_tls.verifyPeer ? QSslSocket::VerifyPeer
                                                 : QSslSocket::VerifyNone);
        m_socket->setSslConfiguration(config);
        m_socket->startServerEncryption();
    }
    connect(m_socket, &QTcpSocket::readyRead, this, &ClientSession::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientSession::onDisconnected);
}

void ClientSession::sendJson(const QJsonObject &obj) {
    // Send a message to the client.
    if (!m_socket) {
        return;
    }
    m_socket->write(Protocol::serialize(obj));
}

void ClientSession::setAuthenticated(const QString &userId, const QString &nickname,
                                     const QString &role, bool mustChangePassword) {
    // Store authenticated identity on the session.
    m_userId = userId;
    m_nickname = nickname;
    m_role = role;
    m_authenticated = true;
    m_mustChangePassword = mustChangePassword;
}

void ClientSession::onReadyRead() {
    // Buffer incoming data and split on newline.
    if (!m_socket) {
        return;
    }
    m_buffer.append(m_socket->readAll());
    int index = -1;
    while ((index = m_buffer.indexOf('\n')) >= 0) {
        QByteArray line = m_buffer.left(index);
        m_buffer.remove(0, index + 1);
        if (!line.isEmpty()) {
            handleLine(line);
        }
    }
}

void ClientSession::handleLine(const QByteArray &line) {
    // Parse and emit higher-level events for the server.
    QJsonObject obj;
    if (!Protocol::tryParseLine(line, obj)) {
        Logger::instance().info("Failed to parse client message");
        return;
    }

    const QString type = obj.value("type").toString();
    if (type == "login") {
        emit loginRequested(this, obj.value("user_id").toString(), obj.value("password").toString());
        return;
    }

    if (!m_authenticated) {
        return;
    }

    if (type == "message") {
        emit chatReceived(this, obj.value("text").toString(), obj.value("files").toArray());
    } else if (type == "task_add") {
        emit taskAddReceived(this,
                             obj.value("title").toString(),
                             obj.value("details").toString(),
                             obj.value("status").toString(),
                             obj.value("priority").toInt(3),
                             obj.value("files").toArray());
    } else if (type == "task_update") {
        emit taskUpdateReceived(this, obj.value("id").toInt(), obj.value("status").toString());
    } else if (type == "task_edit") {
        emit taskEditReceived(this,
                              obj.value("id").toInt(),
                              obj.value("title").toString(),
                              obj.value("details").toString(),
                              obj.value("status").toString(),
                              obj.value("priority").toInt(3),
                              obj.value("files").toArray(),
                              obj.value("remove_files").toArray());
    } else if (type == "task_delete") {
        emit taskDeleteReceived(this, obj.value("id").toInt());
    } else if (type == "task_file_request") {
        emit taskFileRequest(this, obj.value("file_id").toString(),
                             obj.value("file_name").toString());
    } else if (type == "chat_file_request") {
        emit chatFileRequest(this, obj.value("file_id").toString(),
                             obj.value("file_name").toString());
    } else if (type == "profile_update") {
        emit profileUpdateRequested(this, obj.value("nickname").toString(),
                                    obj.value("bio").toString());
    } else if (type == "password_change") {
        emit passwordChangeRequested(this, obj.value("old_password").toString(),
                                     obj.value("new_password").toString());
    } else if (type == "admin_create_user") {
        emit adminCreateUserRequested(this, obj.value("user_id").toString(),
                                      obj.value("role").toString());
    } else if (type == "admin_user_list") {
        emit adminListUsersRequested(this);
    } else if (type == "admin_set_user_status") {
        emit adminSetUserStatusRequested(this, obj.value("user_id").toString(),
                                         obj.value("enabled").toBool());
    }
}

void ClientSession::onDisconnected() {
    // Notify server that this session ended.
    const QString name = m_nickname.isEmpty() ? m_userId : m_nickname;
    emit disconnected(this, name);
}
