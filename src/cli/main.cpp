
#include <iostream>
#include <filesystem>
#include <memory>
#include <iomanip>
#include <exception>
#include <string>

#include "models/Repository.hpp"
#include "models/ScanResult.hpp"
#include "models/SecurityFinding.hpp"

#include "core/ScanEngine.hpp"
#include "git/GitManager.hpp"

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
              << result.getScannedFiles() << '\n';

    std::cout << "Files skipped:  "
              << result.getSkippedFiles() << '\n';

    std::cout << "Total bytes:    "
              << result.getTotalBytes() << '\n';

    std::cout << "Total lines:    "
              << result.getTotalLines() << '\n';

    std::cout << "Total findings: "
              << result.getTotalFindings() << '\n';

    std::cout << "\n[Severity Breakdown]\n";

    std::cout << "CRITICAL: "
              << result.getSeverityCount(
                     Severity::CRITICAL
                 ) << '\n';

    std::cout << "HIGH:     "
              << result.getSeverityCount(
                     Severity::HIGH
                 ) << '\n';

    std::cout << "MEDIUM:   "
              << result.getSeverityCount(
                     Severity::MEDIUM
                 ) << '\n';

    std::cout << "LOW:      "
              << result.getSeverityCount(
                     Severity::LOW
                 ) << '\n';

    std::cout << "\n[Performance]\n";

    std::cout << "Elapsed time: "
              << std::fixed
              << std::setprecision(3)
              << result.getElapsedTimeMs()
              << " ms\n";
}

int main(int argc, char* argv[])
{
    printBanner();

    try
    {
        bool stagedMode = false;

        std::filesystem::path targetPath = ".";

        bool pathSpecified = false;

        for (int i = 1; i < argc; ++i)
        {
            std::string argument = argv[i];

            if (argument == "--staged")
            {
                stagedMode = true;
            }
            else if (argument == "--help")
            {
                std::cout << "\nUsage:\n";
                std::cout << "  sieve [path]\n";
                std::cout << "  sieve --staged [path]\n";

                return 0;
            }
            else if (argument.rfind("-", 0) == 0)
            {
                std::cerr << "Unknown option: "
                          << argument << '\n';

                return 2;
            }
            else
            {
                if (pathSpecified)
                {
                    std::cerr
                        << "Too many path arguments.\n";

                    return 2;
                }

                targetPath = argument;
                pathSpecified = true;
            }
        }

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

        std::cout << "\n[Scan Mode]\n";

        std::cout << (
            stagedMode
                ? "GIT STAGED SCAN"
                : "FULL DIRECTORY SCAN"
        ) << '\n';

        std::cout << "\n[Active Scanners]\n";

        for (const auto& name :
             engine.getScannerNames())
        {
            std::cout << "- " << name << '\n';
        }

        ScanResult result;

        if (stagedMode)
        {
            GitManager gitManager(targetPath);

            std::cout << "\n[Repository]\n";

            std::cout << "Name: "
                      << gitManager.getName()
                      << '\n';

            std::cout << "Path: "
                      << gitManager.getRootPath()
                      << '\n';

            result = engine.runStaged(gitManager);
        }
        else
        {
            Repository repository(targetPath);

            std::cout << "\n[Repository]\n";

            std::cout << "Name: "
                      << repository.getName()
                      << '\n';

            std::cout << "Path: "
                      << repository.getRootPath()
                      << '\n';

            result = engine.run(repository);
        }

        printFindings(result);
        printSummary(result);

        bool shouldBlock =
            result.getSeverityCount(
                Severity::CRITICAL
            ) > 0 ||
            result.getSeverityCount(
                Severity::HIGH
            ) > 0;

        std::cout << "\n[Result]\n";

        if (stagedMode &&
            result.getSkippedFiles() > 0)
        {
            std::cout << "Status: INCOMPLETE\n";
            std::cout
                << "Some staged files could not be scanned.\n";

            return 2;
        }

        if (shouldBlock)
        {
            std::cout << "Status: FAILED\n";
        }
        else
        {
            std::cout << "Status: PASSED\n";
        }

        std::cout << "\nScan completed.\n";

        return shouldBlock ? 1 : 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "[ERROR] "
                  << e.what()
                  << '\n';

        return 2;
    }
}
