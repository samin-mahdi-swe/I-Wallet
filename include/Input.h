#ifndef IWALLET_INPUT_H
#define IWALLET_INPUT_H

#include <optional>
#include <string>
class Input{
public:
    static std::optional<int> readInt(
        const std::string& prompt,
        int minimum,
        int maximum
    );
};

#endif