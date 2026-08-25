#ifndef STORAGE_H
#define STORAGE_H

#include <mysql.h>
#include <string>

namespace Storage {
    MYSQL* getConnection(bool select_db = true);
    void closeConnection(MYSQL* conn);
    void initDb();
    std::string escapeString(MYSQL* conn, const std::string& str);
}

#endif // STORAGE_H

