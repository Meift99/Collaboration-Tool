#include "admin/AdminWindow.h"

#include "admin/AdminChangePasswordDialog.h"
#include "admin/AdminClient.h"
#include "admin/AdminLoginDialog.h"
#include "admin/AdminProfileDialog.h"
#include "shared/Auth.h"
#include "shared/Config.h"

#include <QApplication>
#include <QComboBox>
#include <QFont>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

AdminWindow::AdminWindow(QWidget *parent)
    : QMainWindow(parent), m_client(new AdminClient(this)) {
    // Window basics.
    setWindowTitle("Collaboration Tool - Admin");
    setMinimumSize(640, 420);

    QFont appFont("Noto Sans", 10);
    QApplication::setFont(appFont);

    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    // Header box for admin actions.
    auto *connectionBox = new QGroupBox("Admin", this);
    auto *connectionLayout = new QHBoxLayout(connectionBox);

    m_profileBtn = new QPushButton("Profile", this);
    m_logoutBtn = new QPushButton("Logout", this);

    connectionLayout->addWidget(m_profileBtn);
    connectionLayout->addWidget(m_logoutBtn);
    connectionLayout->addStretch(1);

    // User creation box.
    auto *createBox = new QGroupBox("Create User", this);
    auto *createLayout = new QVBoxLayout(createBox);

    m_newUserIdInput = new QLineEdit(this);
    m_newUserIdInput->setPlaceholderText("New user id");
    m_roleCombo = new QComboBox(this);
    m_roleCombo->addItems({"user", "admin"});
    m_createUserBtn = new QPushButton("Create User", this);
    m_resultLabel = new QLabel("Default password for new users: 11111111", this);

    createLayout->addWidget(new QLabel("User ID", this));
    createLayout->addWidget(m_newUserIdInput);
    createLayout->addWidget(new QLabel("Role", this));
    createLayout->addWidget(m_roleCombo);
    createLayout->addWidget(m_createUserBtn);
    createLayout->addWidget(m_resultLabel);

    // User list box.
    auto *listBox = new QGroupBox("Users", this);
    auto *listLayout = new QVBoxLayout(listBox);
    m_userList = new QListWidget(this);
    m_refreshUsersBtn = new QPushButton("Refresh", this);
    m_enableUserBtn = new QPushButton("Enable", this);
    m_disableUserBtn = new QPushButton("Disable", this);
    auto *listActions = new QHBoxLayout();
    listActions->addWidget(m_refreshUsersBtn);
    listActions->addWidget(m_enableUserBtn);
    listActions->addWidget(m_disableUserBtn);
    listLayout->addWidget(m_userList);
    listLayout->addLayout(listActions);

    root->addWidget(connectionBox);
    root->addWidget(createBox);
    root->addWidget(listBox);

    setCentralWidget(central);

    setStyleSheet(
        "QMainWindow { background-color: #f4f6fb; }"
        "QGroupBox { background: #ffffff; border: 1px solid #e2e6ef; border-radius: 10px; "
        "           margin-top: 12px; font-weight: 600; }"
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; "
        "                   padding: 0 6px; color: #2f3b52; }"
        "QLineEdit, QComboBox { background: #f9fafc; border: 1px solid #d8deea; "
        "        border-radius: 8px; padding: 6px; }"
        "QPushButton { background: #2f6fed; color: white; border: none; border-radius: 8px; "
        "              padding: 8px 14px; font-weight: 600; }"
        "QPushButton:hover { background: #275fcc; }"
        "QPushButton:disabled { background: #a8b3c8; }"
        "QLabel { color: #2f3b52; }"
    );

    connect(m_createUserBtn, &QPushButton::clicked, this, &AdminWindow::onCreateUserClicked);
    connect(m_profileBtn, &QPushButton::clicked, this, &AdminWindow::showProfileDialog);
    connect(m_logoutBtn, &QPushButton::clicked, this, &AdminWindow::onLogoutClicked);
    connect(m_refreshUsersBtn, &QPushButton::clicked, this, &AdminWindow::onRefreshUsersClicked);
    connect(m_enableUserBtn, &QPushButton::clicked, this, &AdminWindow::onEnableUserClicked);
    connect(m_disableUserBtn, &QPushButton::clicked, this, &AdminWindow::onDisableUserClicked);

    connect(m_client, &AdminClient::connectionStateChanged, this, &AdminWindow::onConnectionState);
    connect(m_client, &AdminClient::connectionError, this, &AdminWindow::onConnectionError);
    connect(m_client, &AdminClient::loginResult, this, &AdminWindow::onLoginResult);
    connect(m_client, &AdminClient::adminCreateUserResult, this, &AdminWindow::onAdminCreateUserResult);
    connect(m_client, &AdminClient::passwordResult, this, &AdminWindow::onPasswordResult);
    connect(m_client, &AdminClient::adminUserListReceived, this, &AdminWindow::onUserListReceived);
    connect(m_client, &AdminClient::adminSetUserStatusResult, this, &AdminWindow::onSetUserStatusResult);

    setAdminWorkspaceEnabled(false);
    m_profileBtn->setEnabled(false);
    m_logoutBtn->setEnabled(false);
}

