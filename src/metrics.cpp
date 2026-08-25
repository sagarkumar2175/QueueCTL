#include "metrics.h"
#include "storage.h"
#include <iostream>
#include <vector>

namespace MetricsManager {

    Metrics getMetrics() {
        Metrics m;
        MYSQL* conn = Storage::getConnection();
        try {
            std::vector<std::string> statuses = {"PENDING", "RUNNING", "RETRY", "SUCCESS", "FAILED"};
            for (const auto& status : statuses) {
                std::string query = "SELECT COUNT(*) FROM jobs WHERE status = '" + status + "'";
                if (mysql_query(conn, query.c_str()) == 0) {
                    MYSQL_RES* res = mysql_store_result(conn);
                    if (res) {
                        MYSQL_ROW row = mysql_fetch_row(res);
                        int count = row && row[0] ? std::atoi(row[0]) : 0;
                        if (status == "PENDING") m.pending = count;
                        else if (status == "RUNNING") m.running = count;
                        else if (status == "RETRY") m.retry = count;
                        else if (status == "SUCCESS") m.success = count;
                        else if (status == "FAILED") m.failed = count;
                        mysql_free_result(res);
                    }
                }
            }

            std::string dlq_query = "SELECT COUNT(*) FROM dlq";
            if (mysql_query(conn, dlq_query.c_str()) == 0) {
                MYSQL_RES* res = mysql_store_result(conn);
                if (res) {
                    MYSQL_ROW row = mysql_fetch_row(res);
                    m.dlq = row && row[0] ? std::atoi(row[0]) : 0;
                    mysql_free_result(res);
                }
            }

            Storage::closeConnection(conn);
        } catch (...) {
            Storage::closeConnection(conn);
        }
        return m;
    }
}

