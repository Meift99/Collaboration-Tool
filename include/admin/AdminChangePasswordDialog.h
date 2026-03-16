#pragma once

#include <QDialog>

class QLineEdit;
class QLabel;
class QPushButton;

class AdminChangePasswordDialog : public QDialog {
    Q_OBJECT
public:
    // Dialog for admin password changes.
    explicit AdminChangePasswordDialog(QWidget *parent = nullptr);

    void setError(const QString &message);
    QString oldPassword() const;
    QString newPassword() const;
    QString confirmPassword() const;

signals:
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
