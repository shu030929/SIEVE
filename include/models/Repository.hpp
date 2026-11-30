
#pragma once

#include <filesystem>
#include <string>
#include <vector>
#include <optional>
#include <cstddef>

#include "models/File.hpp"

class Repository
{
private:
    std::filesystem::path rootPath;

    static constexpr std::size_t MAX_FILE_SIZE =
        1024 * 1024;

    bool shouldSkipDirectory(
        const std::filesystem::path& path
    ) const;

public:
    explicit Repository(
        const std::filesystem::path& path
    );

    const std::filesystem::path& getRootPath() const;

    std::string getName() const;

    std::vector<std::filesystem::path>
    getFilePaths() const;

    std::optional<File> readFile(
        const std::filesystem::path& relativePath
    ) const;
};
