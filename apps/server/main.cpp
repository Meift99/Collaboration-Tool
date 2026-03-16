#include <QCoreApplication>

#include "server/Logger.h"
#include "server/Server.h"
#include "shared/Config.h"

int main(int argc, char *argv[]) {
    // Application entrypoint for the TCP server.
    QCoreApplication app(argc, argv);

    // Load runtime configuration (port and log path).
    const QJsonObject config = Config::loadJson("config/server.json");
    const QString logPath = Config::getString(config, "log_path", "server.log");
    const QString dbPath = Config::getString(config, "db_path", "data/users.db");
    const QString taskDbPath = Config::getString(config, "task_db_path", "data/tasks.db");
    const QString uploadsPath = Config::getString(config, "uploads_path", "data/uploads");
    const QString certPath = Config::getString(config, "cert_path", "");
    const QString keyPath = Config::getString(config, "key_path", "");
    const QString caPath = Config::getString(config, "ca_path", "");
    const bool verifyPeer = config.value("verify_peer").toBool(false);
    Logger::instance().init(logPath);

    // Start listening for client connections.
    Server server;
    TlsConfig tls;
    tls.enabled = true;
    tls.certPath = certPath;
    tls.keyPath = keyPath;
    tls.caPath = caPath;
    tls.verifyPeer = verifyPeer;
    server.setTlsConfig(tls);
    server.setUploadsPath(uploadsPath);
    if (!server.initUserStore(dbPath)) {
        Logger::instance().info("Failed to load user store");
        return 1;
    }
    if (!server.initTaskStore(taskDbPath)) {
        Logger::instance().info("Failed to load task store");
        return 1;
    }
    if (!server.initChatStore(taskDbPath)) {
        Logger::instance().info("Failed to load chat store");
        return 1;
    }
    const quint16 port = static_cast<quint16>(Config::getInt(config, "port", 45454));
    if (!server.start(port)) {
        Logger::instance().info("Failed to start server");
        return 1;
    }

    // Ensure shutdown is logged.
    QObject::connect(&app, &QCoreApplication::aboutToQuit, []() {
        Logger::instance().info("Server shutting down");
    });

    // Run the Qt event loop.
    return app.exec();
}
