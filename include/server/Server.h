#pragma once

#include <QJsonObject>
#include <QJsonArray>
#include <QTcpServer>
#include <QVector>
#include <QMutex>

#include "server/ClientSession.h"
#include "server/TaskStore.h"
#include "server/ChatFileStore.h"
#include "server/TlsConfig.h"
#include "server/UserStore.h"

class Server : public QTcpServer {
    Q_OBJECT
public:
    // TCP server responsible for accepting and broadcasting.
    explicit Server(QObject *parent = nullptr);
    bool start(quint16 port);
    bool initUserStore(const QString &dbPath);
    bool initTaskStore(const QString &dbPath);
    bool initChatStore(const QString &dbPath);
    void setUploadsPath(const QString &path);
    void setTlsConfig(const TlsConfig &config);

protected:
    void incomingConnection(qintptr socketDescriptor) override;

private slots:
    // Handlers for client events.
    void onLogin(ClientSession *session, const QString &userId, const QString &password);
    void onChat(ClientSession *session, const QString &text, const QJsonArray &files);
    void onTaskAdd(ClientSession *session, const QString &title, const QString &details,
                   const QString &status, int priority, const QJsonArray &files);
    void onTaskUpdate(ClientSession *session, int id, const QString &status);
    void onTaskEdit(ClientSession *session, int id, const QString &title, const QString &details,
                    const QString &status, int priority, const QJsonArray &files,
                    const QJsonArray &removeFiles);
    void onTaskDelete(ClientSession *session, int id);
    void onTaskFileRequest(ClientSession *session, const QString &fileId,
                           const QString &fileName);
    void onChatFileRequest(ClientSession *session, const QString &fileId,
                           const QString &fileName);
    void onDisconnected(ClientSession *session, const QString &user);
    void onProfileUpdate(ClientSession *session, const QString &nickname, const QString &bio);
    void onPasswordChange(ClientSession *session, const QString &oldPassword,
                          const QString &newPassword);
    void onAdminCreateUser(ClientSession *session, const QString &userId, const QString &role);
    void onAdminListUsers(ClientSession *session);
    void onAdminSetUserStatus(ClientSession *session, const QString &userId, bool enabled);

private:
    // Broadcast and task sync helpers.
    void broadcast(const QJsonObject &obj);
    void sendTaskList(ClientSession *session);
    QString saveUploadedFile(const QString &base64Data, const QString &fileName, QString &savedName);
    QByteArray loadFileData(const QString &fileId, const QString &fileName) const;
    QString buildFilePath(const QString &fileId, const QString &fileName) const;

    QMutex m_mutex;
    QVector<ClientSession *> m_sessions;
    TaskStore m_tasks;
    ChatFileStore m_chatFiles;
    UserStore m_users;
    TlsConfig m_tls;
    QString m_uploadsPath;
};
