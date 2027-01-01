#ifndef IWALLET_TRANSACTION_H
#define IWALLET_TRANSACTION_H

#include "User.h"
#include <string>

using namespace std;

class Transaction{
public:
    static void showSummary(
        Database& db,
        const User& user
    );

    static void showHistory(
        Database& db,
        const User& user
    );

    static void add(
        Database& db,
        const User& user,
        const string& type
    );
};

#endif