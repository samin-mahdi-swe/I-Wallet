#include "Input.h"
#include <iostream>
#include <sstream>
#include <regex>

using namespace std;

optional<int> Input::readInt(const string& prompt,
                            int minimum,int maximum){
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

optional<long long> Input::parseMoney(const string& text){
    static const regex pattern(
        R"(([0-9]{1,12})(?:\.([0-9]{1,2}))?)"
    );

    smatch parts;

    if (!regex_match(text, parts, pattern)){
        return nullopt;
    }

    long long taka = stoll(parts[1].str());

    string fraction = parts[2].str();

    fraction.resize(2, '0');

    long long poisha = taka * 100 + stoll(fraction);

    if (poisha == 0){
        return nullopt;
    }

    return poisha;
}

optional<long long> Input::readMoney(const string& prompt){
    string line;

    while (true){
        cout << prompt;

        if (!getline(cin, line)){
            return nullopt;
        }

        auto amount = parseMoney(line);

        if (amount){
            return amount;
        }

        cout << "Enter a positive amount like 120 or 120.50.\n";
    }
}

// Validate calendar date in YYYY-MM-DD

bool Input::isValidDate(const string& date){

    static const regex datePattern(
        R"(([1-9][0-9]{3})-([0-9]{2})-([0-9]{2}))"
    );

    smatch dateParts;

    if(!regex_match(date, dateParts, datePattern)){
        return false;
    }

    int year = stoi(dateParts[1].str());

    int month = stoi(dateParts[2].str());

    int day = stoi(dateParts[3].str());


    if(month < 1 || month > 12){
        return false;
    }

    int daysInMonth[] = {
        31, 28, 31, 30,
        31, 30, 31, 31,
        30, 31, 30, 31
    };

    bool isLeapYear =
        year % 400 == 0 ||
        (year % 4 == 0 && year % 100 != 0);

    if(isLeapYear){
        daysInMonth[1] = 29;
    }

    return day >= 1 &&
           day <= daysInMonth[month - 1];
}