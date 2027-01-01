#include "Category.h"
#include "Input.h"
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// Read and validate category name

static string readName(){
    cout << "Category name: ";

    string name;

    if(!getline(cin, name)){
        return "";
    }

    string spaces = " \t\r\n\f\v";

    auto first = name.find_first_not_of(spaces);

    if(first == string::npos || name.find('\0') != string::npos){
        cout << "Enter a valid, nonblank name.\n";
        return "";
    }

    return name.substr(
        first,
        name.find_last_not_of(spaces) - first + 1
    );
}

// Handle database query results

static bool queryOK(const QueryResult& result){
    if(result && PQresultStatus(result.get()) == PGRES_TUPLES_OK){
        return true;
    }

    const char* state = result ?
        PQresultErrorField(result.get(), PG_DIAG_SQLSTATE) : nullptr;

    string code = state ? state : "";

    if(code == "23505"){
        cout << "Category already exists for this type.\n";
    }
    else if(code == "22001"){
        cout << "Use at most 80 characters.\n";
    }
    else if(code == "23001" || code == "23503"){
            cout << "This category is used by a transaction or budget "
            << "and cannot be deleted.\n";
    }
    else{
        cerr << "Category query failed. Check the database setup.\n";
    }

    return false;
}

// Display income or expense categories

static void showList(
    Database& db,
    const string& owner,
    const string& type
){
    auto rows = db.execute(
        "SELECT name, is_default FROM public.categories "
        "WHERE user_id = $1 AND type = $2 ORDER BY lower(name)",
        {owner, type}
    );

    if(!queryOK(rows)){
        return;
    }

    cout << "\nCategories for " << type << ":\n";

    for(int i = 0; i < PQntuples(rows.get()); i++){
        string flag = PQgetvalue(rows.get(), i, 1);

        cout << "- " << PQgetvalue(rows.get(), i, 0)
             << (flag == "t" ? " [default]\n" : " [custom]\n");
    }
}

// Add a new custom category

static void addCategory(Database& db, const string& owner){
    auto choice = Input::readInt(
        "1. Income  2. Expense  0. Back: ", 0, 2
    );

    if(!choice || *choice == 0){
        return;
    }

    string type = *choice == 1 ? "income" : "expense";

    string name = readName();

    if(name.empty()){
        return;
    }

    auto result = db.execute(
        "INSERT INTO public.categories (user_id, name, type) "
        "VALUES ($1, $2, $3) RETURNING category_id",
        {owner, name, type}
    );

    if(queryOK(result)){
        cout << "Category added.\n";
    }
}

// Rename or delete a custom category

static void editCategory(
    Database& db,
    const string& owner,
    bool deleting
){
    auto rows = db.execute(
        "SELECT category_id, name, type "
        "FROM public.customCategories "
        "WHERE user_id = $1 ORDER BY type, lower(name)",
        {owner}
    );

    if(!queryOK(rows)){
        return;
    }

    int count = PQntuples(rows.get());

    if(count == 0){
        cout << "No custom categories yet.\n";
        return;
    }

    // Display available custom categories

    for(int i = 0; i < count; i++){
        cout << i + 1 << ". "
             << PQgetvalue(rows.get(), i, 1)
             << " (" << PQgetvalue(rows.get(), i, 2) << ")\n";
    }

    auto choice = Input::readInt(
        "Select a category (0 = Back): ", 0, count
    );

    if(!choice || *choice == 0){
        return;
    }

    int index = *choice - 1;

    string id = PQgetvalue(rows.get(), index, 0);
    string oldName = PQgetvalue(rows.get(), index, 1);

    string sql;

    vector<string> params = {owner, id, oldName};

    // Delete category

    if(deleting){
        cout << "Delete " << oldName << "? (y/n): ";

        string answer;

        if(!getline(cin, answer) ||
           (answer != "y" && answer != "Y")){
            cout << "Deletion cancelled.\n";
            return;
        }

        sql = "DELETE FROM public.customCategories ";
    }

    // Rename category

    else{
        string newName = readName();

        if(newName.empty()){
            return;
        }

        params.push_back(newName);

        sql = "UPDATE public.customCategories SET name = $4 ";
    }

    sql += "WHERE user_id = $1 AND category_id = $2 "
           "AND name = $3 RETURNING category_id";

    auto result = db.execute(sql, params);

    if(!queryOK(result)){
        return;
    }

    if(PQntuples(result.get()) == 0){
        cout << "Category changed or no longer available. Try again.\n";
        return;
    }

    cout << (deleting ?
        "Category deleted.\n" : "Category renamed.\n");
}

// Category management menu

void Category::menu(Database& db, const User& user){
    string owner = to_string(user.getId());

    while(true){
        cout << "\n=== CATEGORY MANAGEMENT ===\n";
        cout << "1. View Income Categories\n";
        cout << "2. View Expense Categories\n";
        cout << "3. Add Category\n";
        cout << "4. Rename Category\n";
        cout << "5. Delete Category\n";
        cout << "0. Back\n";

        auto choice = Input::readInt("Category option: ", 0, 5);

        if(!choice || *choice == 0){
            return;
        }

        switch(*choice){
            case 1:
                showList(db, owner, "income");
                break;

            case 2:
                showList(db, owner, "expense");
                break;

            case 3:
                addCategory(db, owner);
                break;

            case 4:
                editCategory(db, owner, false);
                break;

            case 5:
                editCategory(db, owner, true);
                break;
        }
    }
}