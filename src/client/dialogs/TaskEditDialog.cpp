#include "client/dialogs/TaskEditDialog.h"

#include <QComboBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QAbstractItemView>
#include <QPushButton>
#include <QSpinBox>
#include <QTextEdit>
#include <QFileInfo>
#include <QJsonArray>
#include <QVBoxLayout>

TaskEditDialog::TaskEditDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Edit Task");
    setModal(true);
    setMinimumWidth(420);

    auto *root = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    m_titleInput = new QLineEdit(this);
    m_detailsInput = new QTextEdit(this);
    m_detailsInput->setFixedHeight(100);

    m_statusCombo = new QComboBox(this);
    m_statusCombo->addItems({"todo", "inprogress", "done"});

    m_prioritySpin = new QSpinBox(this);
    m_prioritySpin->setRange(1, 5);

    m_existingImages = new QListWidget(this);
    m_existingImages->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_existingAttachments = new QListWidget(this);
    m_existingAttachments->setSelectionMode(QAbstractItemView::ExtendedSelection);

    m_newImages = new QListWidget(this);
    m_newImages->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_addImageBtn = new QPushButton("Add Images", this);
    m_removeImageBtn = new QPushButton("Remove Selected", this);
    m_removeExistingImageBtn = new QPushButton("Remove Existing", this);
    auto *imageButtons = new QHBoxLayout();
    imageButtons->addWidget(m_addImageBtn);
    imageButtons->addWidget(m_removeImageBtn);
    imageButtons->addWidget(m_removeExistingImageBtn);

    m_newAttachments = new QListWidget(this);
    m_newAttachments->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_addAttachmentBtn = new QPushButton("Add Attachments", this);
    m_removeAttachmentBtn = new QPushButton("Remove Selected", this);
    m_removeExistingAttachmentBtn = new QPushButton("Remove Existing", this);
    auto *attachmentButtons = new QHBoxLayout();
    attachmentButtons->addWidget(m_addAttachmentBtn);
    attachmentButtons->addWidget(m_removeAttachmentBtn);
    attachmentButtons->addWidget(m_removeExistingAttachmentBtn);

    form->addRow("Title", m_titleInput);
    form->addRow("Details", m_detailsInput);
    form->addRow("Status", m_statusCombo);
    form->addRow("Priority (1-5)", m_prioritySpin);
    form->addRow("Existing Images", m_existingImages);
    form->addRow("Add Images", m_newImages);
    form->addRow("", imageButtons);
    form->addRow("Existing Attachments", m_existingAttachments);
    form->addRow("Add Attachments", m_newAttachments);
    form->addRow("", attachmentButtons);

    root->addLayout(form);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setStyleSheet("color:#b91c1c;");
    root->addWidget(m_errorLabel);

    auto *actions = new QHBoxLayout();
    actions->addStretch(1);
    m_cancelBtn = new QPushButton("Cancel", this);
    m_saveBtn = new QPushButton("Save", this);
    actions->addWidget(m_cancelBtn);
    actions->addWidget(m_saveBtn);
    root->addLayout(actions);

    connect(m_saveBtn, &QPushButton::clicked, this, &TaskEditDialog::onSaveClicked);
    connect(m_cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_addImageBtn, &QPushButton::clicked, this, &TaskEditDialog::onAddImages);
    connect(m_removeImageBtn, &QPushButton::clicked, this, &TaskEditDialog::onRemoveSelectedImage);
    connect(m_removeExistingImageBtn, &QPushButton::clicked, this, &TaskEditDialog::onRemoveExistingImage);
    connect(m_addAttachmentBtn, &QPushButton::clicked, this, &TaskEditDialog::onAddAttachments);
    connect(m_removeAttachmentBtn, &QPushButton::clicked, this, &TaskEditDialog::onRemoveSelectedAttachment);
    connect(m_removeExistingAttachmentBtn, &QPushButton::clicked, this, &TaskEditDialog::onRemoveExistingAttachment);
}

