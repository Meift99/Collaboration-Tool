#include "admin/AdminChangePasswordDialog.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

AdminChangePasswordDialog::AdminChangePasswordDialog(QWidget *parent) : QDialog(parent) {
    // Basic change-password layout for admins.
    setWindowTitle("Change Password");
    setModal(true);
    setFixedWidth(360);

    auto *root = new QVBoxLayout(this);

    m_oldPasswordInput = new QLineEdit(this);
    m_oldPasswordInput->setEchoMode(QLineEdit::Password);
    m_newPasswordInput = new QLineEdit(this);
    m_newPasswordInput->setEchoMode(QLineEdit::Password);
    m_confirmPasswordInput = new QLineEdit(this);
    m_confirmPasswordInput->setEchoMode(QLineEdit::Password);

    root->addWidget(new QLabel("Old Password", this));
    root->addWidget(m_oldPasswordInput);
    root->addWidget(new QLabel("New Password", this));
    root->addWidget(m_newPasswordInput);
    root->addWidget(new QLabel("Confirm Password", this));
    root->addWidget(m_confirmPasswordInput);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setStyleSheet("color:#b91c1c;");
    root->addWidget(m_errorLabel);

    auto *actions = new QHBoxLayout();
    m_closeBtn = new QPushButton("Close", this);
    m_submitBtn = new QPushButton("Update Password", this);
    actions->addWidget(m_closeBtn);
    actions->addWidget(m_submitBtn);
    root->addLayout(actions);

    connect(m_submitBtn, &QPushButton::clicked, this, &AdminChangePasswordDialog::onSubmitClicked);
    connect(m_closeBtn, &QPushButton::clicked, this, &AdminChangePasswordDialog::close);
}

void AdminChangePasswordDialog::setError(const QString &message) {
    // Display validation errors.
    m_errorLabel->setText(message);
}

QString AdminChangePasswordDialog::oldPassword() const {
    return m_oldPasswordInput->text();
}

QString AdminChangePasswordDialog::newPassword() const {
    return m_newPasswordInput->text();
}

QString AdminChangePasswordDialog::confirmPassword() const {
    return m_confirmPasswordInput->text();
}

void AdminChangePasswordDialog::onSubmitClicked() {
    // Emit change request to admin window.
    emit passwordChangeRequested(oldPassword(), newPassword(), confirmPassword());
}
