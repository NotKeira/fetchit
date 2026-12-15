#ifndef STORAGE_H
#define STORAGE_H

enum { PODS_HIDDEN, PODS_SUMMARY, PODS_DETAIL };

void collect_storage_info(int include_pods);
void storage_info(void);

#endif // STORAGE_H
