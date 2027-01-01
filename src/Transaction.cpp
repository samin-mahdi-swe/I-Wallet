#include "Transaction.h"
#include "Input.h"
#include <iostream>

using namespace std;

// Add an income or expense transaction

void Transaction::add(
    Database& db,
    const User& user,
    const string& type
){
    string userId = to_string(user.getId());

    // Load categories belonging to the logged-in user

    auto categories = db.execute(
        "SELECT category_id, name FROM public.categories "
        "WHERE user_id = $1 AND type = $2 "
        "ORDER BY lower(name)",
        {userId, type}
    );

    if(!categories ||
       PQresultStatus(categories.get()) != PGRES_TUPLES_OK){

        cerr << "Could not load categories.\n";
        return;
    }

    int categoryCount = PQntuples(categories.get());

    if(categoryCount == 0){
        cout << "No categories available for this type.\n";
        return;
    }

    // Display available categories

    cout << "\nChoose an " << type << " category:\n";

    for(int i = 0; i < categoryCount; i++){
        cout << i + 1 << ". "
             << PQgetvalue(categories.get(), i, 1)
             << '\n';
    }

    // Read category selection

    auto choice = Input::readInt(
        "Category (0 = Back): ",
        0,
        categoryCount
    );

    if(!choice || *choice == 0){
        return;
    }

    int rowIndex = *choice - 1;

    string categoryId = PQgetvalue(
        categories.get(),
        rowIndex,
        0
    );

    string categoryName = PQgetvalue(
        categories.get(),
        rowIndex,
        1
    );

    // Read transaction amount

    auto amountPoisha = Input::readMoney(
        "Amount in taka: "
    );

    if(!amountPoisha){
        return;
    }

    // Read optional description

    cout << "Description (optional, max 200 characters): ";

    string description;

    if(!getline(cin, description)){
        return;
    }

    // Display transaction summary

    long long poisha = *amountPoisha % 100;

    cout << type << " | " << categoryName << " | Tk "
         << *amountPoisha / 100 << '.'
         << (poisha < 10 ? "0" : "")
         << poisha
         << "\nSave transaction? (y/n): ";

    // Confirm transaction

    string answer;

    if(!getline(cin, answer) ||
       (answer != "y" && answer != "Y")){

        cout << "Transaction cancelled.\n";
        return;
    }

    // Save transaction into PostgreSQL

    auto result = db.execute(
        R"(
            INSERT INTO public.transactions
                (
                    user_id,
                    category_id,
                    type,
                    "amountPoisha",
                    description
                )

            SELECT
                user_id,
                category_id,
                type,
                $4::bigint,
                NULLIF($5, '')

            FROM public.categories

            WHERE user_id = $1
              AND category_id = $2
              AND type = $3
              AND name = $6

            RETURNING "transactionId", "transactionDate"
        )",

        {
            userId,
            categoryId,
            type,
            to_string(*amountPoisha),
            description,
            categoryName
        }
    );

    // Handle database errors

    if(!result ||
       PQresultStatus(result.get()) != PGRES_TUPLES_OK){

        const char* errorCode = result ?
            PQresultErrorField(
                result.get(),
                PG_DIAG_SQLSTATE
            ) : nullptr;

        if(errorCode && string(errorCode) == "22001"){
            cout << "Description exceeds 200 characters. "
                 << "Transaction not saved.\n";
        }
        else{
            if(result){
                cerr << "\nDatabase Error!\n";

                cerr << "SQLSTATE: "
                << (errorCode ? errorCode : "Unknown")
                << '\n';

                cerr << "Details: "
                << PQresultErrorMessage(result.get())
                << '\n';
                }
            else{
                cerr << "Database connection error: "
                << db.errorMessage()
                << '\n';
            }
        }

        return;
    }

    // Ensure the selected category still exists

    if(PQntuples(result.get()) == 0){
        cout << "Category changed. Choose it again. "
             << "Transaction not saved.\n";

        return;
    }

    // Display successful transaction details

    cout << "Transaction saved. ID: "
         << PQgetvalue(result.get(), 0, 0)
         << " | Date: "
         << PQgetvalue(result.get(), 0, 1)
         << '\n';
}