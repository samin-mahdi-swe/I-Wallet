#include "Category.h"
#include <iostream>
#include <string>

using namespace std;

void Category::showAll(Database& db, const User& user){
    auto result = db.execute(
        "SELECT type, name FROM public.categories "
        "WHERE user_id = $1 "
        "ORDER BY type DESC, name",
        {to_string(user.getId())}
    );

    if(!result || PQresultStatus(result.get()) != PGRES_TUPLES_OK){
        cerr << "Could not load categories.\n";
        return;
    }

    int rows = PQntuples(result.get());

    if(rows == 0){
        cout << "No categories found.\n";
        return;
    }

    string previousType;

    for(int i = 0; i < rows; i++){
        string type = PQgetvalue(result.get(), i, 0);
        string name = PQgetvalue(result.get(), i, 1);

        if(type != previousType){
            cout << (type == "income"
                ? "\n=== INCOME ===\n"
                : "\n=== EXPENSE ===\n");

            previousType = type;
        }

        cout << "- " << name << '\n';
    }
}