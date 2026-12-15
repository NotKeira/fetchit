/**
 * FetchIt - System Information Display Tool
 *
 * Main entry point for the system information fetching utility.
 * Collects and displays hardware and software information in a
 * formatted output.
 */

#include <stdio.h>
#include "options.h"
#include "snapshot.h"
#include "utils.h"
#include "types.h"
#include "version.h"
#include "system.h"
#include "memory.h"
#include "cpu.h"
#include "gpu.h"
#include "storage.h"

/* Global system information structure */
system_info_t g_system_info;

static void display(const options_t *o)
{
    print_title("==== FetchIt v" FETCHIT_VERSION " ====\n");
    if (o->system) {
        collect_system_info();
        format_row("Hostname", g_system_info.system.hostname);
        format_row("OS", g_system_info.system.os);
        format_row("Kernel", g_system_info.system.kernel);
        format_row("Architecture", g_system_info.system.arch);
        char packages[32];
        if (g_system_info.system.package_count < 0)
            snprintf(packages, sizeof(packages), "Unavailable");
        else
            snprintf(packages, sizeof(packages), "%d", g_system_info.system.package_count);
        format_row("Packages", packages);
    }
    if (o->cpu) { collect_cpu_info(); cpu_info(); }
    if (o->gpu) { collect_gpu_info(); gpu_info(); }
    if (o->memory) { collect_memory_info(); memory_info(); }
    if (o->storage) { collect_storage_info(o->pods); storage_info(); }
}

int main(int argc, char **argv)
{
    options_t options = {1, 1, 1, 1, 1, 0, 0, 0};
    int parsed = parse_options(argc, argv, &options);
    if (parsed <= 0)
        return parsed < 0;
    prepare();
    if (options.replay)
        return !replay_snapshot();
    if (options.save && !begin_snapshot())
        return 1;
    display(&options);
    return options.save ? !finish_snapshot() : ferror(stdout) != 0;
}
