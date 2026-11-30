
#include "scanners/ConfigScanner.hpp"

#include <regex>
#include <sstream>
#include <set>

std::string ConfigScanner::getName() const
{
    return "Config Scanner";
}

std::vector<SecurityFinding>
ConfigScanner::scan(const File& file) const
{
    std::vector<SecurityFinding> findings;

    const std::string name = file.getName();
    const std::string extension = file.getExtension();

    static const std::set<std::string> safeEnvFiles = {
        ".env.example",
        ".env.sample",
        ".env.template"
    };

    bool isEnvFile =
        name == ".env" ||
        name.rfind(".env.", 0) == 0;

    if (isEnvFile && safeEnvFiles.count(name) == 0)
    {
        findings.emplace_back(
            "CFG-001",
            file.getPath().string(),
            0,
            Severity::MEDIUM,
            "Potentially sensitive environment file.",
            "Ensure this file is not tracked by Git."
        );
    }

    if (name == "credentials.json" ||
        name == "secrets.json")
    {
        findings.emplace_back(
            "CFG-002",
            file.getPath().string(),
            0,
            Severity::MEDIUM,
            "Potentially sensitive credential file.",
            "Keep credential files outside version control."
        );
    }

    static const std::set<std::string> configExtensions = {
        ".json",
        ".yaml",
        ".yml",
        ".toml",
        ".ini",
        ".cfg",
        ".conf",
        ".properties"
    };

    if (!isEnvFile &&
        configExtensions.count(extension) == 0)
    {
        return findings;
    }

    static const std::regex debugPattern(
        R"rx(^\s*["']?debug["']?\s*[:=]\s*(true|1)\b)rx",
        std::regex::icase
    );

    std::istringstream stream(file.getContent());

    std::string line;
    std::size_t lineNumber = 0;

    while (std::getline(stream, line))
    {
        ++lineNumber;

        if (std::regex_search(line, debugPattern))
        {
            findings.emplace_back(
                "CFG-003",
                file.getPath().string(),
                lineNumber,
                Severity::LOW,
                "Debug mode appears to be enabled.",
                "Verify that debug mode is disabled in production."
            );
        }
    }

    return findings;
}
