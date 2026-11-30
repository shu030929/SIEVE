
#include "models/Repository.hpp"

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <set>

namespace fs = std::filesystem;

Repository::Repository(const fs::path& path)
{
    if (!fs::exists(path))
    {
        throw std::runtime_error(
            "Repository path does not exist."
        );
    }

    if (!fs::is_directory(path))
    {
        throw std::runtime_error(
            "Repository path is not a directory."
        );
    }

    rootPath = fs::canonical(path);
}

const fs::path& Repository::getRootPath() const
{
    return rootPath;
}

std::string Repository::getName() const
{
    return rootPath.filename().string();
}

bool Repository::shouldSkipDirectory(
    const fs::path& path
) const
{
    static const std::set<std::string> ignoredDirectories = {
        ".git",
        "build",
        "node_modules",
        ".idea",
        ".gradle",
        ".venv",
        "__pycache__"
    };

    return ignoredDirectories.count(
        path.filename().string()
    ) > 0;
}

std::vector<fs::path>
Repository::getFilePaths() const
{
    std::vector<fs::path> files;

    for (auto it = fs::recursive_directory_iterator(rootPath);
         it != fs::recursive_directory_iterator();
         ++it)
    {
        const auto& entry = *it;

        if (entry.is_symlink())
        {
            continue;
        }

        if (entry.is_directory())
        {
            if (shouldSkipDirectory(entry.path()))
            {
                it.disable_recursion_pending();
            }

            continue;
        }

        if (!entry.is_regular_file())
        {
            continue;
        }

        files.push_back(
            entry.path().lexically_relative(rootPath)
        );
    }

    std::sort(files.begin(), files.end());

    return files;
}

std::optional<File> Repository::readFile(
    const fs::path& relativePath
) const
{
    if (relativePath.empty() || relativePath.is_absolute())
    {
        throw std::runtime_error("Invalid relative path.");
    }

    fs::path fullPath = rootPath;

    for (const auto& component : relativePath)
    {
        if (component == "..")
        {
            throw std::runtime_error("Invalid file path.");
        }

        fullPath /= component;

        if (fs::is_symlink(fullPath))
        {
            return std::nullopt;
        }
    }

    if (!fs::is_regular_file(fullPath))
    {
        return std::nullopt;
    }

    if (fs::file_size(fullPath) > MAX_FILE_SIZE)
    {
        return std::nullopt;
    }

    std::ifstream input(fullPath, std::ios::binary);

    if (!input.is_open())
    {
        throw std::runtime_error(
            "Failed to open file: " +
            relativePath.string()
        );
    }

    std::string content;
    char buffer[8192];

    while (input.read(buffer, sizeof(buffer)) ||
           input.gcount() > 0)
    {
        content.append(
            buffer,
            static_cast<std::size_t>(input.gcount())
        );

        if (content.size() > MAX_FILE_SIZE)
        {
            return std::nullopt;
        }
    }

    if (input.bad() || !input.eof())
    {
        throw std::runtime_error(
            "Failed to read file: " +
            relativePath.string()
        );
    }

    if (content.find('\0') != std::string::npos)
    {
        return std::nullopt;
    }

    return File(relativePath, content);
}
