#ifndef IWALLET_BUDGET_H
#define IWALLET_BUDGET_H

#include "User.h"

using namespace std;

class Budget{
public:
    static void menu(Database& db, const User& user);
};

#endif