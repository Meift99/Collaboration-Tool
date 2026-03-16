#pragma once

#include <QMainWindow>

class AdminClient;
class AdminLoginDialog;
class AdminChangePasswordDialog;
class AdminProfileDialog;
class QLineEdit;
class QLabel;
class QComboBox;
class QPushButton;
class QListWidget;

class AdminWindow : public QMainWindow {
    Q_OBJECT
public:
    // Admin UI for managing user accounts.
    explicit AdminWindow(QWidget *parent = nullptr);
    void beginLoginFlow();

private slots:
    void onCreateUserClicked();
    void onRefreshUsersClicked();
    void onEnableUserClicked();
    void onDisableUserClicked();
    void onLogoutClicked();

    void onConnectionState(bool connected);
    void onConnectionError(const QString &message);
    void onLoginResult(bool ok, const QString &message, bool mustChangePassword, const QString &role);
    void onAdminCreateUserResult(bool ok, const QString &message);
    void onPasswordResult(bool ok, const QString &message, bool mustChangePassword);
    void onUserListReceived(const QJsonArray &users);
    void onSetUserStatusResult(bool ok, const QString &message);
    void resetUiForLogout();

private:
    void showLoginDialog();
    void showChangePasswordDialog(bool force);
    void showProfileDialog();
    void setAdminWorkspaceEnabled(bool enabled);

    AdminClient *m_client;
    AdminLoginDialog *m_loginDialog = nullptr;
    AdminChangePasswordDialog *m_passwordDialog = nullptr;
    AdminProfileDialog *m_profileDialog = nullptr;

    QPushButton *m_profileBtn;
    QPushButton *m_logoutBtn;
    QLineEdit *m_newUserIdInput;
    QComboBox *m_roleCombo;
    QPushButton *m_createUserBtn;
    QLabel *m_resultLabel;
    QListWidget *m_userList;
    QPushButton *m_refreshUsersBtn;
    QPushButton *m_enableUserBtn;
    QPushButton *m_disableUserBtn;

    bool m_mustChangePassword = true;
    bool m_inLoginFlow = true;
    QString m_adminUserId;
    QString m_adminRole;
};
