
#pragma once

#include "core/Scanner.hpp"

class PasswordScanner : public Scanner
{
public:
    std::string getName() const override;

    std::vector<SecurityFinding> scan(
        const File& file
    ) const override;
};
