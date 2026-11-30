
#include "models/SecurityFinding.hpp"

SecurityFinding::SecurityFinding(
    const std::string& ruleId,
    const std::string& filePath,
    std::size_t lineNumber,
    Severity severity,
    const std::string& description,
    const std::string& recommendation
)
    : ruleId(ruleId),
      filePath(filePath),
      lineNumber(lineNumber),
      severity(severity),
      description(description),
      recommendation(recommendation)
{
}

const std::string& SecurityFinding::getRuleId() const
{
    return ruleId;
}

const std::string& SecurityFinding::getFilePath() const
{
    return filePath;
}

std::size_t SecurityFinding::getLineNumber() const
{
    return lineNumber;
}

Severity SecurityFinding::getSeverity() const
{
    return severity;
}

const std::string& SecurityFinding::getDescription() const
{
    return description;
}

const std::string& SecurityFinding::getRecommendation() const
{
    return recommendation;
}

std::string SecurityFinding::getSeverityString() const
{
    switch (severity)
    {
        case Severity::LOW:
            return "LOW";

        case Severity::MEDIUM:
            return "MEDIUM";

        case Severity::HIGH:
            return "HIGH";

        case Severity::CRITICAL:
            return "CRITICAL";
    }

    return "UNKNOWN";
}

bool SecurityFinding::operator<(
    const SecurityFinding& other
) const
{
    return static_cast<int>(severity)
         > static_cast<int>(other.severity);
}
