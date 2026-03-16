#include "client/MainWindow.h"

#include "client/ChatClient.h"
#include "client/dialogs/ChangePasswordDialog.h"
#include "client/dialogs/LoginDialog.h"
#include "client/dialogs/ProfileDialog.h"
#include "client/dialogs/TaskCreateDialog.h"
#include "client/dialogs/TaskDetailDialog.h"
#include "client/dialogs/TaskEditDialog.h"
#include "shared/Auth.h"
#include "shared/Config.h"

#include <QAbstractSocket>
#include <QAbstractItemView>
#include <QApplication>
#include <QFont>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMimeDatabase>
#include <QMimeType>
#include <QPushButton>
#include <QSplitter>
#include <QTextCursor>
#include <QTextBrowser>
#include <QVBoxLayout>
#include <QWidget>
#include <QUrl>
#include <QDialog>
#include <QDialogButtonBox>
#include <QPixmap>
#include <QUrlQuery>
#include <QBuffer>
#include <QTime>
#include <QDateTime>
#include <algorithm>
#include <QStringList>

namespace {
const qint64 kMaxUploadBytes = 10 * 1024 * 1024;

bool loadFileBase64(const QString &path, QString &outName, QString &outData, QString &error) {
    outName.clear();
    outData.clear();
    if (path.trimmed().isEmpty()) {
        return true;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = "Unable to read file";
        return false;
    }
    if (file.size() > kMaxUploadBytes) {
        error = "File too large (max 10 MB)";
        return false;
    }
    const QByteArray raw = file.readAll();
    outName = QFileInfo(path).fileName();
    outData = QString::fromLatin1(raw.toBase64());
    return true;
}

bool appendFiles(const QStringList &paths, const QString &kind, QJsonArray &outFiles,
                 QString &error) {
    for (const QString &path : paths) {
        QString name;
        QString data;
        if (!loadFileBase64(path, name, data, error)) {
            return false;
        }
        if (name.isEmpty() || data.isEmpty()) {
            continue;
        }
        QJsonObject obj;
        obj["kind"] = kind;
        obj["file_name"] = name;
        obj["data"] = data;
        outFiles.append(obj);
    }
    return true;
}
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), m_client(new ChatClient(this)) {
    // Window basics.
    setWindowTitle("Collaboration Tool");
    setMinimumSize(900, 600);

    // Global application font.
    QFont appFont("Noto Sans", 10);
    QApplication::setFont(appFont);

    // Root layout for the window.
    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    // Header box for account actions.
    auto *connectionBox = new QGroupBox("Account", this);
    auto *connectionLayout = new QHBoxLayout(connectionBox);
    connectionLayout->setSpacing(10);

    m_profileBtn = new QPushButton("Profile", this);
    m_logoutBtn = new QPushButton("Logout", this);

    connectionLayout->addWidget(m_profileBtn);
    connectionLayout->addWidget(m_logoutBtn);
    connectionLayout->addStretch(1);

    // Chat panel.
    auto *chatBox = new QGroupBox("Team Chat", this);
    auto *chatLayout = new QVBoxLayout(chatBox);
    m_chatView = new QTextBrowser(this);
    m_chatView->setReadOnly(true);
    m_chatView->setAcceptRichText(true);
    m_chatView->setOpenExternalLinks(false);
    m_chatView->setOpenLinks(false);
    m_chatInput = new QLineEdit(this);
    m_chatInput->setPlaceholderText("Type a message and press Send");
    m_sendBtn = new QPushButton("Send", this);
    m_attachBtn = new QPushButton("Attach", this);
    m_clearAttachmentsBtn = new QPushButton("Clear", this);
    m_chatAttachmentList = new QListWidget(this);
    m_chatAttachmentList->setMaximumHeight(90);
    m_chatAttachmentList->setSelectionMode(QAbstractItemView::NoSelection);

    auto *chatInputRow = new QHBoxLayout();
    chatInputRow->addWidget(m_chatInput, 3);
    chatInputRow->addWidget(m_attachBtn, 1);
    chatInputRow->addWidget(m_sendBtn, 1);

    auto *chatAttachmentRow = new QHBoxLayout();
    chatAttachmentRow->addWidget(m_chatAttachmentList, 1);
    chatAttachmentRow->addWidget(m_clearAttachmentsBtn);

    chatLayout->addWidget(m_chatView);
    chatLayout->addLayout(chatInputRow);
    chatLayout->addLayout(chatAttachmentRow);

    // Task panel.
    auto *taskBox = new QGroupBox("Tasks", this);
    auto *taskLayout = new QVBoxLayout(taskBox);
    m_taskList = new QListWidget(this);
    m_addTaskBtn = new QPushButton("New Task", this);
    auto *taskActionRow = new QHBoxLayout();
    taskActionRow->addWidget(m_addTaskBtn);
    taskActionRow->addStretch(1);

    taskLayout->addWidget(m_taskList);
    taskLayout->addLayout(taskActionRow);

    // Split chat and tasks with resizable pane.
    auto *splitter = new QSplitter(this);
    splitter->addWidget(chatBox);
    splitter->addWidget(taskBox);
    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 1);

    root->addWidget(connectionBox);
    root->addWidget(splitter, 1);

    setCentralWidget(central);

    // Apply visual styling.
    setStyleSheet(
        "QMainWindow { background-color: #f4f6fb; }"
        "QGroupBox { background: #ffffff; border: 1px solid #e2e6ef; border-radius: 10px; "
        "           margin-top: 12px; font-weight: 600; }"
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; "
        "                   padding: 0 6px; color: #2f3b52; }"
        "QLineEdit, QTextEdit, QTextBrowser, QListWidget, QComboBox { background: #f9fafc; border: 1px solid #d8deea; "
        "        border-radius: 8px; padding: 6px; }"
        "QPushButton { background: #2f6fed; color: white; border: none; border-radius: 8px; "
        "              padding: 8px 14px; font-weight: 600; }"
        "QPushButton:hover { background: #275fcc; }"
        "QPushButton:disabled { background: #a8b3c8; }"
        "QLabel { color: #2f3b52; }"
    );

    // Wire UI events.
    connect(m_profileBtn, &QPushButton::clicked, this, &MainWindow::showProfileDialog);
    connect(m_logoutBtn, &QPushButton::clicked, this, &MainWindow::onLogoutClicked);
    connect(m_sendBtn, &QPushButton::clicked, this, &MainWindow::onSendClicked);
    connect(m_attachBtn, &QPushButton::clicked, this, &MainWindow::onAttachClicked);
    connect(m_clearAttachmentsBtn, &QPushButton::clicked, this, &MainWindow::onClearAttachmentsClicked);
    connect(m_chatView, &QTextBrowser::anchorClicked, this, &MainWindow::onChatLinkClicked);
    connect(m_addTaskBtn, &QPushButton::clicked, this, &MainWindow::onAddTaskClicked);
    connect(m_taskList, &QListWidget::itemClicked, this, &MainWindow::onTaskItemClicked);

    // Wire network events.
    connect(m_client, &ChatClient::systemMessage, this, &MainWindow::onSystemMessage);
    connect(m_client, &ChatClient::chatMessage, this, &MainWindow::onChatMessage);
    connect(m_client, &ChatClient::taskListReceived, this, &MainWindow::onTaskList);
    connect(m_client, &ChatClient::taskAdded, this, &MainWindow::onTaskAdded);
    connect(m_client, &ChatClient::taskUpdated, this, &MainWindow::onTaskUpdated);
    connect(m_client, &ChatClient::taskDeleted, this, &MainWindow::onTaskDeleted);
    connect(m_client, &ChatClient::taskFileReceived, this, &MainWindow::onTaskFileReceived);
    connect(m_client, &ChatClient::chatFileReceived, this, &MainWindow::onChatFileReceived);
    connect(m_client, &ChatClient::connectionStateChanged, this, &MainWindow::onConnectionState);
    connect(m_client, &ChatClient::connectionError, this, &MainWindow::onConnectionError);
    connect(m_client, &ChatClient::loginResult, this, &MainWindow::onLoginResult);
    connect(m_client, &ChatClient::profileResult, this, &MainWindow::onProfileResult);
    connect(m_client, &ChatClient::passwordResult, this, &MainWindow::onPasswordResult);

    // Disable workspace until authenticated.
    setWorkspaceEnabled(false);
    m_logoutBtn->setEnabled(false);
    m_addTaskBtn->setVisible(false);
}

