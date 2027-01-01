#include "Budget.h"
#include "Input.h"
#include <iostream>
#include <string>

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
            "1. Set or update limit  0. Back: ",
            0,
            1
        );

        if(!choice || *choice == 0){
            return;
        }

        saveBudget(db, userId, month);
    }
}