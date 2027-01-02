#ifndef IWALLET_INPUT_H
#define IWALLET_INPUT_H

#include <optional>
#include <string>

using namespace std;

class Input
{
public:
    static optional<int> readInt(
        const string& prompt,
        int minimum,
        int maximum
    );

    static optional<long long> parseMoney(
        const string& text
    );

    static optional<long long> readMoney(
        const string& prompt
    );

    static bool isValidDate(
        const string& date
    );
};

#endif