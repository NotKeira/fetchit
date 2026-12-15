/**
 * gpu.c - GPU Information Collection
 *
 * Retrieves graphics card information.
 */

#include "gpu.h"
#include "types.h"
#include "utils.h"

#ifdef _WIN32
#include <windows.h>
#include <dxgi.h>

#pragma comment(lib, "DXGI.lib")
#pragma comment(lib, "windowscodecs.lib")
#else
#include <stdio.h>
#include <string.h>
#include <glob.h>
#endif

/**
 * collect_gpu_info - Gather GPU information
 *
 * On Windows, it attempts to identify the GPU driver by creating a DXGI factory
 * and retrieving its first adapter's description.
 *
 * On Linux, it reads the first available DRM driver from sysfs.
 *
 * The function populates g_system_info.gpu.model with the driver
 * name if found, otherwise leaves it empty.
 */
void collect_gpu_info(void)
{
#ifdef _WIN32
    IDXGIFactory* factory = NULL;

    if (SUCCEEDED(CreateDXGIFactory(&IID_IDXGIFactory, (void**)&factory))) {
        IDXGIAdapter* adapter;

        if (SUCCEEDED(factory->lpVtbl->EnumAdapters(factory, 0, &adapter))) {
            DXGI_ADAPTER_DESC adapter_desc;

            adapter->lpVtbl->GetDesc(adapter, &adapter_desc);

            WideCharToMultiByte(CP_UTF8, 0, adapter_desc.Description, -1, g_system_info.gpu.model, ARRAYSIZE(g_system_info.gpu.model), NULL, NULL);

            adapter->lpVtbl->Release(adapter);
        }

        factory->lpVtbl->Release(factory);
    }
#else
    glob_t cards = {0};

    if (glob("/sys/class/drm/card[0-9]*/device/uevent", GLOB_NOSORT, NULL, &cards) == 0)
    {
        for (size_t i = 0; i < cards.gl_pathc; i++)
        {
            FILE *fp = fopen(cards.gl_pathv[i], "r");
            if (!fp)
                continue;

            char line[256];
            while (fgets(line, sizeof(line), fp))
            {
                if (strncmp(line, "DRIVER=", 7) == 0)
                {
                    char *driver = line + 7;
                    driver[strcspn(driver, "\n")] = '\0';
                    snprintf(g_system_info.gpu.model, sizeof(g_system_info.gpu.model),
                             "GPU Driver: %s", driver);
                    break;
                }
            }
            fclose(fp);
            if (g_system_info.gpu.model[0])
                break;
        }
    }
    globfree(&cards);
#endif
}

/**
 * gpu_info - Display formatted GPU information
 *
 * Prints GPU driver information if available. Omits output
 * if no GPU information was collected.
 */
void gpu_info(void)
{
    if (g_system_info.gpu.model[0] != '\0')
    {
        format_row("GPU", g_system_info.gpu.model);
    }
}