void TaskEditDialog::setTask(const QJsonObject &task) {
    m_taskId = task.value("id").toInt();
    m_titleInput->setText(task.value("title").toString());
    m_detailsInput->setPlainText(task.value("details").toString());
    const QString status = task.value("status").toString();
    const int index = m_statusCombo->findText(status);
    if (index >= 0) {
        m_statusCombo->setCurrentIndex(index);
    }
    m_prioritySpin->setValue(task.value("priority").toInt());
    m_existingImages->clear();
    m_existingAttachments->clear();
    m_removedFileIds.clear();
    const QJsonArray files = task.value("files").toArray();
    for (const QJsonValue &val : files) {
        const QJsonObject obj = val.toObject();
        const QString kind = obj.value("kind").toString();
        const QString name = obj.value("file_name").toString();
        const QString fileId = obj.value("file_id").toString();
        auto *item = new QListWidgetItem(name.isEmpty() ? "(unnamed)" : name);
        item->setData(Qt::UserRole, fileId);
        if (kind == "image") {
            m_existingImages->addItem(item);
        } else if (kind == "attachment") {
            m_existingAttachments->addItem(item);
        }
    }
    if (m_existingImages->count() == 0) {
        m_existingImages->addItem("(none)");
    }
    if (m_existingAttachments->count() == 0) {
        m_existingAttachments->addItem("(none)");
    }
    m_newImages->clear();
    m_newAttachments->clear();
    m_errorLabel->clear();
}

void TaskEditDialog::onSaveClicked() {
    if (m_taskId <= 0) {
        return;
    }
    const QString title = m_titleInput->text().trimmed();
    if (title.isEmpty()) {
        m_errorLabel->setText("Title is required");
        return;
    }
    m_errorLabel->clear();
    QStringList images;
    for (int i = 0; i < m_newImages->count(); ++i) {
        images.append(m_newImages->item(i)->data(Qt::UserRole).toString());
    }
    QStringList attachments;
    for (int i = 0; i < m_newAttachments->count(); ++i) {
        attachments.append(m_newAttachments->item(i)->data(Qt::UserRole).toString());
    }
    emit taskEditRequested(m_taskId, title, m_detailsInput->toPlainText(),
                           m_statusCombo->currentText(), m_prioritySpin->value(),
                           images, attachments, m_removedFileIds);
}

void TaskEditDialog::onAddImages() {
    const QStringList paths = QFileDialog::getOpenFileNames(this, "Select Images");
    for (const QString &path : paths) {
        if (path.isEmpty()) {
            continue;
        }
        auto *item = new QListWidgetItem(QFileInfo(path).fileName(), m_newImages);
        item->setData(Qt::UserRole, path);
    }
}

void TaskEditDialog::onRemoveSelectedImage() {
    const QList<QListWidgetItem *> items = m_newImages->selectedItems();
    for (QListWidgetItem *item : items) {
        delete item;
    }
}

void TaskEditDialog::onAddAttachments() {
    const QStringList paths = QFileDialog::getOpenFileNames(this, "Select Attachments");
    for (const QString &path : paths) {
        if (path.isEmpty()) {
            continue;
        }
        auto *item = new QListWidgetItem(QFileInfo(path).fileName(), m_newAttachments);
        item->setData(Qt::UserRole, path);
    }
}

void TaskEditDialog::onRemoveSelectedAttachment() {
    const QList<QListWidgetItem *> items = m_newAttachments->selectedItems();
    for (QListWidgetItem *item : items) {
        delete item;
    }
}

void TaskEditDialog::onRemoveExistingImage() {
    const QList<QListWidgetItem *> items = m_existingImages->selectedItems();
    for (QListWidgetItem *item : items) {
        const QString fileId = item->data(Qt::UserRole).toString();
        if (!fileId.isEmpty()) {
            m_removedFileIds.append(fileId);
        }
        delete item;
    }
    if (m_existingImages->count() == 0) {
        m_existingImages->addItem("(none)");
    }
}

void TaskEditDialog::onRemoveExistingAttachment() {
    const QList<QListWidgetItem *> items = m_existingAttachments->selectedItems();
    for (QListWidgetItem *item : items) {
        const QString fileId = item->data(Qt::UserRole).toString();
        if (!fileId.isEmpty()) {
            m_removedFileIds.append(fileId);
        }
        delete item;
    }
    if (m_existingAttachments->count() == 0) {
        m_existingAttachments->addItem("(none)");
    }
}
