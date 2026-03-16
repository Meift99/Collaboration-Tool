#include "client/dialogs/TaskCreateDialog.h"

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
#include <QVBoxLayout>

TaskCreateDialog::TaskCreateDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Create Task");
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
    m_prioritySpin->setValue(3);

    m_imageList = new QListWidget(this);
    m_imageList->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_addImageBtn = new QPushButton("Add Images", this);
    m_removeImageBtn = new QPushButton("Remove Selected", this);
    auto *imageButtons = new QHBoxLayout();
    imageButtons->addWidget(m_addImageBtn);
    imageButtons->addWidget(m_removeImageBtn);

    m_attachmentList = new QListWidget(this);
    m_attachmentList->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_addAttachmentBtn = new QPushButton("Add Attachments", this);
    m_removeAttachmentBtn = new QPushButton("Remove Selected", this);
    auto *attachmentButtons = new QHBoxLayout();
    attachmentButtons->addWidget(m_addAttachmentBtn);
    attachmentButtons->addWidget(m_removeAttachmentBtn);

    form->addRow("Title", m_titleInput);
    form->addRow("Details", m_detailsInput);
    form->addRow("Status", m_statusCombo);
    form->addRow("Priority (1-5)", m_prioritySpin);
    form->addRow("Images", m_imageList);
    form->addRow("", imageButtons);
    form->addRow("Attachments", m_attachmentList);
    form->addRow("", attachmentButtons);

    root->addLayout(form);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setStyleSheet("color:#b91c1c;");
    root->addWidget(m_errorLabel);

    auto *actions = new QHBoxLayout();
    actions->addStretch(1);
    m_cancelBtn = new QPushButton("Cancel", this);
    m_createBtn = new QPushButton("Create", this);
    actions->addWidget(m_cancelBtn);
    actions->addWidget(m_createBtn);
    root->addLayout(actions);

    connect(m_createBtn, &QPushButton::clicked, this, &TaskCreateDialog::onCreateClicked);
    connect(m_cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_addImageBtn, &QPushButton::clicked, this, &TaskCreateDialog::onAddImages);
    connect(m_removeImageBtn, &QPushButton::clicked, this, &TaskCreateDialog::onRemoveSelectedImage);
    connect(m_addAttachmentBtn, &QPushButton::clicked, this, &TaskCreateDialog::onAddAttachments);
    connect(m_removeAttachmentBtn, &QPushButton::clicked, this, &TaskCreateDialog::onRemoveSelectedAttachment);
}

void TaskCreateDialog::onCreateClicked() {
    const QString title = m_titleInput->text().trimmed();
    if (title.isEmpty()) {
        m_errorLabel->setText("Title is required");
        return;
    }
    m_errorLabel->clear();
    QStringList images;
    for (int i = 0; i < m_imageList->count(); ++i) {
        images.append(m_imageList->item(i)->data(Qt::UserRole).toString());
    }
    QStringList attachments;
    for (int i = 0; i < m_attachmentList->count(); ++i) {
        attachments.append(m_attachmentList->item(i)->data(Qt::UserRole).toString());
    }
    emit taskCreateRequested(title, m_detailsInput->toPlainText(),
                             m_statusCombo->currentText(), m_prioritySpin->value(),
                             images, attachments);
}

void TaskCreateDialog::onAddImages() {
    const QStringList paths = QFileDialog::getOpenFileNames(this, "Select Images");
    for (const QString &path : paths) {
        if (path.isEmpty()) {
            continue;
        }
        auto *item = new QListWidgetItem(QFileInfo(path).fileName(), m_imageList);
        item->setData(Qt::UserRole, path);
    }
}

void TaskCreateDialog::onRemoveSelectedImage() {
    const QList<QListWidgetItem *> items = m_imageList->selectedItems();
    for (QListWidgetItem *item : items) {
        delete item;
    }
}

void TaskCreateDialog::onAddAttachments() {
    const QStringList paths = QFileDialog::getOpenFileNames(this, "Select Attachments");
    for (const QString &path : paths) {
        if (path.isEmpty()) {
            continue;
        }
        auto *item = new QListWidgetItem(QFileInfo(path).fileName(), m_attachmentList);
        item->setData(Qt::UserRole, path);
    }
}

void TaskCreateDialog::onRemoveSelectedAttachment() {
    const QList<QListWidgetItem *> items = m_attachmentList->selectedItems();
    for (QListWidgetItem *item : items) {
        delete item;
    }
}
