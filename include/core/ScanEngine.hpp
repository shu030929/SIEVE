
#pragma once

#include <memory>
#include <vector>
#include <string>

#include "core/Scanner.hpp"
#include "models/Repository.hpp"
#include "models/ScanResult.hpp"
#include "git/GitManager.hpp"

class ScanEngine
{
private:
    std::vector<std::unique_ptr<Scanner>> scanners;

    void scanFile(
        const File& file,
        ScanResult& result
    ) const;

public:
    void addScanner(
        std::unique_ptr<Scanner> scanner
    );

    std::vector<std::string>
    getScannerNames() const;

    ScanResult run(
        const Repository& repository
    ) const;

    ScanResult runStaged(
        const GitManager& gitManager
    ) const;
};
