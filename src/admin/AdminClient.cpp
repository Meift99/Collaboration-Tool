#include "admin/AdminClient.h"

#include "shared/Protocol.h"

#include <QJsonObject>
#include <QSslConfiguration>
#include <QFile>
#include <QSslCertificate>

#include "shared/Config.h"

AdminClient::AdminClient(QObject *parent) : QObject(parent) {
    // Wire socket signals for admin protocol.
    connect(&m_socket, &QTcpSocket::readyRead, this, &AdminClient::onReadyRead);
    connect(&m_socket, &QTcpSocket::connected, this, &AdminClient::onConnected);
    connect(&m_socket, &QTcpSocket::disconnected, this, &AdminClient::onDisconnected);
    connect(&m_socket, &QTcpSocket::errorOccurred, this, &AdminClient::onError);

    m_connectTimer = new QTimer(this);
    m_connectTimer->setSingleShot(true);
    connect(m_connectTimer, &QTimer::timeout, this, &AdminClient::onConnectTimeout);
}

void AdminClient::connectToHost(const QString &host, quint16 port) {
    // Connect to the server.
    if (m_socket.state() != QAbstractSocket::UnconnectedState) {
        return;
    }
    m_connectTimer->start(5000);
    QJsonObject config = Config::loadJson("config/admin.json");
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

void AdminClient::reconnectToHost(const QString &host, quint16 port) {
    // Force a clean reconnect after logout or errors.
    m_connectTimer->stop();
    if (m_socket.state() != QAbstractSocket::UnconnectedState) {
        m_socket.abort();
    }
    connectToHost(host, port);
}

void AdminClient::disconnectFromHost() {
    // Disconnect if connected.
    if (m_socket.state() == QAbstractSocket::ConnectedState ||
        m_socket.state() == QAbstractSocket::ConnectingState) {
        m_connectTimer->stop();
        m_socket.disconnectFromHost();
    }
}

QAbstractSocket::SocketState AdminClient::state() const {
    return m_socket.state();
}

void AdminClient::login(const QString &userId, const QString &password) {
    // Send admin login request.
    m_socket.write(Protocol::serialize(Protocol::makeLogin(userId, password)));
}

void AdminClient::sendAdminCreateUser(const QString &userId, const QString &role) {
    // Request server to create a new user.
    m_socket.write(Protocol::serialize(Protocol::makeAdminCreateUser(userId, role)));
}

void AdminClient::sendPasswordChange(const QString &oldPassword, const QString &newPassword) {
    // Change admin password (required on first login).
    m_socket.write(Protocol::serialize(Protocol::makePasswordChange(oldPassword, newPassword)));
}

void AdminClient::requestUserList() {
    // Request the current user list.
    m_socket.write(Protocol::serialize(Protocol::makeAdminUserListRequest()));
}

void AdminClient::sendUserStatus(const QString &userId, bool enabled) {
    // Enable or disable a user account.
    m_socket.write(Protocol::serialize(Protocol::makeAdminSetUserStatus(userId, enabled)));
}

void AdminClient::onConnected() {
    // Notify UI that we are connected.
    m_connectTimer->stop();
    emit connectionStateChanged(true);
}

void AdminClient::onDisconnected() {
    // Notify UI that we are disconnected.
    m_connectTimer->stop();
    emit connectionStateChanged(false);
}

void AdminClient::onReadyRead() {
    // Parse line-delimited JSON responses.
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

void AdminClient::handleLine(const QByteArray &line) {
    // Dispatch admin responses.
    QJsonObject obj;
    if (!Protocol::tryParseLine(line, obj)) {
        return;
    }
    const QString type = obj.value("type").toString();
    if (type == "login_result") {
        emit loginResult(obj.value("ok").toBool(), obj.value("message").toString(),
                         obj.value("must_change_password").toBool(), obj.value("role").toString());
    } else if (type == "admin_create_user_result") {
        emit adminCreateUserResult(obj.value("ok").toBool(), obj.value("message").toString());
    } else if (type == "admin_user_list_result") {
        emit adminUserListReceived(obj.value("users").toArray());
    } else if (type == "admin_set_user_status_result") {
        emit adminSetUserStatusResult(obj.value("ok").toBool(), obj.value("message").toString());
    } else if (type == "password_result") {
        emit passwordResult(obj.value("ok").toBool(), obj.value("message").toString(),
                            obj.value("must_change_password").toBool());
    }
}

void AdminClient::onError(QAbstractSocket::SocketError error) {
    // Surface network errors to the UI.
    Q_UNUSED(error);
    m_connectTimer->stop();
    emit connectionError(m_socket.errorString());
}

void AdminClient::onConnectTimeout() {
    if (m_socket.state() == QAbstractSocket::ConnectingState) {
        m_socket.abort();
        emit connectionError("Connection timed out");
        emit connectionStateChanged(false);
    }
}
