#include "options.h"
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int user_path(char *path, unsigned size, const char *name)
{
#ifdef _WIN32
    const char *home = getenv("USERPROFILE");
#else
    const char *home = getenv("HOME");
#endif
    if (!home || !*home)
        return 0;
    int length = snprintf(path, size, "%s/%s", home, name);
    return length >= 0 && (unsigned)length < size;
}

static char *trim(char *s)
{
    while (isspace((unsigned char)*s))
        s++;
    size_t n = strlen(s);
    while (n && isspace((unsigned char)s[n - 1]))
        s[--n] = '\0';
    return s;
}

static int read_config(const char *path, int optional, options_t *o)
{
    FILE *f = fopen(path, "r");
    if (!f) {
        if (optional && errno == ENOENT)
            return 1;
        perror(path);
        return 0;
    }
    struct { const char *key; int *field; } fields[] = {
        {"system", &o->system}, {"cpu", &o->cpu}, {"gpu", &o->gpu},
        {"memory", &o->memory}, {"storage", &o->storage}, {"pods", &o->pods}
    };
    char line[512];
    unsigned number = 0;
    while (fgets(line, sizeof(line), f)) {
        number++;
        if (!strchr(line, '\n') && !feof(f))
            goto invalid;
        char *key = trim(line);
        if (!*key || *key == '#')
            continue;
        char *value = strchr(key, '=');
        if (!value)
            goto invalid;
        *value++ = '\0';
        key = trim(key);
        value = trim(value);
        int enabled = strcmp(value, "true") == 0;
        if (!enabled && strcmp(value, "false") != 0)
            goto invalid;
        size_t i = 0;
        while (i < sizeof(fields)/sizeof(fields[0]) && strcmp(key, fields[i].key))
            i++;
        if (i == sizeof(fields)/sizeof(fields[0]))
            goto invalid;
        *fields[i].field = enabled;
    }
    int ok = !ferror(f);
    if (!ok)
        perror(path);
    fclose(f);
    return ok;
invalid:
    fprintf(stderr, "%s:%u: invalid configuration line\n", path, number);
    fclose(f);
    return 0;
}

int parse_options(int argc, char **argv, options_t *o)
{
    const char *config = NULL;
    int pods = 0;
    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (!strcmp(arg, "-h") || !strcmp(arg, "--help")) {
            puts("Usage: fetchit [options]\n"
                 "  -h, --help         Show this help\n"
                 "  -c, --cache        Save and display a fresh snapshot\n"
                 "  -r, --cached       Display the last saved snapshot\n"
                 "  -f, --config FILE  Read settings from FILE (default: ~/.fetchitrc)\n"
                 "  -p, --pods         Include Linux kubelet pod mounts");
            return 0;
        } else if (!strcmp(arg, "-c") || !strcmp(arg, "--cache"))
            o->save = 1;
        else if (!strcmp(arg, "-r") || !strcmp(arg, "--cached"))
            o->replay = 1;
        else if (!strcmp(arg, "-p") || !strcmp(arg, "--pods"))
            pods = 1;
        else if ((!strcmp(arg, "-f") || !strcmp(arg, "--config")) && i + 1 < argc)
            config = argv[++i];
        else {
            fprintf(stderr, "Invalid or incomplete option: %s. Try --help.\n", arg);
            return -1;
        }
    }
    if (o->replay && (o->save || pods || config)) {
        fputs("--cached displays a saved snapshot and takes no output options.\n", stderr);
        return -1;
    }
    char path[4096];
    if (!o->replay && (config || user_path(path, sizeof(path), ".fetchitrc")) &&
        !read_config(config ? config : path, !config, o))
        return -1;
    if (pods)
        o->pods = 1;
    return 1;
}
