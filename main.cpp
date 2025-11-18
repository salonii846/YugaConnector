#include "src/YugaConnector.h"
#include <iostream>
#include <cstdlib>
#include <string> 
#include <Poco/Data/PostgreSQL/Connector.h> 

int main(int argc, char** argv) {
    // Register the PostgreSQL driver with Poco Data
    Poco::Data::PostgreSQL::Connector::registerConnector(); 
    
    std::string conn;
    if (argc > 1) {
        conn = argv[1];
    }
    else if (const char* e = std::getenv("YUGA_CONN")) {
        conn = e;
    }
    else {
        std::cerr << "Usage: " << argv[0] << " <connection-string> or set YUGA_CONN env var\n";
        return 1;
    }

    try {
        YugaConnector connector;
        connector.connect(conn);

        // Example: create table, insert and select
        connector.execute("DROP TABLE IF EXISTS yuga_test;"); // Clean up for repeated runs
        connector.execute("CREATE TABLE yuga_test (id SERIAL PRIMARY KEY, msg TEXT);");
        connector.execute("INSERT INTO yuga_test (msg) VALUES ('hello from YugaConnector');");

        auto rows = connector.select("SELECT id, msg FROM yuga_test LIMIT 10;");
        for (auto &r : rows) {
            for (size_t i = 0; i < r.size(); ++i) {
                std::cout << r[i];
                if (i + 1 < r.size()) std::cout << " | ";
            }
            std::cout << "\n";
        }

        connector.disconnect();
    } catch (const std::exception& ex) {
        std::cerr << "Exception: " << ex.what() << std::endl;
        return 2;
    }

    return 0;
}