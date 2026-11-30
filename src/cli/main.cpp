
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
#include "scanners/ConfigScanner.hpp"
#include "scanners/EntropyScanner.hpp"

int main(int argc, char* argv[])
{
    std::cout << "================================\n";
    std::cout << "          SIEVE v0.1.0\n";
    std::cout << "      Filter before you commit.\n";
    std::cout << "================================\n";

    try
    {
        // 1. Set repository path
        std::filesystem::path targetPath =
            argc > 1 ? argv[1] : ".";

        Repository repository(targetPath);

        // 2. Register scanner modules
        std::vector<std::unique_ptr<Scanner>> scanners;

        scanners.push_back(
            std::make_unique<PasswordScanner>()
        );

        scanners.push_back(
            std::make_unique<SecretScanner>()
        );

        scanners.push_back(
            std::make_unique<ConfigScanner>()
        );

        scanners.push_back(
            std::make_unique<EntropyScanner>(3.8)
        );

        // 3. Initialize scan statistics
        std::vector<SecurityFinding> allFindings;

        std::size_t scannedFiles = 0;
        std::size_t skippedFiles = 0;

        auto paths = repository.getFilePaths();

        // 4. Display repository information
        std::cout << "\n[Repository]\n";

        std::cout << "Name: "
                  << repository.getName() << '\n';

        std::cout << "Path: "
                  << repository.getRootPath() << '\n';

        std::cout << "Files found: "
                  << paths.size() << '\n';

        // 5. Display active scanners
        std::cout << "\n[Active Scanners]\n";

        for (const auto& scanner : scanners)
        {
            std::cout << "- "
                      << scanner->getName()
                      << '\n';
        }

        // 6. Scan repository files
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

        // 7. Sort findings by severity
        std::sort(
            allFindings.begin(),
            allFindings.end()
        );

        // 8. Display security findings
        std::cout << "\n[Security Findings]\n";

        if (allFindings.empty())
        {
            std::cout
                << "No security findings detected.\n";
        }

        for (const auto& finding : allFindings)
        {
            std::cout << "\n["
                      << finding.getSeverityString()
                      << "] "
                      << finding.getRuleId()
                      << '\n';

            std::cout << "File: "
                      << finding.getFilePath();

            if (finding.getLineNumber() > 0)
            {
                std::cout << ":"
                          << finding.getLineNumber();
            }

            std::cout << '\n';

            std::cout << "Description: "
                      << finding.getDescription()
                      << '\n';

            std::cout << "Recommendation: "
                      << finding.getRecommendation()
                      << '\n';
        }

        // 9. Count findings by severity
        std::size_t criticalCount = 0;
        std::size_t highCount = 0;
        std::size_t mediumCount = 0;
        std::size_t lowCount = 0;

        for (const auto& finding : allFindings)
        {
            switch (finding.getSeverity())
            {
                case Severity::CRITICAL:
                    ++criticalCount;
                    break;

                case Severity::HIGH:
                    ++highCount;
                    break;

                case Severity::MEDIUM:
                    ++mediumCount;
                    break;

                case Severity::LOW:
                    ++lowCount;
                    break;
            }
        }

        // 10. Display scan summary
        std::cout << "\n================================\n";
        std::cout << "          Scan Summary\n";
        std::cout << "================================\n";

        std::cout << "Files scanned:  "
                  << scannedFiles << '\n';

        std::cout << "Files skipped:  "
                  << skippedFiles << '\n';

        std::cout << "Total findings: "
                  << allFindings.size() << '\n';

        std::cout << "\n[Severity Breakdown]\n";

        std::cout << "CRITICAL: "
                  << criticalCount << '\n';

        std::cout << "HIGH:     "
                  << highCount << '\n';

        std::cout << "MEDIUM:   "
                  << mediumCount << '\n';

        std::cout << "LOW:      "
                  << lowCount << '\n';

        std::cout << "\nScan completed.\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << "[ERROR] "
                  << e.what()
                  << '\n';

        return 1;
    }

    return 0;
}
