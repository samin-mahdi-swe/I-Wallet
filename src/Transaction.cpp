#include "Transaction.h"
#include "Input.h"
#include <iostream>
#include <vector>
#include <regex>
#include <optional>

using namespace std;

// Read and validate transaction date

static optional<string> readTransactionDate(Database& db){

    auto result = db.execute(
        "SELECT to_char(CURRENT_DATE, 'YYYY-MM-DD')"
    );

    if(!result ||
       PQresultStatus(result.get()) != PGRES_TUPLES_OK ||
       PQntuples(result.get()) != 1){

        cerr << "Could not retrieve the current date.\n";

        return nullopt;
    }

    string currentDate = PQgetvalue(
        result.get(),
        0,
        0
    );

    while(true){

        cout << "Transaction date "
             << "(YYYY-MM-DD, Enter = "
             << currentDate
             << ", 0 = Cancel): ";

        string transactionDate;

        if(!getline(cin, transactionDate)){
            return nullopt;
        }

        if(transactionDate == "0"){
            return nullopt;
        }

        if(transactionDate.empty()){
            return currentDate;
        }

        if(!Input::isValidDate(transactionDate)){
            cout << "Invalid date. "
                 << "Use YYYY-MM-DD format.\n";

            continue;
        }

        // Prevent future transactions

        if(transactionDate > currentDate){
            cout << "Transaction date cannot be "
                 << "in the future.\n";

            continue;
        }

        return transactionDate;
    }
}

// Add an income or expense transaction

