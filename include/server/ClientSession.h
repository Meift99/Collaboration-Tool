#pragma once

#include <QObject>
#include <QJsonArray>
#include <QJsonObject>
#include <QSslSocket>
#include <QByteArray>

#include "server/TlsConfig.h"

class ClientSession : public QObject {
    Q_OBJECT
public:
    // Represents one connected client socket, living in its own thread.
    explicit ClientSession(qintptr socketDescriptor, const TlsConfig &tls,
                           QObject *parent = nullptr);

signals:
    // Events forwarded to the server.
    void disconnected(ClientSession *session, const QString &user);
    void loginRequested(ClientSession *session, const QString &userId, const QString &password);
    void chatReceived(ClientSession *session, const QString &text, const QJsonArray &files);
    void taskAddReceived(ClientSession *session, const QString &title, const QString &details,
                         const QString &status, int priority, const QJsonArray &files);
    void taskUpdateReceived(ClientSession *session, int id, const QString &status);
    void taskEditReceived(ClientSession *session, int id, const QString &title, const QString &details,
                          const QString &status, int priority, const QJsonArray &files,
                          const QJsonArray &removeFiles);
    void taskDeleteReceived(ClientSession *session, int id);
    void taskFileRequest(ClientSession *session, const QString &fileId, const QString &fileName);
    void chatFileRequest(ClientSession *session, const QString &fileId, const QString &fileName);
    void profileUpdateRequested(ClientSession *session, const QString &nickname, const QString &bio);
    void passwordChangeRequested(ClientSession *session, const QString &oldPassword,
                                 const QString &newPassword);
    void adminCreateUserRequested(ClientSession *session, const QString &userId,
                                  const QString &role);
    void adminListUsersRequested(ClientSession *session);
    void adminSetUserStatusRequested(ClientSession *session, const QString &userId, bool enabled);

public slots:
    // Start socket wiring in the target thread.
    void start();
    void sendJson(const QJsonObject &obj);
    void setAuthenticated(const QString &userId, const QString &nickname, const QString &role,
                          bool mustChangePassword);

private slots:
    void onReadyRead();
    void onDisconnected();

private:
    // Decode and route incoming messages.
    void handleLine(const QByteArray &line);

    qintptr m_socketDescriptor = -1;
    QSslSocket *m_socket = nullptr;
    QByteArray m_buffer;
    QString m_userId;
    QString m_nickname;
    QString m_role;
    bool m_authenticated = false;
    bool m_mustChangePassword = true;
    TlsConfig m_tls;

public:
    // Read-only session state for server-side logic.
    QString userId() const { return m_userId; }
    QString nickname() const { return m_nickname; }
    QString role() const { return m_role; }
    bool isAuthenticated() const { return m_authenticated; }
    bool mustChangePassword() const { return m_mustChangePassword; }
};
