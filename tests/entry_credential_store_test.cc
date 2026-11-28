#include <gtest/gtest.h>

#include <QFile>
#include <QTemporaryDir>

#include "crypto/secure_bytes.h"
#include "master_password/entry_credential_store.h"

namespace {

using passvault::crypto::SecureBytes;
using passvault::master_password::EntryCredentialStore;

SecureBytes Bytes(const char* text) {
    SecureBytes bytes;
    bytes.AssignFromString(text);
    return bytes;
}

TEST(EntryCredentialStoreTest, SaveLoadAndClearRoundTrip) {
#ifndef _WIN32
    GTEST_SKIP() << "DPAPI is Windows-only";
#endif
    QTemporaryDir dir;
    EntryCredentialStore store(dir.filePath("nested/entry_unlock.dat"));
    EXPECT_FALSE(store.Exists());
    EXPECT_FALSE(store.Load().has_value());
    ASSERT_TRUE(store.Save(Bytes("isolated-master-123")));
    EXPECT_TRUE(store.Exists());
    QFile raw(store.file_path());
    ASSERT_TRUE(raw.open(QIODevice::ReadOnly));
    EXPECT_FALSE(raw.readAll().contains("isolated-master-123"));
    raw.close();
    const auto loaded = store.Load();
    ASSERT_TRUE(loaded.has_value());
    EXPECT_TRUE(*loaded == Bytes("isolated-master-123"));
    EXPECT_TRUE(store.Clear());
    EXPECT_FALSE(store.Exists());
    EXPECT_TRUE(store.Clear());
}

TEST(EntryCredentialStoreTest, RejectsEmptyPasswordAndForeignBlob) {
    QTemporaryDir dir;
    EntryCredentialStore store(dir.filePath("entry_unlock.dat"));
    EXPECT_FALSE(store.Save(SecureBytes()));
    QFile file(store.file_path());
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write("not-a-dpapi-blob");
    file.close();
    EXPECT_FALSE(store.Load().has_value());
}

}  // namespace
