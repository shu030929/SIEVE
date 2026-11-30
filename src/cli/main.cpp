
#include <iostream>
#include <vector>
#include <algorithm>

#include "models/File.hpp"
#include "models/SecurityFinding.hpp"

int main()
{
    std::cout << "================================\n";
    std::cout << "          SIEVE v0.1.0\n";
    std::cout << "================================\n";

    File file(
        "src/config.cpp",
        "string password = \"example123\";\n"
    );

    std::cout << "\n[File Information]\n";

    std::cout << "Name: "
              << file.getName() << '\n';

    std::cout << "Extension: "
              << file.getExtension() << '\n';

    std::cout << "Size: "
              << file.getSize() << " bytes\n";

    std::cout << "Lines: "
              << file.getLineCount() << '\n';

    std::vector<SecurityFinding> findings;

    findings.emplace_back(
        "SEC-001",
        "src/config.cpp",
        1,
        Severity::HIGH,
        "Hardcoded password detected.",
        "Use environment variables."
    );

    findings.emplace_back(
        "CFG-001",
        "settings.json",
        5,
        Severity::LOW,
        "Debug mode enabled.",
        "Disable debug mode in production."
    );

    findings.emplace_back(
        "SEC-002",
        "src/token.cpp",
        8,
        Severity::CRITICAL,
        "Potential access token detected.",
        "Revoke exposed tokens and store them securely."
    );

    std::sort(findings.begin(), findings.end());

    std::cout << "\n[Security Findings]\n";

    for (const auto& finding : findings)
    {
        std::cout << "[" 
                  << finding.getSeverityString()
                  << "] "
                  << finding.getRuleId()
                  << '\n';

        std::cout << "File: "
                  << finding.getFilePath()
                  << ":"
                  << finding.getLineNumber()
                  << '\n';

        std::cout << "Description: "
                  << finding.getDescription()
                  << '\n';

        std::cout << "Recommendation: "
                  << finding.getRecommendation()
                  << "\n\n";
    }

    return 0;
}
