#include "YugaConnector.h"

// --- Poco and Standard Library Headers ---
// Standard C++ Headers
#include <iostream>
#include <cctype> // for std::isspace
#include <utility> // for std::move
// <string> and <vector> are now correctly included via YugaConnector.h

// Poco Data Headers
#include <Poco/Data/Session.h>
#include <Poco/Data/Statement.h>
#include <Poco/Data/RecordSet.h>
#include <Poco/Dynamic/Var.h>
#include <Poco/Exception.h>
#include <Poco/Data/SessionPool.h> 
#include <Poco/Data/Data.h> // <-- Fix: Includes Poco::Data::Keywords and other fundamental definitions
#include <Poco/Data/PostgreSQL/Connector.h> // <-- CRITICAL: You need this to register the driver

// Using directives (Optional)
using Poco::Data::Statement;
using Poco::Data::RecordSet;
using Poco::Data::Session;
using Poco::Data::SessionPool;
using Poco::Exception;
// Removed: using Poco::Data::Keywords; (Caused MSVC(2873))

// --- Helper Implementation ---

/**
 * @brief Helper function to remove trailing whitespace and semicolon.
 */
std::string YugaConnector::trimSql(const std::string& sql) { // <-- Fix: Added YugaConnector:: scope
    std::string cmd = sql;
    // Note: C++ uses unsigned char in cctype functions like std::isspace
    while (!cmd.empty() && (std::isspace(static_cast<unsigned char>(cmd.back())) || cmd.back() == ';')) {
        cmd.pop_back();
    }
    return cmd;
}

// --- Class Implementation ---

YugaConnector::YugaConnector() {
    // Optional: Register the connector here if you don't do it in main()
    // Poco::Data::PostgreSQL::Connector::registerConnector(); 
}

// <-- Fix: Destructor definition must match the declaration
YugaConnector::~YugaConnector() { 
    disconnect();
}

/**
 * @brief Connects to the database and initializes the SessionPool.
 */
void YugaConnector::connect(const std::string& connectionString) {
    try {
        _pool = new SessionPool("PostgreSQL", connectionString, 1, 4, 60);

        // Test connection by borrowing a session (RAII ensures it's returned)
        Session session = _pool->get();
        std::cout << "Connection pool established successfully." << std::endl;
    } catch (Poco::Exception& e) {
        std::cerr << "Poco Exception during connection: " << e.displayText() << std::endl;
        throw;
    }
}

/**
 * @brief Shuts down the connection pool.
 */
void YugaConnector::disconnect() {
    if (_pool.isNull()) {
        std::cout << "Connection pool is not active." << std::endl;
        return;
    }
    
    _pool->shutdown();
    _pool = nullptr; 
    std::cout << "Connection pool shut down." << std::endl;
}

/**
 * @brief Executes DML/DDL statements (INSERT, UPDATE, DELETE, CREATE).
 */
int YugaConnector::execute(const std::string& sql) {
    if (_pool.isNull()) {
        std::cerr << "Error: Connection pool is not initialized." << std::endl;
        return -1;
    }

    int rowsAffected = 0;
    try {
        Session session = _pool->get();

        std::string cmd = trimSql(sql);

        Statement statement(session);
        statement << cmd, Poco::Data::Keywords::now; // <-- Fix: Use full namespace Poco::Data::Keywords::now

        rowsAffected = 1;
        std::cout << "Executed SQL: '" << cmd << "'." << std::endl;
    } catch (Poco::Exception& e) {
        std::cerr << "Poco Exception during execute: " << e.displayText() << std::endl;
        rowsAffected = -1;
    }

    return rowsAffected;
}

/**
 * @brief Executes DQL statements (SELECT) and returns results as a vector of string vectors.
 */
std::vector<std::vector<std::string>> YugaConnector::select(const std::string& sql) {
    std::vector<std::vector<std::string>> results;
    if (_pool.isNull()) {
        std::cerr << "Error: Connection pool is not initialized." << std::endl;
        return results;
    }

    try {
        Session session = _pool->get();

        std::string cmd = trimSql(sql);

        Statement statement(session);
        statement << cmd, Poco::Data::Keywords::now; // <-- Fix: Use full namespace Poco::Data::Keywords::now

        RecordSet rs(statement);

        std::size_t rows = rs.rowCount();
        std::size_t cols = rs.columnCount();

        for (std::size_t r = 0; r < rows; ++r) {
            std::vector<std::string> row;
            for (std::size_t c = 0; c < cols; ++c) {
                Poco::Dynamic::Var v = rs.value(r, c);
                row.push_back(v.toString());
            }
            results.push_back(std::move(row));
        }
        std::cout << "Executed SELECT query. Retrieved " << results.size() << " rows." << std::endl;
    } catch (Poco::Exception& e) {
        std::cerr << "Poco Exception during select: " << e.displayText() << std::endl;
    }

    return results;
}