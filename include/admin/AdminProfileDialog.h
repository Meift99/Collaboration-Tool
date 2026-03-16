#pragma once

#include <QDialog>

class QLabel;
class QPushButton;

class AdminProfileDialog : public QDialog {
    Q_OBJECT
public:
    // Profile view for admin (read-only account info).
    explicit AdminProfileDialog(QWidget *parent = nullptr);

    void setAccountInfo(const QString &userId, const QString &role);

signals:
    void changePasswordRequested();

private slots:
    void onChangePasswordClicked();
    void onCloseClicked();

private:
    QLabel *m_userIdLabel;
    QLabel *m_roleLabel;
    QPushButton *m_changePasswordBtn;
    QPushButton *m_closeBtn;
};