void AdminWindow::beginLoginFlow() {
    // Start connection and show login before revealing the admin UI.
    hide();
    m_inLoginFlow = true;
    const QJsonObject config = Config::loadJson("config/admin.json");
    const QString host = Config::getString(config, "host", "127.0.0.1");
    const int port = Config::getInt(config, "port", 45454);
    m_client->connectToHost(host, static_cast<quint16>(port));
    showLoginDialog();
}

void AdminWindow::onCreateUserClicked() {
    const QString userId = m_newUserIdInput->text().trimmed();
    const QString role = m_roleCombo->currentText();
    if (userId.isEmpty()) {
        m_resultLabel->setText("User id is required");
        return;
    }
    m_client->sendAdminCreateUser(userId, role);
}

void AdminWindow::onRefreshUsersClicked() {
    m_client->requestUserList();
}

void AdminWindow::onEnableUserClicked() {
    QListWidgetItem *item = m_userList->currentItem();
    if (!item) {
        return;
    }
    const QString userId = item->data(Qt::UserRole).toString();
    m_client->sendUserStatus(userId, true);
}

void AdminWindow::onDisableUserClicked() {
    QListWidgetItem *item = m_userList->currentItem();
    if (!item) {
        return;
    }
    const QString userId = item->data(Qt::UserRole).toString();
    m_client->sendUserStatus(userId, false);
}

void AdminWindow::onLogoutClicked() {
    m_inLoginFlow = true;
    m_client->disconnectFromHost();
    resetUiForLogout();
}

void AdminWindow::onConnectionState(bool connected) {
    if (connected) {
        if (m_loginDialog) {
            m_loginDialog->setStatus("Connected to server");
            m_loginDialog->setLoginEnabled(true);
        }
    } else {
        if (m_loginDialog) {
            m_loginDialog->setStatus("Connecting to server");
            m_loginDialog->setLoginEnabled(false);
        }
        if (!m_inLoginFlow) {
            resetUiForLogout();
        }
    }
}

void AdminWindow::onConnectionError(const QString &message) {
    QMessageBox::warning(this, "Connection Failed", message);
    if (m_loginDialog) {
        if (message.contains("timed out", Qt::CaseInsensitive)) {
            m_loginDialog->setError("Connection timed out");
        } else {
            m_loginDialog->setError("Unable to connect to server");
        }
    }
    if (!m_inLoginFlow) {
        resetUiForLogout();
    }
}

void AdminWindow::onLoginResult(bool ok, const QString &message, bool mustChangePassword,
                                const QString &role) {
    if (!m_loginDialog) {
        return;
    }
    if (!ok) {
        m_loginDialog->setError(message);
        return;
    }
    if (role != "admin") {
        m_loginDialog->setError("Admin role required");
        return;
    }
    m_loginDialog->accept();
    m_mustChangePassword = mustChangePassword;
    m_adminUserId = m_loginDialog->userId();
    m_adminRole = role;
    m_inLoginFlow = false;
    if (mustChangePassword) {
        showChangePasswordDialog(true);
    } else {
        setAdminWorkspaceEnabled(true);
        m_profileBtn->setEnabled(true);
        m_logoutBtn->setEnabled(true);
        show();
        m_client->requestUserList();
    }
}

void AdminWindow::onAdminCreateUserResult(bool ok, const QString &message) {
    if (ok) {
        m_resultLabel->setText("User created: default password 11111111");
        QMessageBox::information(this, "Create User", "User created");
        m_client->requestUserList();
    } else {
        m_resultLabel->setText(message);
        QMessageBox::warning(this, "Create User", message);
    }
}

void AdminWindow::onPasswordResult(bool ok, const QString &message, bool mustChangePassword) {
    if (!ok) {
        if (m_passwordDialog) {
            m_passwordDialog->setError(message);
        }
        return;
    }
    m_mustChangePassword = mustChangePassword;
    if (m_passwordDialog) {
        m_passwordDialog->accept();
    }
    if (!mustChangePassword) {
        setAdminWorkspaceEnabled(true);
        m_profileBtn->setEnabled(true);
        m_logoutBtn->setEnabled(true);
        show();
        m_client->requestUserList();
    }
    QMessageBox::information(this, "Password", message);
}

