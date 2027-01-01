#include "Budget.h"
#include "Input.h"
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// Create or update monthly budget

static void saveBudget(
    Database& db,
    const string& userId,
    const string& month
){
    // Read and validate budget amount

    auto limitPoisha = Input::readMoney(
        "New monthly limit in taka: "
    );

    if(!limitPoisha){
        return;
    }

    // Confirm budget

    cout << "Save this limit for "
         << month << "? (y/n): ";

    string answer;

    if(!getline(cin, answer) ||
       (answer != "y" && answer != "Y")){

        cout << "Cancelled. Budget unchanged.\n";
        return;
    }

    // Insert or update budget

    auto result = db.execute(
        R"(
            INSERT INTO public."monthlyBudgets" (
                user_id,
                "monthStart",
                "limitPoisha"
            )

            SELECT
                $1::bigint,
                date_trunc('month', CURRENT_DATE)::date,
                $2::bigint

            WHERE to_char(CURRENT_DATE, 'YYYY-MM') = $3

            ON CONFLICT (user_id, "monthStart")

            DO UPDATE SET
                "limitPoisha" = EXCLUDED."limitPoisha"

            RETURNING "limitPoisha"
        )",

        {
            userId,
            to_string(*limitPoisha),
            month
        }
    );

    // Handles database response

    if(!result ||
       PQresultStatus(result.get()) != PGRES_TUPLES_OK){

        cerr << "Could not confirm the save. "
             << "Check your monthly budget.\n";
    }
    else if(PQntuples(result.get()) == 0){
        cout << "The month changed. "
             << "Please enter the limit again.\n";
    }
    else{
        cout << "Monthly budget saved.\n";
    }
}

// Category-specific budget management

