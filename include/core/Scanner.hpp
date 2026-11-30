#pragma once

#include <string>
#include <vector>

#include "models/File.hpp"
#include "models/SecurityFinding.hpp"

class Scanner
{
public:
    virtual std::string getName() const = 0;

    virtual std::vector<SecurityFinding> scan(
        const File& file
    ) const = 0;

    virtual ~Scanner() = default;
};
