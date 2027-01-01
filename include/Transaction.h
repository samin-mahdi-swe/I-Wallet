#ifndef IWALLET_TRANSACTION_H
#define IWALLET_TRANSACTION_H

#include "User.h"
#include <string>

using namespace std;

class Transaction{
public:
    static void add(
        Database& db,
        const User& user,
        const string& type
    );
};

#endif