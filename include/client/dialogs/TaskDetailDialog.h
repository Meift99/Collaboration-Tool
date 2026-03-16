#pragma once

#include <QDialog>
#include <QJsonObject>

class QLabel;
class QTextEdit;
class QPushButton;
class QListWidget;

class TaskDetailDialog : public QDialog {
    Q_OBJECT
public:
    explicit TaskDetailDialog(QWidget *parent = nullptr);
    void setTask(const QJsonObject &task);
    void setAdminControlsEnabled(bool enabled);

signals:
    void downloadFileRequested(const QString &fileId, const QString &fileName);
    void editRequested(int id);
    void deleteRequested(int id);

private:
    QLabel *m_titleLabel;
    QLabel *m_statusLabel;
    QLabel *m_priorityLabel;
    QLabel *m_createdLabel;
    QLabel *m_updatedLabel;
    QTextEdit *m_detailsView;
    QListWidget *m_imageList;
    QListWidget *m_attachmentList;
    QPushButton *m_closeBtn;
    QPushButton *m_downloadImageBtn;
    QPushButton *m_downloadAttachmentBtn;
    QPushButton *m_editBtn;
    QPushButton *m_deleteBtn;
    int m_taskId = 0;
};
