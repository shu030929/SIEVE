
#include "scanners/EntropyScanner.hpp"

#include <cmath>
#include <map>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <cctype>

EntropyScanner::EntropyScanner(double threshold)
    : threshold(threshold)
{
    if (!std::isfinite(threshold) ||
        threshold < 0.0 || threshold > 7.0)
    {
        throw std::invalid_argument(
            "Invalid entropy threshold."
        );
    }
}

std::string EntropyScanner::getName() const
{
    return "Entropy Scanner";
}

double EntropyScanner::calculateEntropy(
    const std::string& value
) const
{
    if (value.empty())
    {
        return 0.0;
    }

    std::map<char, std::size_t> frequencies;

    for (char character : value)
    {
        ++frequencies[character];
    }

    double entropy = 0.0;

    for (const auto& entry : frequencies)
    {
        double probability =
            static_cast<double>(entry.second) /
            static_cast<double>(value.size());

        entropy -= probability *
                   std::log2(probability);
    }

    return entropy;
}

bool EntropyScanner::isCandidate(
    const std::string& value
) const
{
    if (value.size() < 20 ||
        value.size() > 128)
    {
        return false;
    }

    bool hasUpper = false;
    bool hasLower = false;
    bool hasDigit = false;

    for (unsigned char character : value)
    {
        if (std::isupper(character))
            hasUpper = true;

        if (std::islower(character))
            hasLower = true;

        if (std::isdigit(character))
            hasDigit = true;
    }

    return hasUpper && hasLower && hasDigit;
}

std::vector<SecurityFinding>
EntropyScanner::scan(const File& file) const
{
    std::vector<SecurityFinding> findings;

    static const std::regex pattern(
        R"rx((["'])([A-Za-z0-9_+/=-]{20,128})\1)rx"
    );

    std::istringstream stream(file.getContent());

    std::string line;
    std::size_t lineNumber = 0;

    while (std::getline(stream, line))
    {
        ++lineNumber;

        auto begin = std::sregex_iterator(
            line.begin(),
            line.end(),
            pattern
        );

        auto end = std::sregex_iterator();

        for (auto it = begin; it != end; ++it)
        {
            std::string candidate = (*it)[2].str();

            if (!isCandidate(candidate))
            {
                continue;
            }

            double entropy =
                calculateEntropy(candidate);

            if (entropy >= threshold)
            {
                findings.emplace_back(
                    "ENT-001",
                    file.getPath().string(),
                    lineNumber,
                    Severity::MEDIUM,
                    "High-entropy string detected. "
                    "Entropy: " + std::to_string(entropy),
                    "Verify whether this string contains "
                    "sensitive information."
                );

                break;
            }
        }
    }

    return findings;
}
