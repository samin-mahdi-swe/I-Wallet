#ifndef IWALLET_CATEGORY_H
#define IWALLET_CATEGORY_H

#include "User.h"

using namespace std;

class Category{
public:
    static void showAll(Database& db, const User& user);
};

#endif