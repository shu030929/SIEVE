
#pragma once

#include "core/Scanner.hpp"

class EntropyScanner : public Scanner
{
private:
    double threshold;

    double calculateEntropy(
        const std::string& value
    ) const;

    bool isCandidate(
        const std::string& value
    ) const;

public:
    explicit EntropyScanner(
        double threshold = 3.8
    );

    std::string getName() const override;

    std::vector<SecurityFinding> scan(
        const File& file
    ) const override;
};
