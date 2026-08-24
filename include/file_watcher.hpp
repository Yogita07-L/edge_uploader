#pragma once

#include <filesystem>
#include <string>
#include <queue>
#include <chrono>

/* one file the watcher has picked up and is ready to hand off for upload */
struct FileInfo
{
    std::filesystem::path path;   /* full path on disk */
    std::string name;              /* just the filename, used to build the server URL */
    uintmax_t size;                 /* size in bytes, needed later for HEAD comparisons */
    std::chrono::system_clock::time_point detectedAt;   /* when we noticed it, for ordering/logging */
};

/* watches a directory for files renamed into it (IN_MOVED_TO) and hands
   them back one at a time. relies on the producer writing to a temp name
   and renaming into place only once the file is fully written -- this
   class trusts that contract, it doesn't verify completeness itself */
class FileWatcher
{
private:
    std::filesystem::path directory;
    int inotifyFd = -1;
    int watchFd = -1;
    std::queue<FileInfo> pending;   /* holds any files found but not yet returned to the caller */

public:
    explicit FileWatcher(const std::filesystem::path& directory);
    ~FileWatcher();

    /* blocks until a file is available, then returns it */
    FileInfo waitForNextFile();
};