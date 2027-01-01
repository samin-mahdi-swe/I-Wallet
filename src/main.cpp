#include <iostream>
#include "Input.h"
#include "Database.h"
#include "User.h"
#include "Category.h"

using namespace std;

// Dashboard for logged-in users

void dashboard(Database& db, const User& user){
    while(true){
        cout << "\nWelcome, " << user.getName() << "!\n";

        cout << "1. View Profile\n";
        cout << "2. View Categories\n";
        cout << "3. Logout\n";

        auto choice = Input::readInt("Enter your choice: ", 1, 3);

        if(!choice){
            return;
        }

        if(*choice == 2){
            Category::showAll(db, user);
            continue;
        }

        if(*choice == 3){
            cout << "Logged out successfully.\n";
            return;
        }

        cout << "\n=== MY PROFILE ===\n";

        cout << "User ID: " << user.getId() << '\n';
        cout << "Full name: " << user.getName() << '\n';
        cout << "Username: " << user.getUsername() << '\n';
    }
}

int main(){
    Database db("dbname=iwallet_dev user=iwallet_app connect_timeout=5");

    if(!db.isConnected()){
        cerr << "Database connection failed.\n";
        cerr << db.errorMessage() << '\n';
        return 1;
    }

    auto result = db.execute(
        "SELECT current_database(), current_user, "
        "EXISTS(SELECT 1 FROM pg_extension WHERE extname = $1)",
        {"pgcrypto"}
    );

    if(!result || PQresultStatus(result.get()) != PGRES_TUPLES_OK ||
       PQntuples(result.get()) != 1){
        cerr << "Database check failed.\n";
        return 1;
    }

    cout << "Database: " << PQgetvalue(result.get(), 0, 0) << '\n';

    cout << "Role: " << PQgetvalue(result.get(), 0, 1) << '\n';

    string installed = PQgetvalue(result.get(), 0, 2);

    if(installed != "t"){
        cerr << "pgcrypto is missing. Run sql/01_setup.sql as postgres.\n";
        return 1;
    }

    cout << "pgcrypto: installed\n";

    // Welcome menu

    while(true){
        cout << "\n========================================\n";
        cout << "              I-WALLET\n";
        cout << "       Smart Budget Management\n";
        cout << "========================================\n";

        cout << "1. Register\n";
        cout << "2. Login\n";
        cout << "3. About I-Wallet\n";
        cout << "0. Exit\n";

        auto choice = Input::readInt("\nEnter your choice: ", 0, 3);

        if(!choice || *choice == 0){
            break;
        }

        if(*choice == 1){
            User::registerUser(db);
        }
        else if(*choice == 2){
            auto user = User::login(db);

            if(user){
                dashboard(db,*user);
            }
        }
        else if(*choice == 3){
            cout << "\nI-Wallet is a personal budget management application.\n";
            cout << "It helps users track income, expenses and budgets.\n";
        }
    }

    cout << "\nThank you for using I-Wallet!\n";

    return 0;
}