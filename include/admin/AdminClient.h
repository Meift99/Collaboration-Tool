#pragma once

#include <QObject>
#include <QJsonArray>
#include <QSslSocket>
#include <QTimer>

class AdminClient : public QObject {
    Q_OBJECT
public:
    // Admin-facing network client (login + user creation).
    explicit AdminClient(QObject *parent = nullptr);

    void connectToHost(const QString &host, quint16 port);
    void reconnectToHost(const QString &host, quint16 port);
    void disconnectFromHost();
    QAbstractSocket::SocketState state() const;

    void login(const QString &userId, const QString &password);
    void sendAdminCreateUser(const QString &userId, const QString &role);
    void sendPasswordChange(const QString &oldPassword, const QString &newPassword);
    void requestUserList();
    void sendUserStatus(const QString &userId, bool enabled);

signals:
    void connectionStateChanged(bool connected);
    void connectionError(const QString &message);
    void loginResult(bool ok, const QString &message, bool mustChangePassword, const QString &role);
    void adminCreateUserResult(bool ok, const QString &message);
    void passwordResult(bool ok, const QString &message, bool mustChangePassword);
    void adminUserListReceived(const QJsonArray &users);
    void adminSetUserStatusResult(bool ok, const QString &message);

private slots:
    void onReadyRead();
    void onConnected();
    void onDisconnected();
    void onError(QAbstractSocket::SocketError error);
    void onConnectTimeout();

private:
    void handleLine(const QByteArray &line);

    QSslSocket m_socket;
    QByteArray m_buffer;
    QTimer *m_connectTimer = nullptr;
};
