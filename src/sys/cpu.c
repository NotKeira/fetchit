/**
 * cpu.c - CPU Information Collection
 *
 * Retrieves processor information including model name, core count, and operating frequency.
 */

#include "cpu.h"
#include "types.h"
#include "utils.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <powerbase.h>

#pragma warning(push)
#pragma warning(disable: 4005)

#include <ntstatus.h>

#pragma warning(pop)

#pragma comment(lib, "PowrProf.lib")
#pragma comment(lib, "Advapi32.lib")

typedef struct _PROCESSOR_POWER_INFORMATION {
    ULONG Number;
    ULONG MaxMhz;
    ULONG CurrentMhz;
    ULONG MhzLimit;
    ULONG MaxIdleState;
    ULONG CurrentIdleState;
} PROCESSOR_POWER_INFORMATION, *PPROCESSOR_POWER_INFORMATION;
#else
#include <unistd.h>
#include <limits.h>
#include <glob.h>

static int count_online_cores(int threads)
{
    glob_t paths = {0};
    int cores = 0;
    int seen = 0;
    if (glob("/sys/devices/system/cpu/cpu[0-9]*/topology/thread_siblings_list",
             GLOB_NOSORT, NULL, &paths) == 0)
    {
        for (size_t i = 0; i < paths.gl_pathc; i++)
        {
            const char *path = paths.gl_pathv[i];
            FILE *fp = fopen(path, "r");
            if (!fp)
                continue;

            int first, cpu;
            if (fscanf(fp, "%d", &first) == 1 &&
                sscanf(path, "/sys/devices/system/cpu/cpu%d/", &cpu) == 1)
            {
                seen++;
                if (cpu == first)
                    cores++;
            }
            fclose(fp);
        }
    }
    globfree(&paths);
    return seen == threads ? cores : 0;
}
#endif

/**
 * get_cpu_frequency - Determine CPU operating frequency
 *
 * On Windows, it attempts to read the CPU frequency by calling NT power processor information
 * falling back to the registry if unable to.
 *
 * On Linux, it attempts to read the CPU frequency from sysfs (most reliable method),
 * falling back to /proc/cpuinfo if sysfs data is unavailable.
 *
 * Return: CPU frequency in MHz, or 0.0 if unable to determine
 */
static double get_cpu_frequency(void)
{
    double freq = 0.0;

#ifdef _WIN32
    PROCESSOR_POWER_INFORMATION processor_power_info;

    if (CallNtPowerInformation(ProcessorInformation, NULL, 0, &processor_power_info, sizeof(PROCESSOR_POWER_INFORMATION)) == STATUS_SUCCESS) {
        freq = (double)processor_power_info.CurrentMhz;
    } else {
        DWORD approximate_cpu_mhz;
        DWORD approximate_cpu_mhz_size = sizeof(DWORD);

        if (RegGetValueA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "~MHz", RRF_RT_DWORD, NULL, (LPDWORD)&approximate_cpu_mhz, &approximate_cpu_mhz_size) == ERROR_SUCCESS) {
            freq = (double)approximate_cpu_mhz;
        }
    }
#else
    /* Primary method: read max frequency from sysfs */
    FILE *fp = fopen("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq", "r");
    if (fp)
    {
        unsigned long khz;
        if (fscanf(fp, "%lu", &khz) == 1)
        {
            freq = khz / 1000.0; /* Convert kHz to MHz */
        }
        fclose(fp);
        if (freq > 0.0)
            return freq;
    }

    /* Fallback: parse /proc/cpuinfo for current frequency */
    fp = fopen("/proc/cpuinfo", "r");
    if (fp)
    {
        char line[256];
        while (fgets(line, sizeof(line), fp))
        {
            if (strncmp(line, "cpu MHz\t\t:", 11) == 0)
            {
                freq = atof(line + 11);
                if (freq > 0.0)
                    break;
            }
        }
        fclose(fp);
    }
