#ifndef IWALLET_USER_H
#define IWALLET_USER_H

#include "Database.h"

using namespace std;

class User{
public:
    static void registerUser(Database& db);
};

#endif