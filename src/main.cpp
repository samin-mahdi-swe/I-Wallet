#include <iostream>
#include "Input.h"
#include "Database.h"
#include "User.h"

using namespace std;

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

    while(true){
        cout << "\n========================================\n";
        cout << "              I-WALLET\n";
        cout << "       Smart Budget Management\n";
        cout << "========================================\n";

        cout << "1. Register\n";
        cout << "2. About I-Wallet\n";
        cout << "0. Exit\n";

        auto choice = Input::readInt("\nEnter your choice: ", 0, 2);

        if(!choice || *choice == 0){
            break;
        }

        if(*choice == 1){
            User::registerUser(db);
        }
        else if(*choice == 2){
            cout << "\nI-Wallet is a personal budget management application.\n";
            cout << "It helps users track income, expenses and budgets.\n";
        }
    }

    cout << "\nThank you for using I-Wallet!\n";

    return 0;
}