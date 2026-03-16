#pragma once

#include <QDialog>

class QLineEdit;
class QTextEdit;
class QLabel;
class QPushButton;

class ProfileDialog : public QDialog {
    Q_OBJECT
public:
    // Dialog for editing nickname and bio.
    explicit ProfileDialog(QWidget *parent = nullptr);

    void setProfile(const QString &nickname, const QString &bio);
    QString nickname() const;
    QString bio() const;

signals:
    // Emitted when the user saves profile data.
    void profileSaveRequested(const QString &nickname, const QString &bio);
    // Emitted when the user wants to change password.
    void changePasswordRequested();

private slots:
    void onSaveClicked();
    void onChangePasswordClicked();
    void onCloseClicked();

private:
    QLineEdit *m_nicknameInput;
    QTextEdit *m_bioInput;
    QPushButton *m_saveBtn;
    QPushButton *m_changePasswordBtn;
    QPushButton *m_closeBtn;
};
