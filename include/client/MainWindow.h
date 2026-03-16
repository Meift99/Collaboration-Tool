#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QHash>
#include <QByteArray>
#include <QVector>
#include <QListWidgetItem>
#include <QMainWindow>

class ChatClient;
class QListWidget;
class QTextBrowser;
class QLineEdit;
class QLabel;
class QPushButton;
class QUrl;
class LoginDialog;
class ProfileDialog;
class ChangePasswordDialog;
class TaskCreateDialog;
class TaskDetailDialog;
class TaskEditDialog;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    // Main UI container for chat + tasks.
    explicit MainWindow(QWidget *parent = nullptr);
    void beginLoginFlow();

private slots:
    // UI interactions.
    void onLogoutClicked();
    void onSendClicked();
    void onAddTaskClicked();
    void onTaskItemClicked(QListWidgetItem *item);
    void onAttachClicked();
    void onClearAttachmentsClicked();
    void onChatLinkClicked(const QUrl &url);

    // Network events.
    void onSystemMessage(const QString &text);
    void onChatMessage(const QString &user, const QString &text, const QString &timestamp,
                       const QJsonArray &files);
    void onTaskList(const QJsonArray &tasks);
    void onTaskAdded(const QJsonObject &task);
    void onTaskUpdated(const QJsonObject &task);
    void onTaskDeleted(int id);
    void onTaskFileReceived(const QString &fileId, const QString &fileName,
                            const QByteArray &data);
    void onChatFileReceived(const QString &fileId, const QString &fileName, const QString &kind,
                            const QByteArray &data);
    void onConnectionState(bool connected);
    void onConnectionError(const QString &message);
    void onLoginResult(bool ok, const QString &message, const QString &nickname, const QString &bio,
                       bool mustChangePassword, const QString &role);
    void onProfileResult(bool ok, const QString &message, const QString &nickname,
                         const QString &bio);
    void onPasswordResult(bool ok, const QString &message, bool mustChangePassword);
    void resetUiForLogout();

private:
    // Chat rendering helpers.
    void appendSystemLine(const QString &line);
    void appendUserLine(const QString &user, const QString &message,
                        const QString &timestamp, const QJsonArray &files);
    QString formatTimestamp(const QString &timestamp) const;
    QString renderChatFiles(const QJsonArray &files) const;
    void showImagePreview(const QByteArray &data, const QString &fileName);
    void showLoginDialog();
    void showProfileDialog();
    void showChangePasswordDialog(bool force);
    void setWorkspaceEnabled(bool enabled);
    void addOrUpdateTaskItem(int id, const QString &title, const QString &status, int priority);
    QListWidgetItem *findTaskItem(int id) const;
    QString renderTaskText(const QString &title, const QString &status, int priority) const;
    void rebuildTaskList();

    // Network client.
    ChatClient *m_client;

    QPushButton *m_profileBtn;
    QPushButton *m_logoutBtn;

    // Chat widgets.
    QTextBrowser *m_chatView;
    QLineEdit *m_chatInput;
    QPushButton *m_sendBtn;
    QPushButton *m_attachBtn;
    QPushButton *m_clearAttachmentsBtn;
    QListWidget *m_chatAttachmentList;

    // Task widgets.
    QListWidget *m_taskList;
    QPushButton *m_addTaskBtn;

    // UI state flags.
    bool m_inLoginFlow = true;

    // Auth/profile state.
    QString m_userId;
    QString m_nickname;
    QString m_bio;
    QString m_role;
    bool m_mustChangePassword = true;

    LoginDialog *m_loginDialog = nullptr;
    ProfileDialog *m_profileDialog = nullptr;
    ChangePasswordDialog *m_passwordDialog = nullptr;
    TaskCreateDialog *m_taskCreateDialog = nullptr;
    TaskDetailDialog *m_taskDetailDialog = nullptr;
    TaskEditDialog *m_taskEditDialog = nullptr;

    QHash<int, QJsonObject> m_taskCache;
    bool m_isAdmin = false;

    struct ChatAttachment {
        QString path;
        QString fileName;
        QString kind;
    };
    struct ChatFileRequest {
        QString fileName;
        QString kind;
        QString action;
    };
    QVector<ChatAttachment> m_pendingAttachments;
    QHash<QString, ChatFileRequest> m_chatFileRequests;
};
