#pragma once

#include <QObject>
#include <QJsonArray>
#include <QJsonObject>
#include <QByteArray>
#include <QSslSocket>
#include <QTimer>

class ChatClient : public QObject {
    Q_OBJECT
public:
    // Manages client-side networking and message parsing.
    explicit ChatClient(QObject *parent = nullptr);
    void connectToHost(const QString &host, quint16 port);
    void reconnectToHost(const QString &host, quint16 port);
    void disconnectFromHost();
    QAbstractSocket::SocketState state() const;
    void login(const QString &userId, const QString &password);
    void sendChat(const QString &text, const QJsonArray &files);
    void sendTaskAdd(const QString &title, const QString &details, const QString &status,
                     int priority, const QJsonArray &files);
    void sendTaskUpdate(int id, const QString &status);
    void sendTaskEdit(int id, const QString &title, const QString &details, const QString &status,
                      int priority, const QJsonArray &files, const QJsonArray &removeFiles);
    void sendTaskDelete(int id);
    void requestTaskFile(const QString &fileId, const QString &fileName);
    void requestChatFile(const QString &fileId, const QString &fileName);
    void sendProfileUpdate(const QString &nickname, const QString &bio);
    void sendPasswordChange(const QString &oldPassword, const QString &newPassword);
    void sendAdminCreateUser(const QString &userId, const QString &role);

signals:
    // High-level signals emitted to the UI layer.
    void loginResult(bool ok, const QString &message, const QString &nickname, const QString &bio,
                     bool mustChangePassword, const QString &role);
    void systemMessage(const QString &text);
    void chatMessage(const QString &user, const QString &text, const QString &timestamp,
                     const QJsonArray &files);
    void taskListReceived(const QJsonArray &tasks);
    void taskAdded(const QJsonObject &task);
    void taskUpdated(const QJsonObject &task);
    void taskDeleted(int id);
    void taskFileReceived(const QString &fileId, const QString &fileName,
                          const QByteArray &data);
    void chatFileReceived(const QString &fileId, const QString &fileName, const QString &kind,
                          const QByteArray &data);
    void connectionStateChanged(bool connected);
    void connectionError(const QString &message);
    void profileResult(bool ok, const QString &message, const QString &nickname, const QString &bio);
    void passwordResult(bool ok, const QString &message, bool mustChangePassword);
    void adminCreateUserResult(bool ok, const QString &message);

private slots:
    // Socket lifecycle handlers.
    void onReadyRead();
    void onConnected();
    void onDisconnected();
    void onError(QAbstractSocket::SocketError error);
    void onConnectTimeout();

private:
    void handleLine(const QByteArray &line);

    QSslSocket m_socket;           // Underlying TCP/TLS connection.
    QByteArray m_buffer;           // Partial message buffer.
    QString m_userId;              // Current user id (for client UI state).
    QTimer *m_connectTimer = nullptr; // Connection timeout guard.
};
