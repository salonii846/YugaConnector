#pragma once

#include <Poco/SharedPtr.h>
#include <Poco/Data/SessionPool.h>
#include <string>     // Required for std::string
#include <vector>     // Required for std::vector

class YugaConnector {
public:
    // Constructor and Destructor
    YugaConnector();
    ~YugaConnector(); // <-- Fix: Destructor declaration must be here

    // Connection Management
    void connect(const std::string& connectionString);
    void disconnect();

    // SQL Execution
    int execute(const std::string& sql);
    std::vector<std::vector<std::string>> select(const std::string& sql);

private:
    // Using Poco::SharedPtr for safe management of the SessionPool object
    Poco::SharedPtr<Poco::Data::SessionPool> _pool;

    // Helper function to remove trailing whitespace and semicolon
    std::string trimSql(const std::string& sql); // <-- Fix: Must be declared inside the class
};