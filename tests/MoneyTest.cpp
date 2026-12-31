#include "Input.h"
#include <iostream>

using namespace std;

int main(){
    // For valid monetary amounts
    if (Input::parseMoney("120") != 12000 ||
        Input::parseMoney("12.5") != 1250 ||
        Input::parseMoney("0.01") != 1 ||
        Input::parseMoney("999999999999.99") != 99999999999999LL)
    {
        cout << "A valid amount was converted incorrectly.\n";
        return 1;
    }

    // For invalid monetary amounts
    for (string text : {
        "",
        "0",
        "0.00",
        "-5",
        "1.239",
        "1e2",
        "abc",
        "5.",
        "1.2.3",
        "1000000000000"
    })
    {
        if (Input::parseMoney(text)){
            cout << "Wrongly accepted [" << text << "]\n";
            return 1;
        }
    }

    cout << "All 14 money checks passed.\n";

    return 0;
}