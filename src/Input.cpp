#include "Input.h"
#include <iostream>
#include <sstream>

using namespace std;

optional<int> Input::readInt(
    const string& prompt,
    int minimum,
    int maximum
)
{
    string line;

    while (true){
        cout << prompt;

        if (!getline(cin, line)){
            return nullopt;
        }

        istringstream input(line);

        int number;
        char extra;

        if ((input >> number) && !(input >> extra) && number >= minimum && number <= maximum){
            return number;
        }

        cout << "Please enter a whole number from "
             << minimum << " to " << maximum << ".\n";
    }
}