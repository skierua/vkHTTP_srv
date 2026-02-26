#include "drvsqlite3.h"


/*DrvSQLITE3::DrvSQLITE3()
{
    std::string path = "./data";
    std::string filename;

    auto folderIterator = std::filesystem::directory_iterator(path);
    if (folderIterator == std::filesystem::directory_iterator()) {
        // TODO error
    }
    // try {
    for (const auto& entry : folderIterator) {
        // entry.path() gives the full path
        // .filename() gives just the file name
        if (entry.path().extension() == ".sqlite") {
            // std::cout << entry.path() << std::endl;
            filename = entry.path();
            break;
        }
        // std::cout << entry.path().filename() << std::endl;
    }
    // } catch (const std::filesystem::filesystem_error& e) {
    //     std::cerr << "Error: " << e.what() << std::endl;
    // }

    if (!filename.empty()) sqlite3_open(filename.c_str(), &m_db);

}

DrvSQLITE3::DrvSQLITE3(const char *filename)
{
    if (!std::filesystem::exists(filename)) return;
    sqlite3_open(filename, &m_db);
    std::cout << "DrvSQLITE3::constructor=" << &m_db  << "\n";
} */

bool DrvSQLITE3::connect(const char *path)
{
    std::string filename;

    if (path == nullptr) {

        std::string folderPath = "./data";
        auto folderIterator = std::filesystem::directory_iterator(folderPath);
        if (folderIterator != std::filesystem::directory_iterator()) {
            for (const auto& entry : folderIterator) {
                // entry.path() gives the full path
                // .filename() gives just the file name
                if (entry.path().extension() == ".sqlite") {
                    // std::cout << "DrvSQLITE3::connect " << entry.path() << std::endl;
                    filename = entry.path();
                    break;
                }
                // std::cout << entry.path().filename() << std::endl;
            }
        } else {
            // TODO error
            return false;
        }
        // try {

    }
    if (!filename.empty()) {
        auto ok = sqlite3_open(filename.c_str(), &m_db);
        // std::cout << "DrvSQLITE3::connect " << filename << " ok=" << ok << " ==0?" << (ok == 0) << std::endl;
        if ( ok == 0)
            return true;
    }
    return false;
}

bool DrvSQLITE3::exec(string& jsdata, const string& sql){
    jsdata.erase();
    jsdata = "[";

    char* err;
    auto ok = sqlite3_exec(m_db,
                            sql.c_str(),
                            [](void* data, int argc, char** argv, char** azColName) -> int {
                                auto* rowset = static_cast<std::string*>(data);
                                string row{"{"};
                                // row = std::string("{");
                                for (int i = 0; i < argc; i++) {
                                    if (row.size() > 1) row += std::string(",");
                                    row += std::string("\"")
                                           + azColName[i]  //std::to_string(i)
                                           + "\":\""
                                           + (argv[i] ? argv[i] : "NULL")
                                           + "\"";
                                    // std::cout << azColName[i] << ": " << (argv[i] ? argv[i] : "NULL") << "\n";
                                }
                                row += std::string("}");
                                if (row.size() > 2){
                                    if (rowset->size() > 1) *rowset += std::string(",");
                                    std::copy(row.begin(), row.end(), std::back_inserter(*rowset));
                                    // *rowset += row;
                                }

                                return 0;
                            },
                            &jsdata,
                            &err);
    // &messaggeError);
    if (ok != SQLITE_OK) {
        std::cerr << "Error SELECT Table: " << m_lastError << std::endl;
        // sqlite3_free(m_lastError);
        std::memset(m_lastError, '\0', VK_MAX_DRV_ERR);
        std::memcpy(m_lastError, err, std::min(sizeof(*err), static_cast<size_t>(VK_MAX_DRV_ERR-1)));
        std::cerr << "Preparation failed: " << m_lastError << std::endl;
        sqlite3_free(err);
        jsdata += "]";
        return false;
    }
    jsdata += "]";

    return true;

}