static void categoryBudgets(
    Database& db,
    const string& userId
){
    while(true){

        // Retrieve expense categories and monthly spending

        auto rows = db.execute(
            R"(
                WITH period AS (
                    SELECT
                        date_trunc(
                            'month',
                            CURRENT_DATE
                        )::date AS start
                ),

                totals AS (
                    SELECT
                        c.category_id,
                        c.name,
                        p.start,

                        b."limitPoisha" AS cap,

                        COALESCE(
                            SUM(t."amountPoisha"),
                            0
                        ) AS spent

                    FROM public.categories c

                    CROSS JOIN period p

                    LEFT JOIN public."categoryBudgets" b
                        ON b.user_id = c.user_id
                        AND b.category_id = c.category_id
                        AND b."monthStart" = p.start

                    LEFT JOIN public.transactions t
                        ON t.user_id = c.user_id
                        AND t.category_id = c.category_id
                        AND t.type = 'expense'
                        AND t."transactionDate" >= p.start
                        AND t."transactionDate" <
                            p.start + INTERVAL '1 month'

                    WHERE c.user_id = $1
                      AND c.type = 'expense'

                    GROUP BY
                        c.category_id,
                        c.name,
                        p.start,
                        b."limitPoisha"
                )

                SELECT
                    category_id,
                    name,
                    to_char(start, 'YYYY-MM'),

                    spent * 0.01,

                    cap * 0.01,

                    (cap - spent) * 0.01,

                    TRUNC(spent * 100 / cap, 2),

                    LEAST(
                        20,
                        DIV(spent * 20, cap)
                    ),

                    CASE
                        WHEN spent > cap
                            THEN 'Over budget'

                        WHEN spent = cap
                            THEN 'Limit reached'

                        WHEN spent * 100 >= cap * 80
                            THEN 'Warning: 80% or more used'

                        ELSE 'Below 80%'
                    END,

                    SUM(cap) OVER () > m."limitPoisha"

                FROM totals

                LEFT JOIN public."monthlyBudgets" m
                    ON m.user_id = $1
                    AND m."monthStart" = start

                ORDER BY lower(name)
            )",

            {userId}
        );

        // Validate database response

        if(!rows ||
           PQresultStatus(rows.get()) != PGRES_TUPLES_OK){

            cerr << "Cannot load category budgets. "
                 << "Check sql/08_categoryBudgets.sql.\n";

            return;
        }

        auto data = rows.get();

        int count = PQntuples(data);

        if(count == 0){
            cout << "No expense categories found.\n";
            return;
        }

        string month = PQgetvalue(data, 0, 2);

        cout << "\n=== CATEGORY BUDGETS | "
             << month << " ===\n";

        // Check combined category limits

        if(string(PQgetvalue(data, 0, 9)) == "t"){
            cout << "Warning: Category limits exceed "
                 << "the monthly limit.\n";
        }

        // Display category budget details

        for(int i = 0; i < count; i++){

            cout << i + 1 << ". "
                 << PQgetvalue(data, i, 1)
                 << " | Spent: Tk "
                 << PQgetvalue(data, i, 3);

            // Category without a budget

            if(PQgetisnull(data, i, 4)){
                cout << " | No limit\n";
                continue;
            }

            int filled = stoi(
                PQgetvalue(data, i, 7)
            );

            // Category with an existing budget

            cout << " | Limit: Tk "
                 << PQgetvalue(data, i, 4)

                 << " | Remaining: Tk "
                 << PQgetvalue(data, i, 5)

                 << "\n   ["
                 << string(filled, '#')
                 << string(20 - filled, '-')

                 << "] "
                 << PQgetvalue(data, i, 6)
                 << "% | "

                 << PQgetvalue(data, i, 8)
                 << '\n';
        }

        // Select a category

        auto choice = Input::readInt(
            "Category number (0 = Back): ",
            0,
            count
        );

        if(!choice || *choice == 0){
            return;
        }

        int index = *choice - 1;

        string categoryId = PQgetvalue(
            data,
            index,
            0
        );

        string categoryName = PQgetvalue(
            data,
            index,
            1
        );

        // Category budget options

        auto action = Input::readInt(
            "1. Set or update  2. Remove limit  0. Cancel: ",
            0,
            2
        );

        if(!action || *action == 0){
            continue;
        }

        bool removing = *action == 2;

        string sql;

        vector<string> params = {
            userId,
            categoryId,
            month,
            categoryName
        };

        // Remove an existing category budget

        if(removing){

            if(PQgetisnull(data, index, 4)){
                cout << "No limit to remove.\n";
                continue;
            }

            sql = R"(
                DELETE FROM public."categoryBudgets" b

                USING public.categories c

                WHERE b.user_id = $1

                  AND b.category_id = $2

                  AND b."monthStart" =
                      date_trunc('month', CURRENT_DATE)::date

                  AND to_char(
                      CURRENT_DATE,
                      'YYYY-MM'
                  ) = $3

                  AND c.category_id = b.category_id

                  AND c.name = $4

                RETURNING b.category_id
            )";
        }

        // Create or update a category budget

        else{
            auto limitPoisha = Input::readMoney(
                "New category limit in taka: "
            );

            if(!limitPoisha){
                return;
            }

            params.push_back(
                to_string(*limitPoisha)
            );

            sql = R"(
                INSERT INTO public."categoryBudgets" (
                    user_id,
                    category_id,
                    "monthStart",
                    "limitPoisha"
                )

                SELECT
                    user_id,
                    category_id,
                    date_trunc(
                        'month',
                        CURRENT_DATE
                    )::date,
                    $5::bigint

                FROM public.categories

                WHERE user_id = $1
                  AND category_id = $2
                  AND type = 'expense'

                  AND to_char(
                      CURRENT_DATE,
                      'YYYY-MM'
                  ) = $3

                  AND name = $4

                ON CONFLICT (
                    user_id,
                    "monthStart",
                    category_id
                )

                DO UPDATE SET
                    "limitPoisha" = EXCLUDED."limitPoisha"

                RETURNING category_id
            )";
        }

        // Confirm budget changes

        cout << (removing ? "Remove" : "Save")
             << " limit for "
             << categoryName
             << " in "
             << month
             << "? (y/n): ";

        string answer;

        if(!getline(cin, answer) ||
           (answer != "y" && answer != "Y")){

            cout << "Cancelled. No changes made.\n";
            continue;
        }

        // Execute database operation

        auto result = db.execute(sql, params);

        if(!result ||
           PQresultStatus(result.get()) != PGRES_TUPLES_OK){

            cerr << "Could not confirm the change. "
                 << "Check the list before retrying.\n";
        }
        else if(PQntuples(result.get()) == 0){
            cout << "The month, category or limit changed. "
                 << "Please check the list.\n";
        }
        else{
            cout << (removing ?
                "Category limit removed.\n" :
                "Category limit saved.\n");
        }
    }
}

