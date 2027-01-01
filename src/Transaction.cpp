#include "Transaction.h"
#include "Input.h"
#include <iostream>
#include <vector>

using namespace std;

// Add an income or expense transaction

void Transaction::add(
    Database& db,
    const User& user,
    const string& type
)

{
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

    // Successful transaction details

    cout << "Transaction saved. ID: "
         << PQgetvalue(result.get(), 0, 0)
         << " | Date: "
         << PQgetvalue(result.get(), 0, 1)
         << '\n';
}

// Financial summary

void Transaction::showSummary(
    Database& db,
    const User& user
){
    auto totals = db.execute(
        R"(
            WITH totals AS (
                SELECT
                    COALESCE(
                        SUM("amountPoisha")
                        FILTER (WHERE type = 'income'),
                        0
                    ) AS income,

                    COALESCE(
                        SUM("amountPoisha")
                        FILTER (WHERE type = 'expense'),
                        0
                    ) AS expenses

                FROM public.transactions

                WHERE user_id = $1
            )

            SELECT
                income * 0.01,
                expenses * 0.01,
                (income - expenses) * 0.01

            FROM totals
        )",

        {to_string(user.getId())}
    );

    // Check database response

    if(!totals ||
       PQresultStatus(totals.get()) != PGRES_TUPLES_OK ||
       PQntuples(totals.get()) != 1){

        cerr << "Financial summary unavailable. "
             << "Check the transactions table.\n";

        return;
    }

    // Financial information

    cout << "\n=== FINANCIAL SUMMARY (ALL TIME) ===\n";

    cout << "Total income    : Tk "
         << PQgetvalue(totals.get(), 0, 0)
         << '\n';

    cout << "Total expenses  : Tk "
         << PQgetvalue(totals.get(), 0, 1)
         << '\n';

    cout << "Current balance : Tk "
         << PQgetvalue(totals.get(), 0, 2)
         << "\n\n";
}

// Manage an existing transaction

static void manageTransaction(
    Database& db,
    const User& user,
    const QueryResult& rows,
    int pageSize
){
    // Read transaction ID

    cout << "Transaction ID on this page (0 = Cancel): ";

    string transactionId;

    if(!getline(cin, transactionId) || transactionId == "0"){
        return;
    }

    // Find the selected transaction

    int rowIndex = -1;

    for(int i = 0; i < pageSize && i < PQntuples(rows.get()); i++){
        if(transactionId == PQgetvalue(rows.get(), i, 0)){
            rowIndex = i;
            break;
        }
    }

    if(rowIndex == -1){
        cout << "That ID is not on this page.\n";
        return;
    }

    // Retrieve transaction information

    string userId = to_string(user.getId());

    string type = PQgetvalue(rows.get(), rowIndex, 2);

    string rowVersion = PQgetvalue(rows.get(), rowIndex, 6);

    // Display selected transaction

    cout << "#" << transactionId
         << " | " << PQgetvalue(rows.get(), rowIndex, 1)
         << " | " << type
         << " | " << PQgetvalue(rows.get(), rowIndex, 3)
         << " | Tk " << PQgetvalue(rows.get(), rowIndex, 4)
         << "\nNote: " << PQgetvalue(rows.get(), rowIndex, 5)
         << '\n';

    // Transaction management menu

    auto action = Input::readInt(
        "1. Amount  2. Category  3. Description  4. Delete  0. Cancel: ",
        0,
        4
    );

    if(!action || *action == 0){
        return;
    }

    vector<string> params = {
        userId,
        transactionId,
        rowVersion
    };

    string sql;

    // Update transaction amount

    if(*action == 1){
        auto amountPoisha = Input::readMoney(
            "New amount in taka: "
        );

        if(!amountPoisha){
            return;
        }

        sql = R"(UPDATE public.transactions SET "amountPoisha" = $4)";

        params.push_back(to_string(*amountPoisha));
    }

    // Update transaction category

    else if(*action == 2){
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

        int count = PQntuples(categories.get());

        // Display available categories

        for(int i = 0; i < count; i++){
            cout << i + 1 << ". "
                 << PQgetvalue(categories.get(), i, 1)
                 << '\n';
        }

        auto choice = Input::readInt(
            "New category (0 = Cancel): ",
            0,
            count
        );

        if(!choice || *choice == 0){
            return;
        }

        int index = *choice - 1;

        cout << "New category: "
             << PQgetvalue(categories.get(), index, 1)
             << '\n';

        sql = "UPDATE public.transactions SET category_id = $4";

        params.push_back(
            PQgetvalue(categories.get(), index, 0)
        );
    }

    // Update transaction description

    else if(*action == 3){
        cout << "New description (Enter to clear, max 200 characters): ";

        string description;

        if(!getline(cin, description)){
            return;
        }

        sql = "UPDATE public.transactions "
              "SET description = NULLIF($4, '')";

        params.push_back(description);
    }

    // Delete transaction

    else{
        sql = "DELETE FROM public.transactions";
    }

    // Confirm changes

    bool deleting = *action == 4;

    cout << (deleting ? "Permanently delete #" : "Save changes to #")
         << transactionId << "? (y/n): ";

    string answer;

    if(!getline(cin, answer) ||
       (answer != "y" && answer != "Y")){

        cout << "Cancelled. No changes made.\n";
        return;
    }

    // Verify ownership and transaction version

    sql += R"(
        WHERE user_id = $1
          AND "transactionId" = $2
          AND xmin::text = $3

        RETURNING "transactionId"
    )";

    auto result = db.execute(sql, params);

    // Handle database errors

    if(!result ||
       PQresultStatus(result.get()) != PGRES_TUPLES_OK){

        const char* code = result ?
            PQresultErrorField(
                result.get(),
                PG_DIAG_SQLSTATE
            ) : nullptr;

        if(code && string(code) == "22001"){
            cout << "Description exceeds 200 characters. "
                 << "No changes made.\n";
        }
        else if(code && string(code) == "42501"){
            cerr << "Permission denied. "
                 << "Check sql/06_transactionPermissions.sql.\n";
        }
        else{
            cerr << "Could not confirm the change. "
                 << "Check history before retrying.\n";
        }

        return;
    }

    // Check whether the transaction was modified elsewhere

    if(PQntuples(result.get()) == 0){
        cout << "Transaction changed or disappeared. "
             << "Reopen history.\n";

        return;
    }

    // Display success message

    cout << (deleting ?
        "Transaction deleted.\n" :
        "Transaction updated.\n");
}

