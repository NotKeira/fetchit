#include "options.h"
#include "version.h"
#include "storage.h"
#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif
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

static const char default_config[] =
    "system=true\ncpu=true\ngpu=true\nmemory=true\nstorage=true\npods=false\n";

static int edit_config(const char *path)
{
    FILE *f = fopen(path, "wx");
    if (f) {
        int ok = fputs(default_config, f) >= 0;
        if (fclose(f) != 0 || !ok) {
            perror(path);
            return -1;
        }
    } else if (errno != EEXIST) {
        perror(path);
        return -1;
    }
    const char *editors[] = {"vim", "nano", NULL};
    for (int i = 0; editors[i]; i++) {
#ifdef _WIN32
        char quoted[4100];
        snprintf(quoted, sizeof(quoted), "\"%s\"", path);
        intptr_t result = _spawnlp(_P_WAIT, editors[i], editors[i], "--", quoted, NULL);
        if (result != -1)
            return result == 0 ? 0 : -1;
#else
        execlp(editors[i], editors[i], "--", path, (char *)NULL);
#endif
        if (errno != ENOENT && errno != EACCES) {
            perror(editors[i]);
            return -1;
        }
    }
    fputs("Install vim or nano to edit the configuration.\n", stderr);
    return -1;
}

static int config_command(const char *action, options_t *options)
{
    char path[4096];
    if (!user_path(path, sizeof(path), ".fetchitrc")) {
        fputs("Cannot locate the user configuration file.\n", stderr);
        return -1;
    }
    if (!strcmp(action, "--edit"))
        return edit_config(path);
    if (!strcmp(action, "--path"))
        return puts(path) < 0 ? -1 : 0;
    if (!strcmp(action, "--check")) {
        if (!read_config(path, 1, options))
            return -1;
        return puts("Configuration OK") < 0 ? -1 : 0;
    }
    if (!strcmp(action, "--read")) {
        FILE *f = fopen(path, "rb");
        if (!f) {
            if (errno == ENOENT)
                return fputs(default_config, stdout) < 0 ? -1 : 0;
            perror(path);
            return -1;
        }
        int ch;
        while ((ch = fgetc(f)) != EOF && putchar(ch) != EOF) {}
        int ok = !ferror(f) && !ferror(stdout);
        fclose(f);
        return ok ? 0 : -1;
    }
    fputs("Usage: fetchit config [--edit|--read|--check|--path]\n", stderr);
    return -1;
}

int parse_options(int argc, char **argv, options_t *o)
{
    if (argc == 2 && (!strcmp(argv[1], "-V") || !strcmp(argv[1], "--version"))) {
        puts("FetchIt v" FETCHIT_VERSION);
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "--config"))
        return config_command("--edit", o);
    if (argc >= 2 && !strcmp(argv[1], "config")) {
        if (argc <= 3)
            return config_command(argc == 2 ? "--edit" : argv[2], o);
        fputs("Expected one config action. Try --help.\n", stderr);
        return -1;
    }
    if (argc >= 2 && !strcmp(argv[1], "cache")) {
        if (argc == 3 && !strcmp(argv[2], "--read")) {
            o->replay = 1;
            return 1;
        }
        if (argc == 3 && !strcmp(argv[2], "--path")) {
            char path[4096];
            if (user_path(path, sizeof(path), ".fetchit-cache"))
                return puts(path) < 0 ? -1 : 0;
            fputs("Cannot locate the user cache directory.\n", stderr);
            return -1;
        }
        fputs("Usage: fetchit cache --read|--path\n", stderr);
        return -1;
    }
    const char *config = NULL;
    int pods = 0;
    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (!strcmp(arg, "-h") || !strcmp(arg, "--help")) {
            puts("Usage: fetchit [options]\n"
                 "  -h, --help         Show this help\n"
                 "  -V, --version      Print the build version\n"
                 "      --config       Edit the default config with vim or nano\n"
                 "  -c, --cache        Save and display a fresh snapshot\n"
                 "  -r, --cached       Display the last saved snapshot\n"
                 "  -f, --config FILE  Read settings from FILE (default: ~/.fetchitrc)\n"
                 "  -p, --pods         Summarise Linux kubelet pod mounts\n"
                 "      --pod-mounts   List individual kubelet storage mounts\n"
                 "  config [--edit|--read|--check|--path]\n"
                 "  cache --read|--path");
            return 0;
        } else if (!strcmp(arg, "-c") || !strcmp(arg, "--cache"))
            o->save = 1;
        else if (!strcmp(arg, "-r") || !strcmp(arg, "--cached"))
            o->replay = 1;
        else if (!strcmp(arg, "-p") || !strcmp(arg, "--pods"))
            pods = PODS_SUMMARY;
        else if (!strcmp(arg, "--pod-mounts"))
            pods = PODS_DETAIL;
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
        o->pods = pods;
    return 1;
}
