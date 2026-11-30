
#pragma once

#include <string>
#include <filesystem>
#include <cstddef>

class File
{
private:
    std::filesystem::path path;
    std::string content;

public:
    File(const std::filesystem::path& path,
         const std::string& content);

    const std::filesystem::path& getPath() const;
    const std::string& getContent() const;

    std::string getName() const;
    std::string getExtension() const;

    std::size_t getSize() const;
    std::size_t getLineCount() const;

    bool isEmpty() const;
};
