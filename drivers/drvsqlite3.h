#ifndef DRVSQLITE3_H
#define DRVSQLITE3_H

#include <iostream>
#include <algorithm>
#include <cassert>
#include <filesystem>
#include <iterator>
#include <string>
#include <vector>

#include <sqlite3.h>

// #define VK_MAX_DRV_ERR 64
constexpr size_t  VK_MAX_DRV_ERR = 64;

// namespace ns_DrvSQLITE3 {

using std::string;

enum class vkDbConnMode {KeepAlive, KeepClosed};

class DrvSQLITE3
{
private:
    sqlite3* m_db;
    vkDbConnMode m_connMode{vkDbConnMode::KeepAlive};
    // string m_lastError;
    char m_lastError[VK_MAX_DRV_ERR];

public:
    // default construclor establish connection to first <DB>.sqlite at ./data folder
    DrvSQLITE3() = default;
    // DrvSQLITE3(const char* filename);

    DrvSQLITE3(const DrvSQLITE3&) = delete;
    DrvSQLITE3& operator=(const DrvSQLITE3&) = delete;

    DrvSQLITE3(DrvSQLITE3&&) = delete;
    DrvSQLITE3& operator=(DrvSQLITE3&&) = delete;

    ~DrvSQLITE3() noexcept {
        std::cout << "DrvSQLITE3::DEstructor=" << &m_db  << "\n";
        if (m_lastError) {
            sqlite3_free(m_lastError);
            // delete m_lastError; ???
        }
        if (m_db) sqlite3_close(m_db);
    }

    sqlite3* get() const { return m_db; }

    bool connect (const char* path = nullptr);

    // int setDb(const char* path);
    bool exec(string& jsdata, const string& sql);
    bool query(string& jsdata, const string& sql, const std::vector<std::string>& args = std::vector<std::string>());
    // bool select(const string& sql, string& rowset);
    const string lastError() const { return m_lastError; }
};

// }

#endif // DRVSQLITE3_H
