#include "master_password/entry_credential_store.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include "master_password/master_password_store.h"

namespace passvault::master_password {

namespace {

// Versioned prefix inside the protected payload; anything else is rejected.
constexpr char kMagic[] = "PVENTRY1";
constexpr int kMagicSize = sizeof(kMagic) - 1;

}  // namespace

EntryCredentialStore::EntryCredentialStore(QString file_path)
    : file_path_(std::move(file_path)) {}

bool EntryCredentialStore::Exists() const { return QFile::exists(file_path_); }

bool EntryCredentialStore::Save(const crypto::SecureBytes& master_password) const {
    if (master_password.empty()) return false;
    QByteArray plain(kMagic, kMagicSize);
    plain.append(reinterpret_cast<const char*>(master_password.data()),
                 static_cast<qsizetype>(master_password.size()));
    auto blob = MasterPasswordStore::Protect(plain);
    plain.fill('\0');
    if (!blob) return false;
    const QDir parent = QFileInfo(file_path_).dir();
    if (!parent.exists() && !parent.mkpath(QStringLiteral("."))) return false;
    QSaveFile out(file_path_);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    if (out.write(*blob) != blob->size()) {
        out.cancelWriting();
        return false;
    }
    return out.commit();
}

std::optional<crypto::SecureBytes> EntryCredentialStore::Load() const {
    QFile file(file_path_);
    if (!file.open(QIODevice::ReadOnly)) return std::nullopt;
    const QByteArray blob = file.readAll();
    file.close();
    auto plain = MasterPasswordStore::Unprotect(blob);
    if (!plain) return std::nullopt;
    std::optional<crypto::SecureBytes> result;
    if (plain->size() > kMagicSize && plain->startsWith(QByteArray(kMagic, kMagicSize))) {
        result.emplace(
            reinterpret_cast<const std::uint8_t*>(plain->constData()) + kMagicSize,
            static_cast<std::size_t>(plain->size() - kMagicSize));
    }
    plain->fill('\0');
    return result;
}

bool EntryCredentialStore::Clear() const {
    if (!QFile::exists(file_path_)) return true;
    return QFile::remove(file_path_);
}

}  // namespace passvault::master_password