void MainWindow::beginLoginFlow() {
    // Start connection and show login before revealing the main UI.
    hide();
    m_inLoginFlow = true;
    const QJsonObject config = Config::loadJson("config/client.json");
    const QString host = Config::getString(config, "host", "127.0.0.1");
    const int port = Config::getInt(config, "port", 45454);
    m_client->connectToHost(host, static_cast<quint16>(port));
    showLoginDialog();
}

void MainWindow::onLogoutClicked() {
    m_inLoginFlow = true;
    m_client->disconnectFromHost();
    resetUiForLogout();
}

void MainWindow::onSendClicked() {
    // Send a chat message from the input box.
    const QString text = m_chatInput->text().trimmed();
    if (text.isEmpty() && m_pendingAttachments.isEmpty()) {
        return;
    }
    QStringList imagePaths;
    QStringList attachmentPaths;
    for (const ChatAttachment &entry : m_pendingAttachments) {
        if (entry.kind == "image") {
            imagePaths.append(entry.path);
        } else {
            attachmentPaths.append(entry.path);
        }
    }
    QString error;
    QJsonArray files;
    if (!appendFiles(imagePaths, "image", files, error)) {
        QMessageBox::warning(this, "Upload", error);
        return;
    }
    if (!appendFiles(attachmentPaths, "attachment", files, error)) {
        QMessageBox::warning(this, "Upload", error);
        return;
    }
    m_client->sendChat(text, files);
    m_chatInput->clear();
    m_chatAttachmentList->clear();
    m_pendingAttachments.clear();
}

