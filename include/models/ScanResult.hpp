
#pragma once

#include <vector>
#include <cstddef>

#include "models/SecurityFinding.hpp"

class ScanResult
{
private:
    std::vector<SecurityFinding> findings;

    std::size_t scannedFiles = 0;
    std::size_t skippedFiles = 0;

    std::size_t totalBytes = 0;
    std::size_t totalLines = 0;

    double elapsedTimeMs = 0.0;

public:
    void addFinding(
        const SecurityFinding& finding
    );

    void addFindings(
        const std::vector<SecurityFinding>& newFindings
    );

    void incrementScannedFiles();
    void incrementSkippedFiles();

    void addBytes(std::size_t bytes);
    void addLines(std::size_t lines);

    void setElapsedTimeMs(double time);

    void sortFindings();

    const std::vector<SecurityFinding>&
    getFindings() const;

    std::size_t getScannedFiles() const;
    std::size_t getSkippedFiles() const;

    std::size_t getTotalBytes() const;
    std::size_t getTotalLines() const;

    std::size_t getTotalFindings() const;

    std::size_t getSeverityCount(
        Severity severity
    ) const;

    double getElapsedTimeMs() const;

    bool hasFindings() const;
};
