
#include <iostream>
#include <filesystem>
#include <exception>

#include "models/File.hpp"
#include "models/Repository.hpp"

int main(int argc, char* argv[])
{
    std::cout << "================================\n";
    std::cout << "          SIEVE v0.1.0\n";
    std::cout << "================================\n";

    try
    {
        std::filesystem::path targetPath =
            argc > 1 ? argv[1] : ".";

        Repository repository(targetPath);

        std::cout << "\n[Repository Information]\n";

        std::cout << "Name: "
                  << repository.getName()
                  << '\n';

        std::cout << "Path: "
                  << repository.getRootPath()
                  << '\n';

        auto paths = repository.getFilePaths();

        std::cout << "Files found: "
                  << paths.size()
                  << '\n';

        std::cout << "\n[File List]\n";

        std::size_t loaded = 0;
        std::size_t skipped = 0;
        std::size_t totalBytes = 0;
        std::size_t totalLines = 0;

        for (const auto& path : paths)
        {
            auto file = repository.readFile(path);

            if (!file.has_value())
            {
                std::cout << "[SKIP] "
                          << path.string()
                          << '\n';

                ++skipped;
                continue;
            }

            std::cout << "[FILE] "
                      << file->getPath().string()
                      << " | "
                      << file->getSize()
                      << " bytes"
                      << " | "
                      << file->getLineCount()
                      << " lines\n";

            ++loaded;

            totalBytes += file->getSize();
            totalLines += file->getLineCount();
        }

        std::cout << "\n[Summary]\n";

        std::cout << "Files loaded: "
                  << loaded << '\n';

        std::cout << "Files skipped: "
                  << skipped << '\n';

        std::cout << "Total bytes: "
                  << totalBytes << '\n';

        std::cout << "Total lines: "
                  << totalLines << '\n';

        std::cout << "\nRepository loading completed.\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << "[ERROR] "
                  << e.what()
                  << '\n';

        return 1;
    }

    return 0;
}
