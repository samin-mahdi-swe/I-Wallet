#include "Input.h"
#include <iostream>
#include <string>
#include <vector>

using namespace std;

int main(){

    // Valid calendar dates

    vector<string> validDates = {
        "2027-01-01",
        "2026-12-31",
        "2024-02-29",
        "2000-02-29",
        "2025-02-28",
        "2026-04-30",
        "2026-06-30",
        "2026-09-30",
        "2026-11-30",
        "2028-02-29",
        "2400-02-29",
        "9999-12-31"
    };

    // Invalid

    vector<string> invalidDates = {
        "",
        "abc",
        "0000-01-01",
        "2027-00-01",
        "2027-13-01",
        "2027-01-00",
        "2027-01-32",
        "2027-02-29",
        "2024-02-30",
        "1900-02-29",
        "2100-02-29",
        "2026-04-31",
        "2026-06-31",
        "2026-09-31",
        "2026-11-31",
        "2027-1-01",
        "2027-01-1",
        "01-01-2027",
        "2027/01/01",
        "2027-01-01abc",
        " 2027-01-01",
        "2027-01-01 "
    };

    int passedTests = 0;

    // Check valid dates

    for(const string& date : validDates){

        if(!Input::isValidDate(date)){
            cerr << "Incorrectly rejected valid date: "
                 << date << '\n';

            return 1;
        }

        passedTests++;
    }

    // Invalid

    for(const string& date : invalidDates){

        if(Input::isValidDate(date)){
            cerr << "Incorrectly accepted invalid date: "
                 << date << '\n';

            return 1;
        }

        passedTests++;
    }

    cout << "All " << passedTests
         << " date validation checks passed.\n";

    return 0;
}