#include "snapshot.h"
#include "options.h"
#include <stdlib.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

static FILE *snapshot;
static char target[4096], temporary[4128];

FILE *report_stream(void)
{
    return snapshot ? snapshot : stdout;
}

static int cache_path(void)
{
    if (user_path(target, sizeof(target), ".fetchit-cache"))
        return 1;
    fputs("Cannot locate the user cache directory.\n", stderr);
    return 0;
}

static int display_file(FILE *file)
{
    char buffer[8192];
    size_t size;
    while ((size = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        if (fwrite(buffer, 1, size, stdout) != size)
            return 0;
    }
    return !ferror(file) && fflush(stdout) == 0;
}

int replay_snapshot(void)
{
    if (!cache_path())
        return 0;
    FILE *file = fopen(target, "r");
    if (!file) {
        perror(target);
        return 0;
    }
    int ok = display_file(file);
    fclose(file);
    return ok;
}

int begin_snapshot(void)
{
    if (!cache_path())
        return 0;
#ifdef _WIN32
    snprintf(temporary, sizeof(temporary), "%s.%lu.tmp", target, GetCurrentProcessId());
    snapshot = fopen(temporary, "w+x");
#else
    snprintf(temporary, sizeof(temporary), "%s.XXXXXX", target);
    int fd = mkstemp(temporary);
    if (fd >= 0) {
        snapshot = fdopen(fd, "w+");
        if (!snapshot) {
            close(fd);
            remove(temporary);
        }
    }
#endif
    if (!snapshot)
        perror("Creating snapshot");
    return snapshot != NULL;
}

int finish_snapshot(void)
{
    int ok = !ferror(snapshot) && fflush(snapshot) == 0 &&
             fseek(snapshot, 0, SEEK_SET) == 0 && display_file(snapshot);
    if (fclose(snapshot))
        ok = 0;
    snapshot = NULL;
    if (ok) {
#ifdef _WIN32
        ok = MoveFileExA(temporary, target, MOVEFILE_REPLACE_EXISTING) != 0;
#else
        ok = rename(temporary, target) == 0;
#endif
    }
    if (!ok) {
        fputs("Could not save snapshot.\n", stderr);
        remove(temporary);
    }
    return ok;
}
