#include "client/dialogs/ProfileDialog.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>

ProfileDialog::ProfileDialog(QWidget *parent) : QDialog(parent) {
    // Basic profile editor layout.
    setWindowTitle("Profile");
    setModal(true);
    setFixedWidth(420);

    auto *root = new QVBoxLayout(this);

    m_nicknameInput = new QLineEdit(this);
    m_bioInput = new QTextEdit(this);
    m_bioInput->setFixedHeight(120);

    root->addWidget(new QLabel("Nickname", this));
    root->addWidget(m_nicknameInput);
    root->addWidget(new QLabel("Bio", this));
    root->addWidget(m_bioInput);

    m_saveBtn = new QPushButton("Save Profile", this);
    m_changePasswordBtn = new QPushButton("Change Password", this);
    m_closeBtn = new QPushButton("Close", this);

    root->addWidget(m_saveBtn);
    root->addWidget(m_changePasswordBtn);
    root->addWidget(m_closeBtn);

    connect(m_saveBtn, &QPushButton::clicked, this, &ProfileDialog::onSaveClicked);
    connect(m_changePasswordBtn, &QPushButton::clicked, this, &ProfileDialog::onChangePasswordClicked);
    connect(m_closeBtn, &QPushButton::clicked, this, &ProfileDialog::onCloseClicked);
}

void ProfileDialog::setProfile(const QString &nickname, const QString &bio) {
    // Populate the dialog fields from the current profile.
    m_nicknameInput->setText(nickname);
    m_bioInput->setPlainText(bio);
}

QString ProfileDialog::nickname() const {
    return m_nicknameInput->text().trimmed();
}

QString ProfileDialog::bio() const {
    return m_bioInput->toPlainText().trimmed();
}

void ProfileDialog::onSaveClicked() {
    // Emit save event to the main window.
    emit profileSaveRequested(nickname(), bio());
}

void ProfileDialog::onChangePasswordClicked() {
    // Let the main window open the password dialog.
    emit changePasswordRequested();
}

void ProfileDialog::onCloseClicked() {
    close();
}
