
#pragma once

#include <string>
#include <cstddef>

enum class Severity
{
    LOW = 1,
    MEDIUM = 2,
    HIGH = 3,
    CRITICAL = 4
};

class SecurityFinding
{
private:
    std::string ruleId;
    std::string filePath;
    std::size_t lineNumber;
    Severity severity;
    std::string description;
    std::string recommendation;

public:
    SecurityFinding(
        const std::string& ruleId,
        const std::string& filePath,
        std::size_t lineNumber,
        Severity severity,
        const std::string& description,
        const std::string& recommendation
    );

    const std::string& getRuleId() const;
    const std::string& getFilePath() const;
    std::size_t getLineNumber() const;
    Severity getSeverity() const;

    const std::string& getDescription() const;
    const std::string& getRecommendation() const;

    std::string getSeverityString() const;

    bool operator<(const SecurityFinding& other) const;
};
