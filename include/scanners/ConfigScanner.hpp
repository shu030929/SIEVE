
#pragma once

#include "core/Scanner.hpp"

class ConfigScanner : public Scanner
{
public:
    std::string getName() const override;

    std::vector<SecurityFinding> scan(
        const File& file
    ) const override;
};
