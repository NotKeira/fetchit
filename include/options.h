#ifndef FETCHIT_OPTIONS_H
#define FETCHIT_OPTIONS_H

typedef struct {
    int system, cpu, gpu, memory, storage, pods;
    int save, replay;
} options_t;

int parse_options(int argc, char **argv, options_t *options);
int user_path(char *path, unsigned size, const char *name);

#endif
