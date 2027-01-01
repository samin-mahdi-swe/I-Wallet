#ifndef IWALLET_USER_H
#define IWALLET_USER_H

#include "Database.h"
#include <optional>
#include <string>

using namespace std;

class User{
private:
    long long id;
    string name;
    string username;

    User(long long id, const string& name, const string& username)
        : id(id), name(name), username(username){}

public:
    static void registerUser(Database& db);

    static optional<User> login(Database& db);

    long long getId() const{
        return id;
    }

    const string& getName() const{
        return name;
    }

    const string& getUsername() const{
        return username;
    }
};

#endif