// Transaction history

void Transaction::showHistory(
    Database& db,
    const User& user
){
    const int pageSize = 10;

    long long pageOffset = 0;

    while(true){

        // Retrieve transactions for the current user

        auto rows = db.execute(
            R"(
                SELECT
                    t."transactionId",t."transactionDate",t.type,c.name,
                    t."amountPoisha" * 0.01,t.description,
                    t.xmin::text

                FROM public.transactions AS t

                JOIN public.categories AS c
                    ON c.category_id = t.category_id

                WHERE t.user_id = $1

                ORDER BY
                    t."transactionDate" DESC,
                    t."transactionId" DESC

                LIMIT $2 OFFSET $3
            )",

            {
                to_string(user.getId()),
                to_string(pageSize + 1),
                to_string(pageOffset)
            }
        );

        // Check database response

        if(!rows ||
           PQresultStatus(rows.get()) != PGRES_TUPLES_OK){

            cerr << "Could not load transaction history.\n";

            return;
        }

        int rowCount = PQntuples(rows.get());

        // Handle empty transaction history

        if(rowCount == 0){
            cout << "No transactions to show.\n";
            return;
        }

        // Current page number

        cout << "\n=== TRANSACTION HISTORY | Page "
             << pageOffset / pageSize + 1
             << " ===\n";

        // Displays transaction details

        for(int i = 0; i < rowCount && i < pageSize; i++){

            cout << "#" << PQgetvalue(rows.get(), i, 0)
                 << " | " << PQgetvalue(rows.get(), i, 1)
                 << " | " << PQgetvalue(rows.get(), i, 2)
                 << " | " << PQgetvalue(rows.get(), i, 3)
                 << " | Tk " << PQgetvalue(rows.get(), i, 4)
                 << '\n';

            // Displays the description if available

            if(!PQgetisnull(rows.get(), i, 5)){
                cout << "  Note: "
                     << PQgetvalue(rows.get(), i, 5)
                     << '\n';
            }
        }

        // Page navigation

        auto action = Input::readInt(
            "1. Older  2. Newer  3. Manage  0. Back: ",
            0,3
);

        if(!action || *action == 0){
    return;
}

        // Manage selected transaction

        if(*action == 3){
            manageTransaction(db, user, rows, pageSize);
            return;
        }

        // Move to older transactions

        if(*action == 1 && rowCount > pageSize){
            pageOffset += pageSize;
        }

        // Move to newer transactions

        else if(*action == 2 && pageOffset > 0){
            pageOffset -= pageSize;
        }

        // Handle page boundaries

        else{
            cout << "No more transactions in that direction.\n";
        }
    }
}