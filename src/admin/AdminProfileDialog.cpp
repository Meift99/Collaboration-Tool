#include "admin/AdminProfileDialog.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

AdminProfileDialog::AdminProfileDialog(QWidget *parent) : QDialog(parent) {
    // Read-only admin profile layout.
    setWindowTitle("Admin Profile");
    setModal(true);
    setFixedWidth(360);

    auto *root = new QVBoxLayout(this);
    root->setSpacing(10);

    auto *header = new QLabel("Account Details", this);
    header->setStyleSheet("font-weight:600; color:#2f3b52;");
    root->addWidget(header);

    m_userIdLabel = new QLabel(this);
    m_roleLabel = new QLabel(this);
    m_userIdLabel->setStyleSheet("color:#1f2937;");
    m_roleLabel->setStyleSheet("color:#1f2937;");

    root->addWidget(new QLabel("User ID", this));
    root->addWidget(m_userIdLabel);
    root->addWidget(new QLabel("Role", this));
    root->addWidget(m_roleLabel);

    m_changePasswordBtn = new QPushButton("Change Password", this);
    m_closeBtn = new QPushButton("Close", this);
    root->addWidget(m_changePasswordBtn);
    root->addWidget(m_closeBtn);

    connect(m_changePasswordBtn, &QPushButton::clicked, this,
            &AdminProfileDialog::onChangePasswordClicked);
    connect(m_closeBtn, &QPushButton::clicked, this, &AdminProfileDialog::onCloseClicked);
}

void AdminProfileDialog::setAccountInfo(const QString &userId, const QString &role) {
    m_userIdLabel->setText(userId);
    m_roleLabel->setText(role);
}

void AdminProfileDialog::onChangePasswordClicked() {
    emit changePasswordRequested();
}

void AdminProfileDialog::onCloseClicked() {
    close();
}
