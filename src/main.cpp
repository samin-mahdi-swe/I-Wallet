#include <iostream>
#include "Input.h"
using namespace std;

int main(){
    while (true){
        cout << "\n========================================\n";
        cout << "              I-WALLET\n";
        cout << "       Smart Budget Management\n";
        cout << "========================================\n";

        cout << "1. About I-Wallet\n";
        cout << "0. Exit\n";

        auto choice = Input::readInt("\nEnter your choice: ", 0, 1);

        if (!choice || *choice == 0){
            break;
        }
        if (*choice == 1){
            cout << "\nI-Wallet is a personal budget management application.\n";
            cout << "It helps users track income, expenses and budgets.\n";
        }
    }

    cout << "\nThank you for using I-Wallet!\n";
    return 0;
}