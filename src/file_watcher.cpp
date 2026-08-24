#include "file_watcher.hpp"
#include <iostream>
#include <sys/inotify.h>
#include <unistd.h>
#include <stdexcept>

FileWatcher::FileWatcher(const std::filesystem::path& directory)
    :directory(directory)
{
    inotifyFd = inotify_init();

    if (inotifyFd == -1)
    {
        throw std::runtime_error("inotify initialization failed\n");
    }

    /* IN_MOVED_TO fires when a file is renamed INTO this directory --
       matches the producer contract: write to a temp name elsewhere,
       rename in only once fully written */
    watchFd = inotify_add_watch(
        inotifyFd,
        directory.c_str(),
        IN_MOVED_TO
    );

    if (watchFd == -1)
    {
        close(inotifyFd);
        inotifyFd = -1;
        throw std::runtime_error("Failed to add watch on: " + directory.string());
    }

    std::cout << "Watching: " << directory << "\n";
}

FileWatcher::~FileWatcher()
{
    /* mirror image of the constructor -- release what we acquired */
    if (watchFd != -1)
    {
        inotify_rm_watch(inotifyFd, watchFd);
    }

    if (inotifyFd != -1)
    {
        close(inotifyFd);
    }
}

FileInfo FileWatcher::waitForNextFile()
{
    /* keep reading until we actually have something to hand back */
    while (pending.empty())
    {
        char buffer[4096];
        int bytes_read = read(inotifyFd, buffer, sizeof(buffer));

        if (bytes_read == -1)
        {
            throw std::runtime_error("Failed to read inotify events");
        }

        /* one read() can return several events packed back to back,
           so walk the whole buffer, not just the first event */
        int count = 0;
        while (count < bytes_read)
        {
            inotify_event* event = reinterpret_cast<inotify_event*>(&buffer[count]);

            /* only care about files fully renamed in, and only if there's a name */
            if ((event->mask & IN_MOVED_TO) && event->len > 0)
            {
                std::filesystem::path fullPath = directory / event->name;

                FileInfo info;
                info.path = fullPath;
                info.name = event->name;
                info.size = std::filesystem::file_size(fullPath);
                info.detectedAt = std::chrono::system_clock::now();

                pending.push(info);
            }

            /* jump to the next event -- header size plus this event's name length,
               since each event's filename is a different length */
            count += sizeof(struct inotify_event) + event->len;
        }
        /* if nothing valid landed in pending this round, loop and read again */
    }

    FileInfo info = pending.front();
    pending.pop();
    return info;
}