#ifndef FETCHIT_SNAPSHOT_H
#define FETCHIT_SNAPSHOT_H

#include <stdio.h>

FILE *report_stream(void);
int begin_snapshot(void);
int finish_snapshot(void);
int replay_snapshot(void);

#endif
