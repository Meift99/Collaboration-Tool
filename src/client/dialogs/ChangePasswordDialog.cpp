#include "client/dialogs/ChangePasswordDialog.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

ChangePasswordDialog::ChangePasswordDialog(QWidget *parent) : QDialog(parent) {
    // Basic change-password dialog layout.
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

    connect(m_submitBtn, &QPushButton::clicked, this, &ChangePasswordDialog::onSubmitClicked);
    connect(m_closeBtn, &QPushButton::clicked, this, &ChangePasswordDialog::close);
}

void ChangePasswordDialog::setError(const QString &message) {
    // Display validation or server errors.
    m_errorLabel->setText(message);
}

QString ChangePasswordDialog::oldPassword() const {
    return m_oldPasswordInput->text();
}

QString ChangePasswordDialog::newPassword() const {
    return m_newPasswordInput->text();
}

QString ChangePasswordDialog::confirmPassword() const {
    return m_confirmPasswordInput->text();
}

void ChangePasswordDialog::onSubmitClicked() {
    // Emit the change request to the main window.
    emit passwordChangeRequested(oldPassword(), newPassword(), confirmPassword());
}
