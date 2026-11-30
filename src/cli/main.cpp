
#include <iostream>
#include <filesystem>
#include <memory>
#include <iomanip>
#include <exception>

#include "models/Repository.hpp"
#include "models/ScanResult.hpp"
#include "models/SecurityFinding.hpp"

#include "core/ScanEngine.hpp"

#include "scanners/PasswordScanner.hpp"
#include "scanners/SecretScanner.hpp"
#include "scanners/ConfigScanner.hpp"
#include "scanners/EntropyScanner.hpp"

void printBanner()
{
    std::cout << "================================\n";
    std::cout << "          SIEVE v0.1.0\n";
    std::cout << "      Filter before you commit.\n";
    std::cout << "================================\n";
}

void printFindings(const ScanResult& result)
{
    std::cout << "\n[Security Findings]\n";

    if (!result.hasFindings())
    {
        std::cout
            << "No security findings detected.\n";

        return;
    }

    for (const auto& finding : result.getFindings())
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
}

void printSummary(const ScanResult& result)
{
    std::cout << "\n================================\n";
    std::cout << "          Scan Summary\n";
    std::cout << "================================\n";

    std::cout << "Files scanned:  "
              << result.getScannedFiles()
              << '\n';

    std::cout << "Files skipped:  "
              << result.getSkippedFiles()
              << '\n';

    std::cout << "Total bytes:    "
              << result.getTotalBytes()
              << '\n';

    std::cout << "Total lines:    "
              << result.getTotalLines()
              << '\n';

    std::cout << "Total findings: "
              << result.getTotalFindings()
              << '\n';

    std::cout << "\n[Severity Breakdown]\n";

    std::cout << "CRITICAL: "
              << result.getSeverityCount(
                     Severity::CRITICAL
                 )
              << '\n';

    std::cout << "HIGH:     "
              << result.getSeverityCount(
                     Severity::HIGH
                 )
              << '\n';

    std::cout << "MEDIUM:   "
              << result.getSeverityCount(
                     Severity::MEDIUM
                 )
              << '\n';

    std::cout << "LOW:      "
              << result.getSeverityCount(
                     Severity::LOW
                 )
              << '\n';

    std::cout << "\n[Performance]\n";

    std::cout << "Elapsed time: "
              << std::fixed
              << std::setprecision(3)
              << result.getElapsedTimeMs()
              << " ms\n";

    std::cout << "\nScan completed.\n";
}

int main(int argc, char* argv[])
{
    printBanner();

    try
    {
        std::filesystem::path targetPath =
            argc > 1 ? argv[1] : ".";

        Repository repository(targetPath);

        ScanEngine engine;

        engine.addScanner(
            std::make_unique<PasswordScanner>()
        );

        engine.addScanner(
            std::make_unique<SecretScanner>()
        );

        engine.addScanner(
            std::make_unique<ConfigScanner>()
        );

        engine.addScanner(
            std::make_unique<EntropyScanner>(3.8)
        );

        std::cout << "\n[Repository]\n";

        std::cout << "Name: "
                  << repository.getName()
                  << '\n';

        std::cout << "Path: "
                  << repository.getRootPath()
                  << '\n';

        std::cout << "\n[Active Scanners]\n";

        for (const auto& name :
             engine.getScannerNames())
        {
            std::cout << "- "
                      << name
                      << '\n';
        }

        ScanResult result = engine.run(repository);

        printFindings(result);
        printSummary(result);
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