void Transaction::add(
    Database& db,
    const User& user,const string& type){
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

    // Read transaction amount and date

    auto amountPoisha = Input::readMoney(
        "Amount in taka: "
    );

    if(!amountPoisha){
        return;
    }

    auto transactionDate = readTransactionDate(db);

    if(!transactionDate){
        return;
    }

    cout << "Description (optional, max 200 characters): ";

    string description;

    if(!getline(cin, description)){
        return;
    }

    // Display transaction summary

    long long poisha = *amountPoisha % 100;

    cout << type << " | "
         << categoryName << " | Tk "
         << *amountPoisha / 100 << '.'
         << (poisha < 10 ? "0" : "")
         << poisha << '\n';

    cout << "Date: " << *transactionDate << '\n';
    cout << "Save transaction? (y/n): ";
    
    // Confirm transaction

    string answer;

    if(!getline(cin, answer) ||
       (answer != "y" && answer != "Y")){

        cout << "Transaction cancelled.\n";
        return;
    }

    // Save transaction into database

    auto result = db.execute(
        R"(
            INSERT INTO public.transactions
                (
                    user_id,
                    category_id,
                    type,
                    "amountPoisha",
                    description,
                    "transactionDate"
                )

            SELECT
                user_id,
                category_id,
                type,
                $4::bigint,
                NULLIF($5, ''),
                $7::date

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
            categoryName,
            *transactionDate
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
    const User& user,const QueryResult& rows,
    int pageSize){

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
        "1. Amount  2. Category  3. Description  4. Delete  5. Date  0. Cancel: ",
        0,
        5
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

// Update transaction date

    else if (*action == 5){

        auto transactionDate = readTransactionDate(db);

        if (!transactionDate){
            return;
        }

        cout << "New date: "
             << *transactionDate
             << '\n';

        sql = R"(
        UPDATE public.transactions
        SET "transactionDate" = $4::date
    )";

        params.push_back(*transactionDate);
    }

    // Delete transaction

    else if (*action == 4){
        sql = "DELETE FROM public.transactions";
    }

    else{
        return;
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

// Transaction history with search and filtering

void Transaction::showHistory(
    Database& db,
    const User& user
){
    const int pageSize = 10;

    long long pageOffset = 0;

    // Search filters

    string typeFilter;
    string keyword;
    string month;

    // Validate month format

    static const regex monthPattern(
        R"([1-9][0-9]{3}-(0[1-9]|1[0-2]))"
    );

    while(true){

        // Retrieve matching transactions

        auto rows = db.execute(
            R"(
                SELECT
                    t."transactionId",
                    t."transactionDate",
                    t.type,
                    c.name,
                    t."amountPoisha" * 0.01,
                    t.description,
                    t.xmin::text,

                    COUNT(*) OVER (),

                    SUM(
                        CASE
                            WHEN t.type = 'income'
                            THEN t."amountPoisha"
                            ELSE 0
                        END
                    ) OVER () * 0.01,

                    SUM(
                        CASE
                            WHEN t.type = 'expense'
                            THEN t."amountPoisha"
                            ELSE 0
                        END
                    ) OVER () * 0.01

                FROM public.transactions t

                JOIN public.categories c
                    ON c.category_id = t.category_id

                WHERE t.user_id = $1

                  AND (
                      $2 = ''
                      OR t.type = $2
                  )

                  AND (
                      $3 = ''

                      OR strpos(
                          lower(c.name),
                          lower($3)
                      ) > 0

                      OR strpos(
                          lower(t.description),
                          lower($3)
                      ) > 0
                  )

                  AND (
                      $4 = ''

                      OR (
                          t."transactionDate" >=
                              NULLIF($4, '')::date

                          AND t."transactionDate" <
                              NULLIF($4, '')::date
                              + INTERVAL '1 month'
                      )
                  )

                ORDER BY
                    t."transactionDate" DESC,
                    t."transactionId" DESC

                LIMIT $5 OFFSET $6
            )",

            {
                to_string(user.getId()),
                typeFilter,
                keyword,
                month.empty() ? "" : month + "-01",
                to_string(pageSize + 1),
                to_string(pageOffset)
            }
        );

        // Validate database response

        if(!rows ||
           PQresultStatus(rows.get()) != PGRES_TUPLES_OK){

            cerr << "Could not load transaction history.\n";
            return;
        }

        auto data = rows.get();

        int rowCount = PQntuples(data);

        // Reset invalid page position

        if(rowCount == 0 && pageOffset > 0){
            pageOffset = 0;
            continue;
        }

        // Display page number

        cout << "\n=== TRANSACTION HISTORY | Page "
             << pageOffset / pageSize + 1
             << " ===\n";

        // Display active filters

        cout << "Type: "
             << (typeFilter.empty() ? "All" : typeFilter)

             << " | Keyword: "
             << (keyword.empty() ? "Any" : keyword)

             << " | Month: "
             << (month.empty() ? "All" : month)
             << '\n';

        // Handle empty results

        if(rowCount == 0){

            if(typeFilter.empty() &&
               keyword.empty() &&
               month.empty()){

                cout << "No transactions to show.\n";
                return;
            }

            cout << "No matches. "
                 << "Use 4 to search again or 5 to clear.\n";
        }

        // Display matching transaction summary

        else{
            cout << "Matches: "
                 << PQgetvalue(data, 0, 7)

                 << " | Income: Tk "
                 << PQgetvalue(data, 0, 8)

                 << " | Expenses: Tk "
                 << PQgetvalue(data, 0, 9)

                 << "\n\n";
        }

        // Display matching transactions

        for(int i = 0; i < rowCount && i < pageSize; i++){

            cout << "#" << PQgetvalue(data, i, 0)
                 << " | " << PQgetvalue(data, i, 1)
                 << " | " << PQgetvalue(data, i, 2)
                 << " | " << PQgetvalue(data, i, 3)
                 << " | Tk " << PQgetvalue(data, i, 4)
                 << '\n';

            // Display description if available

            if(!PQgetisnull(data, i, 5)){
                cout << "  Note: "
                     << PQgetvalue(data, i, 5)
                     << '\n';
            }
        }

        // Transaction history menu

        auto action = Input::readInt(
            "1. Older  2. Newer  3. Manage  4. Search  5. Clear  0. Back: ",
            0,
            5
        );

        if(!action || *action == 0){
            return;
        }

        // Search and filter transactions

        if(*action == 4){

            auto typeChoice = Input::readInt(
                "0. All  1. Income  2. Expense: ",
                0,
                2
            );

            if(!typeChoice){
                return;
            }

            typeFilter.clear();

            if(*typeChoice == 1){
                typeFilter = "income";
            }
            else if(*typeChoice == 2){
                typeFilter = "expense";
            }

            // Read search keyword

            cout << "Category or note (Enter for any): ";

            if(!getline(cin, keyword)){
                return;
            }

            // Read and validate month

            while(true){
                cout << "Month (YYYY-MM, Enter for all): ";

                if(!getline(cin, month)){
                    return;
                }

                if(month.empty() ||
                   regex_match(month, monthPattern)){

                    break;
                }

                cout << "Use a valid month like 2027-01.\n";
            }

            // Start filtered results from first page

            pageOffset = 0;
        }

        // Clear all filters

        else if(*action == 5){

            typeFilter.clear();
            keyword.clear();
            month.clear();

            pageOffset = 0;
        }

        // Manage selected transaction

        else if(*action == 3){

            if(rowCount > 0){
                manageTransaction(
                    db,
                    user,
                    rows,
                    pageSize
                );

                return;
            }

            cout << "No transaction selected.\n";
        }

        // Move to older transactions

        else if(*action == 1 && rowCount > pageSize){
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