bool DrvSQLITE3::query(string& jsdata, const string& sql, const std::vector<std::string>& args){

    // std::cout << "DrvSQLITE3::query args=" << &args << "\n";
    // for (auto& v: args) std::cout << "DrvSQLITE3::query v=" << v << "\n";
    sqlite3_stmt* stmt; // This represents our compiled SQL statement

    // if (sqlite3_open("example.db", &DB) != SQLITE_OK) {
    //     return 1;
    // }

    // // 1. The SQL Template (using ? as placeholders)
    // std::string sql = "select * from item;";
    // std::string sql = "select pkey, itemchar, itemname from item where pkey = ? ;";

    // 2. Prepare the statement (compiles the SQL)
    auto res = sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, NULL);
    if ( res != SQLITE_OK) {
        auto err = sqlite3_errmsg(m_db);
        std::memset(m_lastError, '\0', VK_MAX_DRV_ERR);
        std::memcpy(m_lastError, err, std::min(std::strlen(err), static_cast<size_t>(VK_MAX_DRV_ERR-1)));
        std::cerr << "Preparation failed: " << m_lastError << std::endl;
        jsdata = "[{\"errid\":\"" + std::to_string(res) + "\", \"errnote\": \""+ m_lastError +"\"}]";

        return false;
    }

    auto paramCount = sqlite3_bind_parameter_count(stmt);
    for (auto i{0}; i < paramCount && i < args.size(); ++i)
        sqlite3_bind_text(stmt, i+1, args[i].c_str(), -1, SQLITE_STATIC);

    const unsigned char* cell;

    res = sqlite3_step(stmt);

    if (res == SQLITE_ROW){
        auto colCount = sqlite3_column_count(stmt);
        jsdata = "[";
        if (colCount > 0) {
            std::vector<std::string> colName(colCount);
            // std::array<std::string, colCount> colName;
            const char* pname;
            for (auto i{0}; i < colCount; ++i) {
                assert((void("Unsupported column type"), sqlite3_column_type(stmt, i) != SQLITE_BLOB));
                pname = sqlite3_column_name(stmt, i);
                colName.at(i) = pname ? pname : std::to_string(i);
            }
            while (res == SQLITE_ROW) {

                // int id = sqlite3_column_int(stmt, 0);
                // double score = sqlite3_column_double(stmt, 2);
                jsdata += jsdata.size() > 1 ? ", {" : "{";
                for (auto i{0}; i < colCount; ++i) {
                    cell = sqlite3_column_text(stmt, i);
                    // std::string id = cell ? reinterpret_cast<const char*>(cell) : "NULL";
                    if (i != 0) jsdata += ", ";
                    jsdata += "\"" + colName.at(i) + "\":\"" +  (cell ? reinterpret_cast<const char*>(cell) : "NULL") + "\"";

                }
                jsdata += "}";
                res = sqlite3_step(stmt);
            }

        }
        jsdata +="]";
        // std::cout << "DrvSQLITE3::query jsdata=" << jsdata << "\n";
    }

         // if(cell) delete cell;
    sqlite3_finalize(stmt);
    // sqlite3_close(m_db);

    if ( res == SQLITE_DONE) {
        return true;
        //     std::memcpy(m_lastError, e, sizeof(*e));
        //     std::cerr << "Execution failed: " << m_lastError << std::endl;
    } else {
        auto err = sqlite3_errmsg(m_db);
        std::memset(m_lastError, '\0', VK_MAX_DRV_ERR);
        std::memcpy(m_lastError, err, std::min(std::strlen(err), static_cast<size_t>(VK_MAX_DRV_ERR-1)));
        std::cerr << "Preparation failed: " << m_lastError << std::endl;
        jsdata = "[{\"errid\":\"" + std::to_string(res) + "\", \"errnote\": \""+ m_lastError +"\"}]";

        return false;
    }
    return false;
}

/* bool DrvSQLITE3::select(const string &sql, string &jsdata)
{
    jsdata.erase();
    jsdata = "[";

    // char* messaggeError;
    auto ook = sqlite3_exec(m_db,
                       sql.c_str(),
                       [](void* data, int argc, char** argv, char** azColName) -> int {
        auto* rowset = static_cast<std::string*>(data);
        string row{"{"};
        // row = std::string("{");
                        for (int i = 0; i < argc; i++) {
                                if (row.size() > 1) row += std::string(",");
                            row += std::string("\"")
                                    + azColName[i]  //std::to_string(i)
                                    + "\":\""
                                    + (argv[i] ? argv[i] : "NULL")
                                    + "\"";
                            // std::cout << azColName[i] << ": " << (argv[i] ? argv[i] : "NULL") << "\n";
                        }
                        row += std::string("}");
                        if (row.size() > 2){
                            if (rowset->size() > 1) *rowset += std::string(",");
                            std::copy(row.begin(), row.end(), std::back_inserter(*rowset));
                            // *rowset += row;
                        }

                        return 0;
                       },
                       &jsdata,
                       &m_lastError);
                       // &messaggeError);
    if (ook != SQLITE_OK) {
        std::cerr << "Error SELECT Table: " << m_lastError << std::endl;
        // sqlite3_free(m_lastError);
        jsdata += "]";
        return false;
    }
    jsdata += "]";

    return true;
}
*/
