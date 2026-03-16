#include "client/dialogs/LoginDialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

LoginDialog::LoginDialog(QWidget *parent) : QDialog(parent) {
    // Basic login dialog layout.
    setWindowTitle("Login");
    setModal(true);
    setFixedWidth(360);

    auto *root = new QVBoxLayout(this);

    m_statusLabel = new QLabel("Disconnected", this);
    m_statusLabel->setStyleSheet("color:#6b7280;");
    root->addWidget(m_statusLabel);

    m_userIdInput = new QLineEdit(this);
    m_passwordInput = new QLineEdit(this);
    m_passwordInput->setEchoMode(QLineEdit::Password);

    root->addWidget(new QLabel("User ID", this));
    root->addWidget(m_userIdInput);
    root->addWidget(new QLabel("Password", this));
    root->addWidget(m_passwordInput);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setStyleSheet("color:#b91c1c;");
    root->addWidget(m_errorLabel);

    auto *actions = new QHBoxLayout();
    m_exitBtn = new QPushButton("Exit", this);
    m_loginBtn = new QPushButton("Login", this);
    actions->addWidget(m_exitBtn);
    actions->addWidget(m_loginBtn);
    root->addLayout(actions);

    connect(m_loginBtn, &QPushButton::clicked, this, &LoginDialog::onLoginClicked);
    connect(m_exitBtn, &QPushButton::clicked, this, &LoginDialog::exitRequested);
}

void LoginDialog::setError(const QString &message) {
    // Surface login failures to the user.
    m_errorLabel->setText(message);
}

void LoginDialog::setStatus(const QString &message) {
    // Update connection status text.
    m_statusLabel->setText(message);
}

void LoginDialog::setLoginEnabled(bool enabled) {
    // Enable login controls only when connected.
    m_loginBtn->setEnabled(enabled);
}

void LoginDialog::setUserId(const QString &userId) {
    // Populate the user id field from the main window.
    m_userIdInput->setText(userId);
}

void LoginDialog::clearFields() {
    m_userIdInput->clear();
    m_passwordInput->clear();
}

QString LoginDialog::userId() const {
    return m_userIdInput->text().trimmed();
}

QString LoginDialog::password() const {
    return m_passwordInput->text();
}

void LoginDialog::onLoginClicked() {
    // Emit the login request to the main window.
    emit loginRequested(userId(), password());
}
