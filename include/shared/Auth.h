#pragma once

#include <QCryptographicHash>
#include <QRegularExpression>
#include <QString>

namespace Auth {

// Hash a password with SHA-256 for storage.
inline QString hashPassword(const QString &password) {
    const QByteArray data = password.toUtf8();
    return QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
}

// Validate password policy: 8-16 chars, uppercase + lowercase + digit.
inline bool isPasswordValid(const QString &password) {
    if (password.size() < 8 || password.size() > 16) {
        return false;
    }
    const QRegularExpression upper("[A-Z]");
    const QRegularExpression lower("[a-z]");
    const QRegularExpression digit("[0-9]");
    return upper.match(password).hasMatch() && lower.match(password).hasMatch() &&
           digit.match(password).hasMatch();
}

} // namespace Auth
