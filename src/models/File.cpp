
#include "models/File.hpp"
#include <algorithm>

File::File(const std::filesystem::path& path,
           const std::string& content)
    : path(path), content(content)
{
}

const std::filesystem::path& File::getPath() const
{
    return path;
}

const std::string& File::getContent() const
{
    return content;
}

std::string File::getName() const
{
    return path.filename().string();
}

std::string File::getExtension() const
{
    return path.extension().string();
}

std::size_t File::getSize() const
{
    return content.size();
}

std::size_t File::getLineCount() const
{
    if (content.empty())
        return 0;

    std::size_t count = std::count(
        content.begin(),
        content.end(),
        '\n'
    );

    return count + (content.back() != '\n');
}

bool File::isEmpty() const
{
    return content.empty();
}
