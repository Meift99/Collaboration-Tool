#pragma once

#include <QDialog>

class QLineEdit;
class QLabel;
class QPushButton;

class ChangePasswordDialog : public QDialog {
    Q_OBJECT
public:
    // Dialog for changing user passwords.
    explicit ChangePasswordDialog(QWidget *parent = nullptr);

    // Update UI with an error message.
    void setError(const QString &message);
    QString oldPassword() const;
    QString newPassword() const;
    QString confirmPassword() const;

signals:
    // Emitted when the user submits a password change.
    void passwordChangeRequested(const QString &oldPassword, const QString &newPassword,
                                 const QString &confirmPassword);

private slots:
    void onSubmitClicked();

private:
    QLineEdit *m_oldPasswordInput;
    QLineEdit *m_newPasswordInput;
    QLineEdit *m_confirmPasswordInput;
    QLabel *m_errorLabel;
    QPushButton *m_submitBtn;
    QPushButton *m_closeBtn;
};
