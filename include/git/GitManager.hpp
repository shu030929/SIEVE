
#pragma once

#include <filesystem>
#include <string>
#include <vector>
#include <optional>
#include <cstddef>

#include "models/File.hpp"

struct StagedFile
{
    std::filesystem::path path;
    std::string objectId;
    std::string mode;
};

class GitManager
{
private:
    std::filesystem::path rootPath;

    static constexpr std::size_t MAX_FILE_SIZE =
        1024 * 1024;

    std::string runGit(
        const std::vector<std::string>& arguments
    ) const;

public:
    explicit GitManager(
        const std::filesystem::path& path
    );

    const std::filesystem::path& getRootPath() const;

    std::string getName() const;

    std::vector<StagedFile> getStagedFiles() const;

    std::optional<File> readStagedFile(
        const StagedFile& stagedFile
    ) const;
};
