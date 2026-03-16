#include "client/dialogs/TaskDetailDialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QListWidget>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QJsonArray>

TaskDetailDialog::TaskDetailDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Task Details");
    setModal(true);
    setMinimumWidth(480);

    auto *root = new QVBoxLayout(this);
    m_titleLabel = new QLabel(this);
    m_statusLabel = new QLabel(this);
    m_priorityLabel = new QLabel(this);
    m_createdLabel = new QLabel(this);
    m_updatedLabel = new QLabel(this);

    root->addWidget(m_titleLabel);
    root->addWidget(m_statusLabel);
    root->addWidget(m_priorityLabel);
    root->addWidget(m_createdLabel);
    root->addWidget(m_updatedLabel);

    m_detailsView = new QTextEdit(this);
    m_detailsView->setReadOnly(true);
    m_detailsView->setFixedHeight(120);
    root->addWidget(m_detailsView);

    m_imageList = new QListWidget(this);
    m_attachmentList = new QListWidget(this);
    root->addWidget(new QLabel("Images", this));
    root->addWidget(m_imageList);
    root->addWidget(new QLabel("Attachments", this));
    root->addWidget(m_attachmentList);

    auto *actions = new QHBoxLayout();
    m_downloadImageBtn = new QPushButton("Download Image", this);
    m_downloadAttachmentBtn = new QPushButton("Download Attachment", this);
    m_editBtn = new QPushButton("Edit", this);
    m_deleteBtn = new QPushButton("Delete", this);
    actions->addStretch(1);
    m_closeBtn = new QPushButton("Close", this);
    actions->addWidget(m_downloadImageBtn);
    actions->addWidget(m_downloadAttachmentBtn);
    actions->addWidget(m_editBtn);
    actions->addWidget(m_deleteBtn);
    actions->addWidget(m_closeBtn);
    root->addLayout(actions);

    connect(m_closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(m_downloadImageBtn, &QPushButton::clicked, this, [this]() {
        QListWidgetItem *item = m_imageList->currentItem();
        if (!item) {
            return;
        }
        const QString fileId = item->data(Qt::UserRole).toString();
        if (fileId.isEmpty()) {
            return;
        }
        emit downloadFileRequested(fileId, item->data(Qt::UserRole + 1).toString());
    });
    connect(m_downloadAttachmentBtn, &QPushButton::clicked, this, [this]() {
        QListWidgetItem *item = m_attachmentList->currentItem();
        if (!item) {
            return;
        }
        const QString fileId = item->data(Qt::UserRole).toString();
        if (fileId.isEmpty()) {
            return;
        }
        emit downloadFileRequested(fileId, item->data(Qt::UserRole + 1).toString());
    });
    connect(m_editBtn, &QPushButton::clicked, this, [this]() {
        if (m_taskId > 0) {
            emit editRequested(m_taskId);
        }
    });
    connect(m_deleteBtn, &QPushButton::clicked, this, [this]() {
        if (m_taskId > 0) {
            emit deleteRequested(m_taskId);
        }
    });

    setAdminControlsEnabled(false);
}

void TaskDetailDialog::setTask(const QJsonObject &task) {
    m_taskId = task.value("id").toInt();
    const QString title = task.value("title").toString();
    const QString status = task.value("status").toString();
    const int priority = task.value("priority").toInt();
    const QString details = task.value("details").toString();
    const QString createdAt = task.value("created_at").toString();
    const QString updatedAt = task.value("updated_at").toString();
    m_imageList->clear();
    m_attachmentList->clear();
    const QJsonArray files = task.value("files").toArray();
    for (const QJsonValue &val : files) {
        const QJsonObject obj = val.toObject();
        const QString kind = obj.value("kind").toString();
        const QString name = obj.value("file_name").toString();
        const QString fileId = obj.value("file_id").toString();
        auto *item = new QListWidgetItem(name.isEmpty() ? "(unnamed)" : name);
        item->setData(Qt::UserRole, fileId);
        item->setData(Qt::UserRole + 1, name);
        if (kind == "image") {
            m_imageList->addItem(item);
        } else if (kind == "attachment") {
            m_attachmentList->addItem(item);
        }
    }
    if (m_imageList->count() == 0) {
        m_imageList->addItem("(none)");
    }
    if (m_attachmentList->count() == 0) {
        m_attachmentList->addItem("(none)");
    }

    m_titleLabel->setText(QString("Title: %1").arg(title));
    m_statusLabel->setText(QString("Status: %1").arg(status));
    m_priorityLabel->setText(QString("Priority: %1").arg(priority));
    m_createdLabel->setText(QString("Created: %1").arg(createdAt.isEmpty() ? "-" : createdAt));
    m_updatedLabel->setText(QString("Updated: %1").arg(updatedAt.isEmpty() ? "-" : updatedAt));
    m_detailsView->setPlainText(details);

    m_downloadImageBtn->setEnabled(m_imageList->count() > 0 && m_imageList->item(0)->text() != "(none)");
    m_downloadAttachmentBtn->setEnabled(m_attachmentList->count() > 0 && m_attachmentList->item(0)->text() != "(none)");
}

void TaskDetailDialog::setAdminControlsEnabled(bool enabled) {
    m_editBtn->setVisible(enabled);
    m_deleteBtn->setVisible(enabled);
}
