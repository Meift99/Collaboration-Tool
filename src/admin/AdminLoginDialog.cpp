#include "admin/AdminLoginDialog.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

AdminLoginDialog::AdminLoginDialog(QWidget *parent) : QDialog(parent) {
    // Basic admin login layout.
    setWindowTitle("Admin Login");
    setModal(true);
    setFixedWidth(360);

    auto *root = new QVBoxLayout(this);

    m_statusLabel = new QLabel("Connecting to server", this);
    m_statusLabel->setStyleSheet("color:#6b7280;");
    root->addWidget(m_statusLabel);

    m_userIdInput = new QLineEdit(this);
    m_passwordInput = new QLineEdit(this);
    m_passwordInput->setEchoMode(QLineEdit::Password);

    root->addWidget(new QLabel("Admin ID", this));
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

    connect(m_loginBtn, &QPushButton::clicked, this, &AdminLoginDialog::onLoginClicked);
    connect(m_exitBtn, &QPushButton::clicked, this, &AdminLoginDialog::exitRequested);
}

void AdminLoginDialog::setError(const QString &message) {
    // Surface login failures.
    m_errorLabel->setText(message);
}

void AdminLoginDialog::setStatus(const QString &message) {
    // Update connection status.
    m_statusLabel->setText(message);
}

void AdminLoginDialog::setLoginEnabled(bool enabled) {
    // Enable login only when connected.
    m_loginBtn->setEnabled(enabled);
}

void AdminLoginDialog::clearFields() {
    // Clear previous credentials.
    m_userIdInput->clear();
    m_passwordInput->clear();
}

QString AdminLoginDialog::userId() const {
    return m_userIdInput->text().trimmed();
}

QString AdminLoginDialog::password() const {
    return m_passwordInput->text();
}

void AdminLoginDialog::onLoginClicked() {
    // Emit the login request to the admin window.
    emit loginRequested(userId(), password());
}
