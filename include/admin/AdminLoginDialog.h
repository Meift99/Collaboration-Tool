#pragma once

#include <QDialog>

class QLineEdit;
class QLabel;
class QPushButton;

class AdminLoginDialog : public QDialog {
    Q_OBJECT
public:
    // Admin login dialog.
    explicit AdminLoginDialog(QWidget *parent = nullptr);

    void setError(const QString &message);
    void setStatus(const QString &message);
    void setLoginEnabled(bool enabled);
    void clearFields();
    QString userId() const;
    QString password() const;

signals:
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
