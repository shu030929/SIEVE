
#include <iostream>
#include <filesystem>
#include <vector>
#include <memory>
#include <algorithm>
#include <exception>

#include "models/Repository.hpp"
#include "models/SecurityFinding.hpp"
#include "core/Scanner.hpp"
#include "scanners/PasswordScanner.hpp"
#include "scanners/SecretScanner.hpp"

int main(int argc, char* argv[])
{
    std::cout << "================================\n";
    std::cout << "          SIEVE v0.1.0\n";
    std::cout << "      Filter before you commit.\n";
    std::cout << "================================\n";

    try
    {
        std::filesystem::path targetPath =
            argc > 1 ? argv[1] : ".";

        Repository repository(targetPath);

        std::vector<std::unique_ptr<Scanner>> scanners;

        scanners.push_back(
            std::make_unique<PasswordScanner>()
        );

        scanners.push_back(
            std::make_unique<SecretScanner>()
        );

        std::vector<SecurityFinding> allFindings;

        std::size_t scannedFiles = 0;
        std::size_t skippedFiles = 0;

        auto paths = repository.getFilePaths();

        std::cout << "\n[Repository]\n";
        std::cout << "Name: "
                  << repository.getName() << '\n';

        std::cout << "Path: "
                  << repository.getRootPath() << '\n';

        std::cout << "\n[Active Scanners]\n";

        for (const auto& scanner : scanners)
        {
            std::cout << "- "
                      << scanner->getName()
                      << '\n';
        }

        for (const auto& path : paths)
        {
            auto file = repository.readFile(path);

            if (!file.has_value())
            {
                ++skippedFiles;
                continue;
            }

            ++scannedFiles;

            for (const auto& scanner : scanners)
            {
                auto findings = scanner->scan(*file);

                allFindings.insert(
                    allFindings.end(),
                    findings.begin(),
                    findings.end()
                );
            }
        }

        std::sort(
            allFindings.begin(),
            allFindings.end()
        );

        std::cout << "\n[Security Findings]\n";

        if (allFindings.empty())
        {
            std::cout << "No security findings detected.\n";
        }

        for (const auto& finding : allFindings)
        {
            std::cout << "\n["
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
                      << '\n';
        }

        std::cout << "\n[Scan Summary]\n";

        std::cout << "Files scanned: "
                  << scannedFiles << '\n';

        std::cout << "Files skipped: "
                  << skippedFiles << '\n';

        std::cout << "Total findings: "
                  << allFindings.size() << '\n';

        std::cout << "\nScan completed.\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << "[ERROR] "
                  << e.what() << '\n';

        return 1;
    }

    return 0;
}
