#pragma once

#include "AchievementRepository.h"
#include "sqlite3.h"

namespace achievements::sqlite {

using Connection = std::unique_ptr<sqlite3, decltype(&sqlite3_close)>;

[[noreturn]] inline void Fail(sqlite3* db, int result) {
    throw AchievementStorageError(result, std::string("SQLite (достижения): ") + sqlite3_errmsg(db));
}

inline Connection Open(const std::string& path) {
    sqlite3* handle = nullptr;
    const int result = sqlite3_open_v2(path.c_str(), &handle, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
    Connection connection(handle, sqlite3_close);
    if (result != SQLITE_OK) Fail(handle, result);
    return connection;
}

inline void Execute(sqlite3* db, const char* sql) {
    const int result = sqlite3_exec(db, sql, nullptr, nullptr, nullptr);
    if (result != SQLITE_OK) Fail(db, result);
}

class Transaction {
public:
    Transaction(sqlite3* db, const char* begin) : db(db) { Execute(db, begin); }
    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;
    ~Transaction() {
        if (!committed) sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr);
    }

    void Commit() {
        Execute(db, "COMMIT");
        committed = true;
    }

private:
    sqlite3* db;
    bool committed = false;
};

class Statement {
public:
    Statement(sqlite3* db, const char* sql) : db(db) {
        sqlite3_stmt* prepared = nullptr;
        const int result = sqlite3_prepare_v2(db, sql, -1, &prepared, nullptr);
        statement.reset(prepared);
        Check(result);
    }

    void Bind(int index, const std::string& value) {
        Check(sqlite3_bind_text(statement.get(), index, value.c_str(), -1, SQLITE_TRANSIENT));
    }
    void Bind(int index, std::int64_t value) {
        Check(sqlite3_bind_int64(statement.get(), index, value));
    }
    bool Step() {
        const int result = sqlite3_step(statement.get());
        if (result != SQLITE_ROW && result != SQLITE_DONE) Fail(db, result);
        return result == SQLITE_ROW;
    }
    std::int64_t Integer(int column) const { return sqlite3_column_int64(statement.get(), column); }
    std::string Text(int column) const {
        const auto* value = sqlite3_column_text(statement.get(), column);
        if (!value) Fail(db, sqlite3_errcode(db));
        return reinterpret_cast<const char*>(value);
    }

private:
    void Check(int result) const {
        if (result != SQLITE_OK) Fail(db, result);
    }

    sqlite3* db;
    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> statement{nullptr, sqlite3_finalize};
};

}