void MainWindow::onAddTaskClicked() {
    // Show task creation dialog.
    if (!m_isAdmin) {
        return;
    }
    if (!m_taskCreateDialog) {
        m_taskCreateDialog = new TaskCreateDialog(this);
        connect(m_taskCreateDialog, &TaskCreateDialog::taskCreateRequested, this,
                [this](const QString &title, const QString &details, const QString &status,
                       int priority, const QStringList &imagePaths,
                       const QStringList &attachmentPaths) {
                    QString error;
                    QJsonArray files;
                    if (!appendFiles(imagePaths, "image", files, error)) {
                        QMessageBox::warning(this, "Upload", error);
                        return;
                    }
                    if (!appendFiles(attachmentPaths, "attachment", files, error)) {
                        QMessageBox::warning(this, "Upload", error);
                        return;
                    }
                    m_client->sendTaskAdd(title, details, status, priority, files);
                    if (m_taskCreateDialog) {
                        m_taskCreateDialog->accept();
                    }
                });
    }
    m_taskCreateDialog->open();
}

void MainWindow::onTaskItemClicked(QListWidgetItem *item) {
    if (!item) {
        return;
    }
    const int id = item->data(Qt::UserRole).toInt();
    if (!m_taskCache.contains(id)) {
        return;
    }
    if (!m_taskDetailDialog) {
        m_taskDetailDialog = new TaskDetailDialog(this);
        connect(m_taskDetailDialog, &TaskDetailDialog::downloadFileRequested, this,
                [this](const QString &fileId, const QString &fileName) {
                    m_client->requestTaskFile(fileId, fileName);
                });
        connect(m_taskDetailDialog, &TaskDetailDialog::editRequested, this,
                [this](int id) {
                    if (!m_taskCache.contains(id)) {
                        return;
                    }
                    if (m_taskDetailDialog) {
                        m_taskDetailDialog->close();
                    }
                    if (!m_taskEditDialog) {
                        m_taskEditDialog = new TaskEditDialog(this);
                        connect(m_taskEditDialog, &TaskEditDialog::taskEditRequested, this,
                                [this](int taskId, const QString &title, const QString &details,
                                       const QString &status, int priority,
                                       const QStringList &imagePaths,
                                       const QStringList &attachmentPaths,
                                       const QStringList &removeFileIds) {
                                    QString error;
                                    QJsonArray files;
                                    if (!appendFiles(imagePaths, "image", files, error)) {
                                        QMessageBox::warning(this, "Upload", error);
                                        return;
                                    }
                                    if (!appendFiles(attachmentPaths, "attachment", files, error)) {
                                        QMessageBox::warning(this, "Upload", error);
                                        return;
                                    }
                                    QJsonArray removeFiles;
                                    for (const QString &fileId : removeFileIds) {
                                        if (fileId.isEmpty()) {
                                            continue;
                                        }
                                        QJsonObject obj;
                                        obj["file_id"] = fileId;
                                        removeFiles.append(obj);
                                    }
                                    m_client->sendTaskEdit(taskId, title, details, status, priority,
                                                           files, removeFiles);
                                    if (m_taskEditDialog) {
                                        m_taskEditDialog->accept();
                                    }
                                });
                    }
                    m_taskEditDialog->setTask(m_taskCache.value(id));
                    m_taskEditDialog->open();
                });
        connect(m_taskDetailDialog, &TaskDetailDialog::deleteRequested, this,
                [this](int id) {
                    if (!m_isAdmin) {
                        return;
                    }
                    const auto res = QMessageBox::question(this, "Delete Task",
                                                          "Delete this task?");
                    if (res == QMessageBox::Yes) {
                        if (m_taskDetailDialog) {
                            m_taskDetailDialog->close();
                        }
                        m_client->sendTaskDelete(id);
                    }
                });
    }
    m_taskDetailDialog->setTask(m_taskCache.value(id));
    m_taskDetailDialog->setAdminControlsEnabled(m_isAdmin);
    m_taskDetailDialog->open();
}