#endif

    return freq;
}

/**
 * collect_cpu_info - Gather CPU information
 *
 * On Windows, it retrieves relevant CPU information from the registry and other win32 APIs.
 *
 * On Linux, use the online processor count and read the model from /proc/cpuinfo.
 */
void collect_cpu_info(void)
{
    int cores = 0;

#ifdef _WIN32
    g_system_info.cpu.threads = (int)GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    DWORD cpu_model_buffer_size = 256;

    RegGetValueA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString", RRF_RT_REG_SZ, NULL, (PVOID)g_system_info.cpu.model, &cpu_model_buffer_size);

    DWORD processor_info_buffer_size = 0;

    if (GetLogicalProcessorInformationEx(RelationProcessorCore, NULL, &processor_info_buffer_size) == FALSE && GetLastError() != ERROR_INSUFFICIENT_BUFFER) {
        return;
    }

    PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX processor_info = (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)malloc(processor_info_buffer_size);

    if (processor_info != NULL) {
        if (GetLogicalProcessorInformationEx(RelationProcessorCore, processor_info, &processor_info_buffer_size) == TRUE) {
            char* ptr = (char*)processor_info;
            char* end = ptr + processor_info_buffer_size;

            while (ptr < end) {
                PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX current_processor_info = (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)ptr;

                if (current_processor_info->Relationship == RelationProcessorCore) {
                    cores++;
                }

                ptr += current_processor_info->Size;
            }
        }

        free(processor_info);
    }
#else
    long online = sysconf(_SC_NPROCESSORS_ONLN);
    int has_count = online > 0 && online <= INT_MAX;
    if (has_count)
        g_system_info.cpu.threads = (int)online;

    FILE *fp = fopen("/proc/cpuinfo", "r");
    if (!fp)
        return;

    char line[256];
    int model_found = 0;

    while (fgets(line, sizeof(line), fp))
    {
        /* Extract CPU model name from first occurrence */
        if (!model_found && strncmp(line, "model name\t:", 12) == 0)
        {
            char *model = line + 13; /* Skip "model name\t: " */

            /* Trim leading whitespace */
            while (*model == ' ')
                model++;

            /* Remove trailing newline */
            size_t len = strlen(model);
            if (len > 0 && model[len - 1] == '\n')
                model[len - 1] = '\0';

            strncpy(g_system_info.cpu.model, model, sizeof(g_system_info.cpu.model) - 1);
            if (has_count)
                break;
            model_found = 1;
        }
        /* Count logical processors */
        else if (!has_count && strncmp(line, "processor\t:", 11) == 0)
        {
            g_system_info.cpu.threads++;
        }
    }

    fclose(fp);
    cores = count_online_cores(g_system_info.cpu.threads);
#endif

    g_system_info.cpu.cores = cores;
    g_system_info.cpu.freq_mhz = get_cpu_frequency();
}

/**
 * cpu_info - Display formatted CPU information
 *
 * Prints the CPU model, core count, and frequency in a
 * human-readable format.
 */
void cpu_info(void)
{
    char cpu_info[512];
    char cores[32] = "";
    char threads[32] = "";
    if (g_system_info.cpu.cores > 0)
        snprintf(cores, sizeof(cores), "%d core%s", g_system_info.cpu.cores,
                 g_system_info.cpu.cores == 1 ? "" : "s");
    if (g_system_info.cpu.threads > 0)
        snprintf(threads, sizeof(threads), "%d thread%s", g_system_info.cpu.threads,
                 g_system_info.cpu.threads == 1 ? "" : "s");

    snprintf(cpu_info, sizeof(cpu_info), "%s (%s%s%s%s%.0f MHz)",
             g_system_info.cpu.model, cores, cores[0] && threads[0] ? ", " : "",
             threads, cores[0] || threads[0] ? " @ " : "",
             g_system_info.cpu.freq_mhz);

    format_row("CPU", cpu_info);
}