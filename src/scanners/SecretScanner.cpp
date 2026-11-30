
#include "scanners/SecretScanner.hpp"

#include <regex>
#include <sstream>

std::string SecretScanner::getName() const
{
    return "Secret Scanner";
}

std::vector<SecurityFinding>
SecretScanner::scan(const File& file) const
{
    std::vector<SecurityFinding> findings;

    static const std::regex secretPattern(
        R"rx(\b(?:api[_-]?key|access[_-]?token|auth[_-]?token|secret[_-]?key|client[_-]?secret|token)\b["']?\s*[:=]\s*(["'])([^"'\r\n]+)\1)rx",
        std::regex::icase
    );

    static const std::regex privateKeyPattern(
        R"(-----BEGIN (RSA |EC |OPENSSH |DSA |ENCRYPTED )?PRIVATE KEY-----)"
    );

    std::istringstream stream(file.getContent());

    std::string line;
    std::size_t lineNumber = 0;

    while (std::getline(stream, line))
    {
        ++lineNumber;

        if (std::regex_search(line, secretPattern))
        {
            findings.emplace_back(
                "SEC-001",
                file.getPath().string(),
                lineNumber,
                Severity::HIGH,
                "Potential hardcoded secret or token detected.",
                "Store credentials securely outside source code."
            );
        }

        if (std::regex_search(line, privateKeyPattern))
        {
            findings.emplace_back(
                "SEC-002",
                file.getPath().string(),
                lineNumber,
                Severity::CRITICAL,
                "Potential private key detected.",
                "Remove the key and rotate it if exposed."
            );
        }
    }

    return findings;
}