void MainWindow::onAttachClicked() {
    // Let the user attach images or files to the next chat message.
    const QStringList paths = QFileDialog::getOpenFileNames(
        this, "Select files to attach");
    if (paths.isEmpty()) {
        return;
    }
    QMimeDatabase mimeDb;
    for (const QString &path : paths) {
        QFileInfo info(path);
        if (!info.exists() || info.isDir()) {
            continue;
        }
        const QMimeType mime = mimeDb.mimeTypeForFile(info);
        ChatAttachment entry;
        entry.path = path;
        entry.fileName = info.fileName();
        entry.kind = mime.name().startsWith("image/") ? "image" : "attachment";
        m_pendingAttachments.push_back(entry);
        const QString label = QString("%1 (%2)")
                                  .arg(entry.fileName, entry.kind);
        m_chatAttachmentList->addItem(label);
    }
}

void MainWindow::onClearAttachmentsClicked() {
    // Clear any staged chat attachments.
    m_pendingAttachments.clear();
    m_chatAttachmentList->clear();
}

void MainWindow::onChatLinkClicked(const QUrl &url) {
    if (url.scheme() != "chatfile") {
        return;
    }
    const QString fileId = url.host();
    if (fileId.isEmpty()) {
        return;
    }
    const QUrlQuery query(url);
    const QString fileName = query.queryItemValue("name");
    const QString kind = query.queryItemValue("kind");
    const QString action = query.queryItemValue("action");
    if (fileName.isEmpty()) {
        return;
    }
    ChatFileRequest req;
    req.fileName = fileName;
    req.kind = kind;
    req.action = action;
    m_chatFileRequests.insert(fileId, req);
    m_client->requestChatFile(fileId, fileName);
}

void MainWindow::onSystemMessage(const QString &text) {
    // Render system events (join/leave).
    appendSystemLine(text);
}

void MainWindow::onChatMessage(const QString &user, const QString &text, const QString &timestamp,
                               const QJsonArray &files) {
    // Render user chat messages.
    appendUserLine(user, text, timestamp, files);
}

void MainWindow::onTaskList(const QJsonArray &tasks) {
    // Replace the task list from a server snapshot.
    m_taskCache.clear();
    for (const QJsonValue &val : tasks) {
        QJsonObject obj = val.toObject();
        const int id = obj.value("id").toInt();
        if (id > 0) {
            m_taskCache.insert(id, obj);
        }
    }
    rebuildTaskList();
}

void MainWindow::onTaskAdded(const QJsonObject &task) {
    const int id = task.value("id").toInt();
    if (id <= 0) {
        return;
    }
    m_taskCache.insert(id, task);
    rebuildTaskList();
}

void MainWindow::onTaskUpdated(const QJsonObject &task) {
    const int id = task.value("id").toInt();
    if (id <= 0) {
        return;
    }
    m_taskCache.insert(id, task);
    rebuildTaskList();
}

void MainWindow::onTaskDeleted(int id) {
    if (m_taskCache.remove(id) > 0) {
        rebuildTaskList();
    }
}

void MainWindow::onTaskFileReceived(const QString &fileId, const QString &fileName,
                                    const QByteArray &data) {
    Q_UNUSED(fileId);
    if (data.isEmpty()) {
        QMessageBox::warning(this, "Download", "File is empty");
        return;
    }
    const QString defaultName = fileName.isEmpty() ? "file.bin" : fileName;
    const QString path = QFileDialog::getSaveFileName(this, "Save File", defaultName);
    if (path.isEmpty()) {
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, "Download", "Unable to save file");
        return;
    }
    file.write(data);
    file.close();
    QMessageBox::information(this, "Download", "File saved");
}

