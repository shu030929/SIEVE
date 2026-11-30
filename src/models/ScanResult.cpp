
#include "models/ScanResult.hpp"

#include <algorithm>

void ScanResult::addFinding(
    const SecurityFinding& finding
)
{
    findings.push_back(finding);
}

void ScanResult::addFindings(
    const std::vector<SecurityFinding>& newFindings
)
{
    findings.insert(
        findings.end(),
        newFindings.begin(),
        newFindings.end()
    );
}

void ScanResult::incrementScannedFiles()
{
    ++scannedFiles;
}

void ScanResult::incrementSkippedFiles()
{
    ++skippedFiles;
}

void ScanResult::addBytes(std::size_t bytes)
{
    totalBytes += bytes;
}

void ScanResult::addLines(std::size_t lines)
{
    totalLines += lines;
}

void ScanResult::setElapsedTimeMs(double time)
{
    elapsedTimeMs = time;
}

void ScanResult::sortFindings()
{
    std::sort(
        findings.begin(),
        findings.end()
    );
}

const std::vector<SecurityFinding>&
ScanResult::getFindings() const
{
    return findings;
}

std::size_t ScanResult::getScannedFiles() const
{
    return scannedFiles;
}

std::size_t ScanResult::getSkippedFiles() const
{
    return skippedFiles;
}

std::size_t ScanResult::getTotalBytes() const
{
    return totalBytes;
}

std::size_t ScanResult::getTotalLines() const
{
    return totalLines;
}

std::size_t ScanResult::getTotalFindings() const
{
    return findings.size();
}

std::size_t ScanResult::getSeverityCount(
    Severity severity
) const
{
    return std::count_if(
        findings.begin(),
        findings.end(),
        [severity](const SecurityFinding& finding)
        {
            return finding.getSeverity() == severity;
        }
    );
}

double ScanResult::getElapsedTimeMs() const
{
    return elapsedTimeMs;
}

bool ScanResult::hasFindings() const
{
    return !findings.empty();
}
