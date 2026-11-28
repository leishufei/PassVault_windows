#pragma once

#include <QString>

#include <optional>

#include "crypto/secure_bytes.h"

namespace passvault::master_password {

// Keeps the master password protected by Windows DPAPI so the vault can open
// at startup without asking for it ("启动时需要主密码" turned off). DPAPI binds
// the blob to the current Windows user: another account, another machine or a
// copied file cannot decrypt it, but anyone signed in as this user can.
class EntryCredentialStore {
 public:
    explicit EntryCredentialStore(QString file_path);

    const QString& file_path() const { return file_path_; }

    bool Exists() const;
    bool Save(const crypto::SecureBytes& master_password) const;
    std::optional<crypto::SecureBytes> Load() const;
    // Removes the stored credential; true when nothing is left on disk.
    bool Clear() const;

 private:
    QString file_path_;
};

}  // namespace passvault::master_password