void MainWindow::onChatFileReceived(const QString &fileId, const QString &fileName,
                                    const QString &kind, const QByteArray &data) {
    if (data.isEmpty()) {
        QMessageBox::warning(this, "Download", "File is empty");
        return;
    }
    const ChatFileRequest request = m_chatFileRequests.take(fileId);
    const QString effectiveName = request.fileName.isEmpty() ? fileName : request.fileName;
    const QString action = request.action.isEmpty() ? "download" : request.action;
    const QString effectiveKind = request.kind.isEmpty() ? kind : request.kind;

    if (effectiveKind == "image" && action == "preview") {
        showImagePreview(data, effectiveName);
        return;
    }

    const QString defaultName = effectiveName.isEmpty() ? "file.bin" : effectiveName;
    const QString path = QFileDialog::getSaveFileName(this, "Save File", defaultName);
    if (path.isEmpty()) {
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, "Download", "Unable to save file");
        return;
    }
    file.write(data);
    file.close();
    QMessageBox::information(this, "Download", "File saved");
}

void MainWindow::onConnectionState(bool connected) {
    // Update UI labels when connection changes.

    if (connected) {
        if (m_loginDialog) {
            m_loginDialog->setStatus("Connected to server");
            m_loginDialog->setLoginEnabled(true);
        }
    } else {
        if (m_loginDialog) {
            m_loginDialog->setStatus("Connecting to server");
            m_loginDialog->setLoginEnabled(false);
        }
        if (!m_inLoginFlow) {
            resetUiForLogout();
        }
    }
}

void MainWindow::onConnectionError(const QString &message) {
    // Notify the user about connection problems.
    QMessageBox::warning(this, "Connection Failed", message);
    if (m_loginDialog) {
        if (message.contains("timed out", Qt::CaseInsensitive)) {
            m_loginDialog->setStatus("Connection timed out");
            m_loginDialog->setError("Connection timed out");
        } else {
            m_loginDialog->setStatus("Unable to connect to server");
            m_loginDialog->setError("Unable to connect to server");
        }
    }
    if (!m_inLoginFlow) {
        resetUiForLogout();
    }
}

void MainWindow::onLoginResult(bool ok, const QString &message, const QString &nickname,
                               const QString &bio, bool mustChangePassword, const QString &role) {
    if (!m_loginDialog) {
        return;
    }
    if (!ok) {
        m_loginDialog->setError(message);
        return;
    }

    m_loginDialog->accept();
    m_userId = m_loginDialog->userId();
    m_nickname = nickname;
    m_bio = bio;
    m_role = role;
    m_mustChangePassword = mustChangePassword;
    m_inLoginFlow = false;
    m_isAdmin = (role == "admin");

    if (mustChangePassword) {
        showChangePasswordDialog(true);
    } else {
        setWorkspaceEnabled(true);
        m_logoutBtn->setEnabled(true);
        m_addTaskBtn->setVisible(m_isAdmin);
        show();
    }
}

void MainWindow::onProfileResult(bool ok, const QString &message, const QString &nickname,
                                 const QString &bio) {
    if (!ok) {
        QMessageBox::warning(this, "Profile", message);
        return;
    }
    m_nickname = nickname;
    m_bio = bio;
    if (m_profileDialog) {
        m_profileDialog->accept();
    }
    QMessageBox::information(this, "Profile", "Profile updated");
}

void MainWindow::onPasswordResult(bool ok, const QString &message, bool mustChangePassword) {
    if (!ok) {
        if (m_passwordDialog) {
            m_passwordDialog->setError(message);
        }
        return;
    }
    m_mustChangePassword = mustChangePassword;
    if (m_passwordDialog) {
        m_passwordDialog->accept();
    }
    if (!mustChangePassword) {
        setWorkspaceEnabled(true);
        m_logoutBtn->setEnabled(true);
        show();
    }
    QMessageBox::information(this, "Password", message);
}

