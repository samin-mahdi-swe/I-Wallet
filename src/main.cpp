#include <iostream>
#include <string>
using namespace std;

int main(){
    string choice;
    while (true){

        cout << "\n========================================\n";
        cout << "              I-WALLET\n";
        cout << "       Smart Budget Management\n";
        cout << "========================================\n";

        cout << "1. About I-Wallet\n";
        cout << "0. Exit\n";

        cout << "\nEnter your choice: ";

        if (!getline(cin, choice)){
            break;
        }

        if (choice == "1"){
            cout << "\nI-Wallet is a personal budget management application.\n";
            cout << "It helps users track income, expenses and budgets.\n";
        }
        else if (choice == "0"){
            break;
        }
        else{
            cout << "\nInvalid choice! Please try again.\n";
        }
    }

    cout << "\nThank you for using I-Wallet!\n";
    return 0;
}