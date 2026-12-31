#ifndef IWALLET_DATABASE_H
#define IWALLET_DATABASE_H

#include <libpq-fe.h>
#include <string>

using namespace std;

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
};

#endif