void MainWindow::appendSystemLine(const QString &line) {
    // Render system messages with distinct styling.
    const QString safeLine = line.toHtmlEscaped();
    const QString safeTime = formatTimestamp(QDateTime::currentDateTimeUtc().toString(Qt::ISODate))
                                 .toHtmlEscaped();
    const QString html = QString(
        "<div style=\"color:#6b7280; font-style:italic;\">"
        "<span style=\"color:#9aa3b2; font-size:11px; margin-right:8px;\">[%1]</span>"
        "<span style=\"font-weight:600;\">System</span>: %2"
        "</div>").arg(safeTime, safeLine);
    QTextCursor cursor = m_chatView->textCursor();
    cursor.movePosition(QTextCursor::End);
    cursor.insertHtml(html);
    cursor.insertBlock();
    m_chatView->setTextCursor(cursor);
}

void MainWindow::appendUserLine(const QString &user, const QString &message,
                                const QString &timestamp, const QJsonArray &files) {
    // Render user messages with username + body styling.
    const QString safeUser = user.toHtmlEscaped();
    const QString safeMessage = message.toHtmlEscaped();
    const QString safeTime = formatTimestamp(timestamp).toHtmlEscaped();
    const QString fileHtml = renderChatFiles(files);
    const QString html = QString(
        "<div>"
        "<span style=\"color:#9aa3b2; font-size:11px; margin-right:8px;\">[%1]</span>"
        "<span style=\"color:#1f4acc; font-weight:700;\">%2</span>"
        "<span style=\"color:#9aa3b2;\">:</span> "
        "<span style=\"color:#1f2937;\">%3</span>"
        "%4"
        "</div>").arg(safeTime, safeUser)
                  .arg(safeMessage, fileHtml);
    QTextCursor cursor = m_chatView->textCursor();
    cursor.movePosition(QTextCursor::End);
    cursor.insertHtml(html);
    cursor.insertBlock();
    m_chatView->setTextCursor(cursor);
}

QString MainWindow::formatTimestamp(const QString &timestamp) const {
    // Format timestamps to local HH:mm.
    if (timestamp.trimmed().isEmpty()) {
        return QTime::currentTime().toString("HH:mm");
    }
    QDateTime dt = QDateTime::fromString(timestamp, Qt::ISODate);
    if (!dt.isValid()) {
        return QTime::currentTime().toString("HH:mm");
    }
    const QDateTime local = dt.toLocalTime();
    const QDate today = QDate::currentDate();
    if (local.date() == today) {
        return local.time().toString("HH:mm");
    }
    return local.toString("yyyy-MM-dd HH:mm");
}

QString MainWindow::renderChatFiles(const QJsonArray &files) const {
    // Render attachment links for chat messages.
    if (files.isEmpty()) {
        return QString();
    }
    QStringList rows;
    for (const QJsonValue &val : files) {
        const QJsonObject obj = val.toObject();
        const QString fileId = obj.value("file_id").toString();
        const QString fileName = obj.value("file_name").toString();
        const QString kind = obj.value("kind").toString();
        if (fileId.isEmpty() || fileName.isEmpty()) {
            continue;
        }
        const QString safeName = fileName.toHtmlEscaped();
        QUrl downloadUrl;
        downloadUrl.setScheme("chatfile");
        downloadUrl.setHost(fileId);
        QUrlQuery query;
        query.addQueryItem("name", fileName);
        query.addQueryItem("kind", kind);
        query.addQueryItem("action", "download");
        downloadUrl.setQuery(query);

        QUrl previewUrl;
        previewUrl.setScheme("chatfile");
        previewUrl.setHost(fileId);
        QUrlQuery previewQuery;
        previewQuery.addQueryItem("name", fileName);
        previewQuery.addQueryItem("kind", kind);
        previewQuery.addQueryItem("action", "preview");
        previewUrl.setQuery(previewQuery);

        QString row = QString(
            "<div style=\"margin-left:16px;\">"
            "<span style=\"color:#6b7280;\">%1</span> "
            "<a href=\"%2\" style=\"color:#2563eb; text-decoration:none;\">Download</a>"
            "</div>")
            .arg(safeName, downloadUrl.toString());

        if (kind == "image") {
            row = QString(
                "<div style=\"margin-left:16px;\">"
                "<span style=\"color:#6b7280;\">%1</span> "
                "<a href=\"%2\" style=\"color:#2563eb; text-decoration:none;\">Preview</a>"
                "<span style=\"color:#9aa3b2;\"> | </span>"
                "<a href=\"%3\" style=\"color:#2563eb; text-decoration:none;\">Download</a>"
                "</div>")
                .arg(safeName, previewUrl.toString(), downloadUrl.toString());
        }
        rows.append(row);
    }
    if (rows.isEmpty()) {
        return QString();
    }
    return QString("<div style=\"margin-top:4px;\">%1</div>").arg(rows.join(""));
}

