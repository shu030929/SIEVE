
#include "git/GitManager.hpp"

#include <unistd.h>
#include <sys/wait.h>

#include <cerrno>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;

GitManager::GitManager(const fs::path& path)
{
    if (!fs::is_directory(path))
    {
        throw std::runtime_error(
            "Repository path does not exist."
        );
    }

    rootPath = fs::canonical(path);

    std::string root = runGit({
        "rev-parse",
        "--show-toplevel"
    });

    if (!root.empty() && root.back() == '\n')
    {
        root.pop_back();
    }

    if (root.empty())
    {
        throw std::runtime_error(
            "Invalid Git repository."
        );
    }

    rootPath = root;
}

const fs::path& GitManager::getRootPath() const
{
    return rootPath;
}

std::string GitManager::getName() const
{
    return rootPath.filename().string();
}

std::string GitManager::runGit(
    const std::vector<std::string>& arguments
) const
{
    std::vector<std::string> command = {
        "git",
        "--no-replace-objects",
        "-C",
        rootPath.string()
    };

    command.insert(
        command.end(),
        arguments.begin(),
        arguments.end()
    );

    std::vector<char*> argv;

    for (auto& argument : command)
    {
        argv.push_back(argument.data());
    }

    argv.push_back(nullptr);

    int pipefd[2];

    if (pipe(pipefd) == -1)
    {
        throw std::runtime_error(
            "Failed to create process pipe."
        );
    }

    pid_t pid = fork();

    if (pid == -1)
    {
        close(pipefd[0]);
        close(pipefd[1]);

        throw std::runtime_error(
            "Failed to create Git process."
        );
    }

    if (pid == 0)
    {
        close(pipefd[0]);

        if (dup2(pipefd[1], STDOUT_FILENO) == -1)
        {
            _exit(126);
        }

        close(pipefd[1]);

        execvp(argv[0], argv.data());

        _exit(127);
    }

    close(pipefd[1]);

    std::string output;
    char buffer[8192];

    constexpr std::size_t MAX_OUTPUT =
        16 * 1024 * 1024;

    bool outputTooLarge = false;
    bool readFailed = false;

    while (true)
    {
        ssize_t bytesRead = read(
            pipefd[0],
            buffer,
            sizeof(buffer)
        );

        if (bytesRead == 0)
        {
            break;
        }

        if (bytesRead < 0)
        {
            if (errno == EINTR)
                continue;

            readFailed = true;
            break;
        }

        if (!outputTooLarge)
        {
            if (output.size() +
                static_cast<std::size_t>(bytesRead)
                > MAX_OUTPUT)
            {
                outputTooLarge = true;
            }
            else
            {
                output.append(
                    buffer,
                    static_cast<std::size_t>(bytesRead)
                );
            }
        }
    }

    close(pipefd[0]);

    int status = 0;
    pid_t waited;

    do
    {
        waited = waitpid(pid, &status, 0);
    }
    while (waited == -1 && errno == EINTR);

    if (waited == -1 ||
        !WIFEXITED(status) ||
        WEXITSTATUS(status) != 0 ||
        readFailed)
    {
        throw std::runtime_error(
            "Git command failed."
        );
    }

    if (outputTooLarge)
    {
        throw std::runtime_error(
            "Git command output exceeds size limit."
        );
    }

    return output;
}

std::vector<StagedFile>
GitManager::getStagedFiles() const
{
    if (!runGit({
        "ls-files",
        "--unmerged",
        "-z"
    }).empty())
    {
        throw std::runtime_error(
            "Unresolved merge conflicts in Git index."
        );
    }

    std::string output = runGit({
        "diff",
        "--cached",
        "--raw",
        "-z",
        "--no-renames",
        "--no-abbrev",
        "--no-ext-diff",
        "--no-textconv",
        "--no-color",
        "--ignore-submodules=none",
        "--diff-filter=AMT",
        "--"
    });

    std::vector<StagedFile> files;

    std::istringstream stream(output);

    std::string metadata;
    std::string filePath;

    while (std::getline(stream, metadata, '\0'))
    {
        if (!std::getline(stream, filePath, '\0'))
        {
            throw std::runtime_error(
                "Invalid Git diff output."
            );
        }

        std::istringstream fields(metadata);

        std::string oldMode;
        std::string newMode;
        std::string oldObjectId;
        std::string newObjectId;
        std::string status;

        if (!(fields >> oldMode
                     >> newMode
                     >> oldObjectId
                     >> newObjectId
                     >> status))
        {
            throw std::runtime_error(
                "Failed to parse staged file metadata."
            );
        }

        files.push_back({
            fs::path(filePath),
            newObjectId,
            newMode
        });
    }

    return files;
}

std::optional<File> GitManager::readStagedFile(
    const StagedFile& stagedFile
) const
{
    // Only regular files are supported.
    if (stagedFile.mode != "100644" &&
        stagedFile.mode != "100755")
    {
        return std::nullopt;
    }

    std::string sizeOutput = runGit({
        "cat-file",
        "-s",
        stagedFile.objectId
    });

    auto fileSize = std::stoull(sizeOutput);

    if (fileSize > MAX_FILE_SIZE)
    {
        return std::nullopt;
    }

    std::string content = runGit({
        "cat-file",
        "blob",
        stagedFile.objectId
    });

    if (content.size() > MAX_FILE_SIZE)
    {
        return std::nullopt;
    }

    // Skip potential binary files.
    if (content.find('\0') != std::string::npos)
    {
        return std::nullopt;
    }

    return File(
        stagedFile.path,
        content
    );
}
