
#include "scanners/PasswordScanner.hpp"

#include <regex>
#include <sstream>

std::string PasswordScanner::getName() const
{
    return "Password Scanner";
}

std::vector<SecurityFinding>
PasswordScanner::scan(const File& file) const
{
    std::vector<SecurityFinding> findings;

    static const std::regex pattern(
        R"rx(\b(?:password|passwd|pwd|db_password|database_password|dbpassword|databasepassword)\b["']?\s*[:=]\s*(["'])([^"'\r\n]+)\1)rx",
        std::regex::icase
    );

    std::istringstream stream(file.getContent());

    std::string line;
    std::size_t lineNumber = 0;

    while (std::getline(stream, line))
    {
        ++lineNumber;

        if (std::regex_search(line, pattern))
        {
            findings.emplace_back(
                "PWD-001",
                file.getPath().string(),
                lineNumber,
                Severity::HIGH,
                "Potential hardcoded password detected.",
                "Use environment variables or a secret manager."
            );
        }
    }

    return findings;
}