void MainWindow::showImagePreview(const QByteArray &data, const QString &fileName) {
    // Display an inline preview dialog for images.
    QBuffer buffer;
    buffer.setData(data);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader;
    reader.setDecideFormatFromContent(true);
    reader.setDevice(&buffer);
    const QImage image = reader.read();
    if (image.isNull()) {
        QMessageBox::warning(this, "Preview", "Unable to load image");
        return;
    }

    auto *dialog = new QDialog(this);
    dialog->setWindowTitle(fileName.isEmpty() ? "Image Preview" : fileName);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->resize(520, 420);

    auto *layout = new QVBoxLayout(dialog);
    auto *label = new QLabel(dialog);
    label->setAlignment(Qt::AlignCenter);
    QPixmap pixmap = QPixmap::fromImage(image);
    label->setPixmap(pixmap.scaled(dialog->size() * 0.9, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    layout->addWidget(label, 1);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Close, dialog);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, dialog, [this, data, fileName]() {
        const QString defaultName = fileName.isEmpty() ? "image.png" : fileName;
        const QString path = QFileDialog::getSaveFileName(this, "Save Image", defaultName);
        if (path.isEmpty()) {
            return;
        }
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly)) {
            QMessageBox::warning(this, "Download", "Unable to save file");
            return;
        }
        file.write(data);
        file.close();
        QMessageBox::information(this, "Download", "File saved");
    });
    connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
    dialog->show();
}

void MainWindow::showLoginDialog() {
    // Prompt the user to login.
    if (!m_loginDialog) {
        m_loginDialog = new LoginDialog(this);
        connect(m_loginDialog, &LoginDialog::loginRequested, this, [this](const QString &userId,
                                                                          const QString &password) {
            if (userId.isEmpty() || password.isEmpty()) {
                m_loginDialog->setError("User ID and password required");
                return;
            }
            m_loginDialog->setError("");
            m_client->login(userId, password);
        });
        connect(m_loginDialog, &LoginDialog::exitRequested, this, []() {
            QApplication::quit();
        });
    }
    m_loginDialog->clearFields();
    m_loginDialog->setError("");
    m_loginDialog->setLoginEnabled(m_client->state() == QAbstractSocket::ConnectedState);
    m_loginDialog->setStatus(m_client->state() == QAbstractSocket::ConnectedState
                                  ? "Connected to server"
                                  : "Connecting to server");
    m_loginDialog->open();
}

void MainWindow::resetUiForLogout() {
    hide();
    m_inLoginFlow = true;
    m_userId.clear();
    m_nickname.clear();
    m_bio.clear();
    m_role.clear();
    m_isAdmin = false;
    m_mustChangePassword = true;
    setWorkspaceEnabled(false);
    m_logoutBtn->setEnabled(false);
    m_addTaskBtn->setVisible(false);
    m_chatView->clear();
    m_taskList->clear();
    m_taskCache.clear();
    m_chatInput->clear();
    m_chatAttachmentList->clear();
    m_pendingAttachments.clear();
    m_chatFileRequests.clear();
    if (m_profileDialog) {
        m_profileDialog->close();
    }
    if (m_passwordDialog) {
        m_passwordDialog->close();
    }
    if (m_taskCreateDialog) {
        m_taskCreateDialog->close();
    }
    if (m_taskDetailDialog) {
        m_taskDetailDialog->close();
    }
    if (m_taskEditDialog) {
        m_taskEditDialog->close();
    }
    if (m_loginDialog) {
        m_loginDialog->clearFields();
        m_loginDialog->setLoginEnabled(false);
    }
    const QJsonObject config = Config::loadJson("config/client.json");
    const QString host = Config::getString(config, "host", "127.0.0.1");
    const int port = Config::getInt(config, "port", 45454);
    m_client->reconnectToHost(host, static_cast<quint16>(port));
    showLoginDialog();
}

