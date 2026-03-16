#pragma once

#include <QDialog>
#include <QJsonObject>
#include <QStringList>

class QLineEdit;
class QTextEdit;
class QLabel;
class QComboBox;
class QSpinBox;
class QPushButton;
class QListWidget;

class TaskEditDialog : public QDialog {
    Q_OBJECT
public:
    explicit TaskEditDialog(QWidget *parent = nullptr);
    void setTask(const QJsonObject &task);

signals:
    void taskEditRequested(int id, const QString &title, const QString &details, const QString &status,
                           int priority, const QStringList &imagePaths,
                           const QStringList &attachmentPaths, const QStringList &removeFileIds);

private slots:
    void onSaveClicked();
    void onAddImages();
    void onRemoveSelectedImage();
    void onAddAttachments();
    void onRemoveSelectedAttachment();
    void onRemoveExistingImage();
    void onRemoveExistingAttachment();

private:
    int m_taskId = 0;
    QLineEdit *m_titleInput;
    QTextEdit *m_detailsInput;
    QComboBox *m_statusCombo;
    QSpinBox *m_prioritySpin;
    QListWidget *m_existingImages;
    QListWidget *m_existingAttachments;
    QListWidget *m_newImages;
    QListWidget *m_newAttachments;
    QLabel *m_errorLabel;
    QPushButton *m_saveBtn;
    QPushButton *m_cancelBtn;
    QPushButton *m_addImageBtn;
    QPushButton *m_removeImageBtn;
    QPushButton *m_addAttachmentBtn;
    QPushButton *m_removeAttachmentBtn;
    QPushButton *m_removeExistingImageBtn;
    QPushButton *m_removeExistingAttachmentBtn;

    QStringList m_removedFileIds;
};
