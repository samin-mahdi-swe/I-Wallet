#ifndef IWALLET_DATABASE_H
#define IWALLET_DATABASE_H

#include <libpq-fe.h>
#include <memory>
#include <string>
#include <vector>

using namespace std;

using QueryResult = unique_ptr<PGresult, decltype(&PQclear)>;

class Database{
private:
    PGconn* connection;

public:
    explicit Database(const string& settings);

    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool isConnected() const;

    string errorMessage() const;

    QueryResult execute(
        const string& sql,
        const vector<string>& params = {}
    );
};

#endif