void MainWindow::showProfileDialog() {
    // Open profile dialog for editing nickname and bio.
    if (m_userId.isEmpty() || m_mustChangePassword) {
        return;
    }
    if (!m_profileDialog) {
        m_profileDialog = new ProfileDialog(this);
        connect(m_profileDialog, &ProfileDialog::profileSaveRequested, this,
                [this](const QString &nickname, const QString &bio) {
                    m_client->sendProfileUpdate(nickname, bio);
                });
        connect(m_profileDialog, &ProfileDialog::changePasswordRequested, this,
                [this]() {
                    if (m_profileDialog) {
                        m_profileDialog->close();
                    }
                    showChangePasswordDialog(false);
                });
    }
    m_profileDialog->setProfile(m_nickname, m_bio);
    m_profileDialog->open();
}

void MainWindow::showChangePasswordDialog(bool force) {
    // Prompt for password change (required on first login).
    if (!m_passwordDialog) {
        m_passwordDialog = new ChangePasswordDialog(this);
        connect(m_passwordDialog, &ChangePasswordDialog::passwordChangeRequested, this,
                [this](const QString &oldPassword, const QString &newPassword,
                       const QString &confirmPassword) {
                    if (newPassword != confirmPassword) {
                        m_passwordDialog->setError("Passwords do not match");
                        return;
                    }
                    if (!Auth::isPasswordValid(newPassword)) {
                        m_passwordDialog->setError("Password must be 8-16 chars with uppercase, lowercase and digit");
                        return;
                    }
                    m_passwordDialog->setError("");
                    m_client->sendPasswordChange(oldPassword, newPassword);
                });
    }
    if (force) {
        m_passwordDialog->setWindowTitle("Change Password (Required)");
    } else {
        m_passwordDialog->setWindowTitle("Change Password");
    }
    m_passwordDialog->setError("");
    m_passwordDialog->open();
}

void MainWindow::setWorkspaceEnabled(bool enabled) {
    // Enable or disable chat/task area based on auth state.
    m_chatInput->setEnabled(enabled);
    m_sendBtn->setEnabled(enabled);
    m_attachBtn->setEnabled(enabled);
    m_clearAttachmentsBtn->setEnabled(enabled);
    m_chatAttachmentList->setEnabled(enabled);
    m_taskList->setEnabled(enabled);
    m_addTaskBtn->setEnabled(enabled);
    m_profileBtn->setEnabled(enabled);
}

void MainWindow::addOrUpdateTaskItem(int id, const QString &title, const QString &status,
                                     int priority) {
    // Insert or update a task item.
    QListWidgetItem *item = findTaskItem(id);
    if (!item) {
        item = new QListWidgetItem(m_taskList);
        item->setData(Qt::UserRole, id);
    }
    item->setData(Qt::UserRole + 1, status);
    item->setData(Qt::UserRole + 2, title);
    item->setData(Qt::UserRole + 3, priority);
    item->setText(renderTaskText(title, status, priority));
}

QListWidgetItem *MainWindow::findTaskItem(int id) const {
    // Find a task item by id.
    for (int i = 0; i < m_taskList->count(); ++i) {
        QListWidgetItem *item = m_taskList->item(i);
        if (item->data(Qt::UserRole).toInt() == id) {
            return item;
        }
    }
    return nullptr;
}

QString MainWindow::renderTaskText(const QString &title, const QString &status,
                                   int priority) const {
    // Unified rendering for list items.
    return QString("%1 | %2 | P%3").arg(title, status).arg(priority);
}

void MainWindow::rebuildTaskList() {
    m_taskList->clear();
    QList<int> ids = m_taskCache.keys();
    std::sort(ids.begin(), ids.end(), [this](int left, int right) {
        const QJsonObject a = m_taskCache.value(left);
        const QJsonObject b = m_taskCache.value(right);
        const QString statusA = a.value("status").toString();
        const QString statusB = b.value("status").toString();
        const int rankA = statusA == "inprogress" ? 0 : (statusA == "todo" ? 1 : 2);
        const int rankB = statusB == "inprogress" ? 0 : (statusB == "todo" ? 1 : 2);
        if (rankA != rankB) {
            return rankA < rankB;
        }
        const int prioA = a.value("priority").toInt();
        const int prioB = b.value("priority").toInt();
        if (prioA != prioB) {
            return prioA > prioB;
        }
        return left < right;
    });

    for (int id : ids) {
        const QJsonObject task = m_taskCache.value(id);
        addOrUpdateTaskItem(
            id,
            task.value("title").toString(),
            task.value("status").toString(),
            task.value("priority").toInt()
        );
    }
}
