#pragma once

#include <QString>

struct TlsConfig {
    bool enabled = false;
    QString certPath;
    QString keyPath;
    QString caPath;
    bool verifyPeer = false;
};