// Monthly budget dashboard

void Budget::menu(Database& db, const User& user){
    string userId = to_string(user.getId());

    while(true){

        // Retrieve monthly budget and expenses

        auto result = db.execute(
            R"(
                WITH period AS (
                    SELECT
                        date_trunc(
                            'month',
                            CURRENT_DATE
                        )::date AS start
                ),

                totals AS (
                    SELECT
                        p.start,

                        b."limitPoisha" AS cap,

                        COALESCE(
                            SUM(t."amountPoisha"),
                            0
                        ) AS spent

                    FROM period p

                    LEFT JOIN public."monthlyBudgets" b
                        ON b.user_id = $1
                        AND b."monthStart" = p.start

                    LEFT JOIN public.transactions t
                        ON t.user_id = $1
                        AND t.type = 'expense'
                        AND t."transactionDate" >= p.start
                        AND t."transactionDate" <
                            p.start + INTERVAL '1 month'

                    GROUP BY
                        p.start,
                        b."limitPoisha"
                )

                SELECT
                    to_char(start, 'YYYY-MM'),

                    spent * 0.01,

                    cap * 0.01,

                    (cap - spent) * 0.01,

                    TRUNC(spent * 100 / cap, 2),

                    LEAST(
                        20,
                        DIV(spent * 20, cap)
                    ),

                    CASE
                        WHEN spent > cap
                            THEN 'Over budget'

                        WHEN spent = cap
                            THEN 'Limit reached'

                        WHEN spent * 100 >= cap * 80
                            THEN 'Warning: 80% or more used'

                        ELSE 'Below 80%'
                    END

                FROM totals
            )",

            {userId}
        );

        // Validate database response

        if(!result ||
           PQresultStatus(result.get()) != PGRES_TUPLES_OK ||
           PQntuples(result.get()) != 1){

            cerr << "Cannot load budget. "
                 << "Check sql/07_monthlyBudgets.sql.\n";

            return;
        }

        auto row = result.get();

        string month = PQgetvalue(row, 0, 0);

        // Display current month and spending

        cout << "\n=== MONTHLY BUDGET | "
             << month << " ===\n";

        cout << "Spent     : Tk "
             << PQgetvalue(row, 0, 1)
             << '\n';

        // Check whether a budget exists

        if(PQgetisnull(row, 0, 2)){
            cout << "No limit set for this month.\n";
        }

        // Display budget information

        else{
            int filled = stoi(
                PQgetvalue(row, 0, 5)
            );

            cout << "Limit     : Tk "
                 << PQgetvalue(row, 0, 2)
                 << '\n';

            cout << "Remaining : Tk "
                 << PQgetvalue(row, 0, 3)
                 << '\n';

            // Budget progress bar

            cout << "["
                 << string(filled, '#')
                 << string(20 - filled, '-')
                 << "] "
                 << PQgetvalue(row, 0, 4)
                 << "%\n";

            // Budget warning

            cout << "Status    : "
                 << PQgetvalue(row, 0, 6)
                 << '\n';
        }

        // Budget menu

        auto choice = Input::readInt(
            "1. Set or update limit  2. Category budgets  0. Back: ",
            0,2
        );

        if(!choice || *choice == 0){
            return;
        }

        // Category-specific budgets

        if(*choice == 2){
            categoryBudgets(db, userId);
        }

        // Overall monthly budget

        else{
            saveBudget(db, userId, month);
        }
    }
}