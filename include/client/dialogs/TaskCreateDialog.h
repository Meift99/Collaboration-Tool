#pragma once

#include <QDialog>
#include <QStringList>

class QLineEdit;
class QTextEdit;
class QLabel;
class QComboBox;
class QSpinBox;
class QPushButton;
class QListWidget;

class TaskCreateDialog : public QDialog {
    Q_OBJECT
public:
    explicit TaskCreateDialog(QWidget *parent = nullptr);

signals:
    void taskCreateRequested(const QString &title, const QString &details, const QString &status,
                             int priority, const QStringList &imagePaths,
                             const QStringList &attachmentPaths);

private slots:
    void onCreateClicked();
    void onAddImages();
    void onRemoveSelectedImage();
    void onAddAttachments();
    void onRemoveSelectedAttachment();

private:
    QLineEdit *m_titleInput;
    QTextEdit *m_detailsInput;
    QComboBox *m_statusCombo;
    QSpinBox *m_prioritySpin;
    QListWidget *m_imageList;
    QListWidget *m_attachmentList;
    QLabel *m_errorLabel;
    QPushButton *m_createBtn;
    QPushButton *m_cancelBtn;
    QPushButton *m_addImageBtn;
    QPushButton *m_removeImageBtn;
    QPushButton *m_addAttachmentBtn;
    QPushButton *m_removeAttachmentBtn;
};