void AdminWindow::showLoginDialog() {
    if (!m_loginDialog) {
        m_loginDialog = new AdminLoginDialog(this);
        connect(m_loginDialog, &AdminLoginDialog::loginRequested, this,
                [this](const QString &userId, const QString &password) {
                    if (userId.isEmpty() || password.isEmpty()) {
                        m_loginDialog->setError("User ID and password required");
                        return;
                    }
                    m_loginDialog->setError("");
                    m_client->login(userId, password);
                });
        connect(m_loginDialog, &AdminLoginDialog::exitRequested, this, []() {
            QApplication::quit();
        });
    }
    m_loginDialog->clearFields();
    m_loginDialog->setError("");
    const bool connected = m_client->state() == QAbstractSocket::ConnectedState;
    m_loginDialog->setLoginEnabled(connected);
    m_loginDialog->setStatus(connected ? "Connected to server" : "Connecting to server");
    m_loginDialog->open();
}

void AdminWindow::showChangePasswordDialog(bool force) {
    if (!m_passwordDialog) {
        m_passwordDialog = new AdminChangePasswordDialog(this);
        connect(m_passwordDialog, &AdminChangePasswordDialog::passwordChangeRequested, this,
                [this](const QString &oldPassword, const QString &newPassword,
                       const QString &confirmPassword) {
                    if (newPassword != confirmPassword) {
                        m_passwordDialog->setError("Passwords do not match");
                        return;
                    }
                    if (!Auth::isPasswordValid(newPassword)) {
                        m_passwordDialog->setError("Password must be 8-16 chars with uppercase, lowercase and digit");
                        return;
                    }
                    m_passwordDialog->setError("");
                    m_client->sendPasswordChange(oldPassword, newPassword);
                });
    }
    if (force) {
        m_passwordDialog->setWindowTitle("Change Password (Required)");
    } else {
        m_passwordDialog->setWindowTitle("Change Password");
    }
    m_passwordDialog->setError("");
    m_passwordDialog->open();
}

void AdminWindow::showProfileDialog() {
    if (!m_profileDialog) {
        m_profileDialog = new AdminProfileDialog(this);
        connect(m_profileDialog, &AdminProfileDialog::changePasswordRequested, this, [this]() {
            if (m_profileDialog) {
                m_profileDialog->close();
            }
            showChangePasswordDialog(false);
        });
    }
    m_profileDialog->setAccountInfo(m_adminUserId, m_adminRole);
    m_profileDialog->open();
}

void AdminWindow::setAdminWorkspaceEnabled(bool enabled) {
    m_newUserIdInput->setEnabled(enabled);
    m_roleCombo->setEnabled(enabled);
    m_createUserBtn->setEnabled(enabled);
    m_userList->setEnabled(enabled);
    m_refreshUsersBtn->setEnabled(enabled);
    m_enableUserBtn->setEnabled(enabled);
    m_disableUserBtn->setEnabled(enabled);
}

void AdminWindow::resetUiForLogout() {
    hide();
    m_inLoginFlow = true;
    setAdminWorkspaceEnabled(false);
    m_profileBtn->setEnabled(false);
    m_logoutBtn->setEnabled(false);
    m_adminUserId.clear();
    m_adminRole.clear();
    m_userList->clear();
    if (m_profileDialog) {
        m_profileDialog->close();
    }
    if (m_passwordDialog) {
        m_passwordDialog->close();
    }
    if (m_loginDialog) {
        m_loginDialog->clearFields();
        m_loginDialog->setLoginEnabled(false);
    }
    const QJsonObject config = Config::loadJson("config/admin.json");
    const QString host = Config::getString(config, "host", "127.0.0.1");
    const int port = Config::getInt(config, "port", 45454);
    m_client->reconnectToHost(host, static_cast<quint16>(port));
    showLoginDialog();
}

void AdminWindow::onUserListReceived(const QJsonArray &users) {
    m_userList->clear();
    for (const QJsonValue &val : users) {
        const QJsonObject obj = val.toObject();
        const QString userId = obj.value("user_id").toString();
        const QString role = obj.value("role").toString();
        const bool disabled = obj.value("disabled").toBool(false);
        QString label = QString("%1 (%2)%3").arg(userId, role, disabled ? " [disabled]" : "");
        auto *item = new QListWidgetItem(label, m_userList);
        item->setData(Qt::UserRole, userId);
    }
}

void AdminWindow::onSetUserStatusResult(bool ok, const QString &message) {
    if (!ok) {
        QMessageBox::warning(this, "User Status", message);
        return;
    }
    QMessageBox::information(this, "User Status", message);
    m_client->requestUserList();
}
