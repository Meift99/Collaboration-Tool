#pragma once

#include <QDialog>

class QLineEdit;
class QLabel;
class QPushButton;

class LoginDialog : public QDialog {
    Q_OBJECT
public:
    // Login UI for user id + password.
    explicit LoginDialog(QWidget *parent = nullptr);

    // Update UI with an error message.
    void setError(const QString &message);
    void setStatus(const QString &message);
    void setLoginEnabled(bool enabled);
    void setUserId(const QString &userId);
    void clearFields();
    QString userId() const;
    QString password() const;

signals:
    // Emitted when the user presses login.
    void loginRequested(const QString &userId, const QString &password);
    void exitRequested();

private slots:
    void onLoginClicked();

private:
    QLineEdit *m_userIdInput;
    QLineEdit *m_passwordInput;
    QLabel *m_errorLabel;
    QLabel *m_statusLabel;
    QPushButton *m_loginBtn;
    QPushButton *m_exitBtn;
};
