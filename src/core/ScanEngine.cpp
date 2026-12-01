
#include "core/ScanEngine.hpp"

#include <chrono>
#include <utility>
#include <stdexcept>

void ScanEngine::addScanner(
    std::unique_ptr<Scanner> scanner
)
{
    if (!scanner)
    {
        throw std::invalid_argument(
            "Scanner cannot be null."
        );
    }

    scanners.push_back(std::move(scanner));
}

std::vector<std::string>
ScanEngine::getScannerNames() const
{
    std::vector<std::string> names;

    for (const auto& scanner : scanners)
    {
        names.push_back(scanner->getName());
    }

    return names;
}

void ScanEngine::scanFile(
    const File& file,
    ScanResult& result
) const
{
    result.incrementScannedFiles();

    result.addBytes(file.getSize());
    result.addLines(file.getLineCount());

    for (const auto& scanner : scanners)
    {
        auto findings = scanner->scan(file);

        result.addFindings(findings);
    }
}

ScanResult ScanEngine::run(
    const Repository& repository
) const
{
    if (scanners.empty())
    {
        throw std::runtime_error(
            "No scanners registered."
        );
    }

    ScanResult result;

    const auto start =
        std::chrono::steady_clock::now();

    const auto paths =
        repository.getFilePaths();

    for (const auto& path : paths)
    {
        auto file = repository.readFile(path);

        if (!file.has_value())
        {
            result.incrementSkippedFiles();
            continue;
        }

        scanFile(*file, result);
    }

    result.sortFindings();

    const auto end =
        std::chrono::steady_clock::now();

    const std::chrono::duration<double, std::milli>
        elapsed = end - start;

    result.setElapsedTimeMs(elapsed.count());

    return result;
}

ScanResult ScanEngine::runStaged(
    const GitManager& gitManager
) const
{
    if (scanners.empty())
    {
        throw std::runtime_error(
            "No scanners registered."
        );
    }

    ScanResult result;

    const auto start =
        std::chrono::steady_clock::now();

    const auto stagedFiles =
        gitManager.getStagedFiles();

    for (const auto& stagedFile : stagedFiles)
    {
        auto file =
            gitManager.readStagedFile(stagedFile);

        if (!file.has_value())
        {
            result.incrementSkippedFiles();
            continue;
        }

        scanFile(*file, result);
    }

    result.sortFindings();

    const auto end =
        std::chrono::steady_clock::now();

    const std::chrono::duration<double, std::milli>
        elapsed = end - start;

    result.setElapsedTimeMs(elapsed.count());

    return result;
}
