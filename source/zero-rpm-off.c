// Zero RPM Off - switches the "Zero RPM" fan mode off on every AMD graphics card
// that supports it, using AMD's official ADLX interface (the same one AMD Software uses).
//
// Run without arguments: works silently, writes to %LOCALAPPDATA%\ZeroRpmOff\log.txt
// Run with --show:       also shows a window with the result.

#include "SDK/ADLXHelper/Windows/C/ADLXHelper.h"
#include "SDK/Include/IGPUManualFanTuning.h"
#include "SDK/Include/IGPUTuning.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

static char g_report[4096];
static int g_changed = 0;   // cards where Zero RPM was on and got switched off
static int g_errors = 0;    // anything that went wrong
static int g_alreadyOff = 0;

static void Report (const char* fmt, ...)
{
    size_t len = strlen (g_report);
    if (len >= sizeof (g_report) - 2) return;
    va_list args;
    va_start (args, fmt);
    vsnprintf (g_report + len, sizeof (g_report) - len - 2, fmt, args);
    va_end (args);
    strcat (g_report, "\r\n");
}

static void WriteLog (void)
{
    char dir[MAX_PATH], path[MAX_PATH + 16];
    DWORD n = GetEnvironmentVariableA ("LOCALAPPDATA", dir, MAX_PATH - 16);
    if (n == 0 || n >= MAX_PATH - 16) return;
    strcat (dir, "\\ZeroRpmOff");
    CreateDirectoryA (dir, NULL);
    snprintf (path, sizeof (path), "%s\\log.txt", dir);

    // Start the log again once it grows past 256 KB.
    WIN32_FILE_ATTRIBUTE_DATA info;
    const char* mode = "ab";
    if (GetFileAttributesExA (path, GetFileExInfoStandard, &info) && (info.nFileSizeHigh > 0 || info.nFileSizeLow > 256 * 1024))
        mode = "wb";

    FILE* f = fopen (path, mode);
    if (!f) return;
    SYSTEMTIME t;
    GetLocalTime (&t);
    fprintf (f, "[%04d-%02d-%02d %02d:%02d:%02d]\r\n%s\r\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, g_report);
    fclose (f);
}

static void HandleGpu (IADLXGPUTuningServices* tuning, IADLXGPU* gpu, adlx_uint index)
{
    const char* name = NULL;
    if (ADLX_FAILED (gpu->pVtbl->Name (gpu, &name)) || name == NULL)
        name = "Unknown graphics card";

    adlx_bool supported = false;
    ADLX_RESULT res = tuning->pVtbl->IsSupportedManualFanTuning (tuning, gpu, &supported);
    if (ADLX_FAILED (res) || !supported)
    {
        Report ("Card %u (%s): fan tuning is not available on this card, skipped.", index + 1, name);
        return;
    }

    IADLXInterface* ifc = NULL;
    IADLXManualFanTuning* fan = NULL;
    res = tuning->pVtbl->GetManualFanTuning (tuning, gpu, &ifc);
    if (ADLX_FAILED (res) || ifc == NULL)
    {
        Report ("Card %u (%s): could not open fan tuning (code %d).", index + 1, name, (int)res);
        g_errors++;
        return;
    }
    ifc->pVtbl->QueryInterface (ifc, IID_IADLXManualFanTuning (), (void**)&fan);
    if (fan == NULL)
    {
        Report ("Card %u (%s): could not open fan tuning.", index + 1, name);
        g_errors++;
        ifc->pVtbl->Release (ifc);
        return;
    }

    supported = false;
    res = fan->pVtbl->IsSupportedZeroRPM (fan, &supported);
    if (ADLX_FAILED (res) || !supported)
    {
        Report ("Card %u (%s): this card has no Zero RPM setting, skipped.", index + 1, name);
    }
    else
    {
        adlx_bool on = false;
        res = fan->pVtbl->GetZeroRPMState (fan, &on);
        if (ADLX_FAILED (res))
        {
            Report ("Card %u (%s): could not read Zero RPM (code %d).", index + 1, name, (int)res);
            g_errors++;
        }
        else if (!on)
        {
            Report ("Card %u (%s): Zero RPM is already off.", index + 1, name);
            g_alreadyOff++;
        }
        else
        {
            res = fan->pVtbl->SetZeroRPMState (fan, false);
            adlx_bool after = true;
            ADLX_RESULT readRes = fan->pVtbl->GetZeroRPMState (fan, &after);
            if (ADLX_SUCCEEDED (res) && ADLX_SUCCEEDED (readRes) && !after)
            {
                Report ("Card %u (%s): Zero RPM was ON - switched it OFF.", index + 1, name);
                g_changed++;
            }
            else if (res == ADLX_RESET_NEEDED)
            {
                Report ("Card %u (%s): Zero RPM is ON and could not be switched off because automatic tuning is active. "
                        "In AMD Software, set Performance > Tuning to Manual once, then run this again.", index + 1, name);
                g_errors++;
            }
            else
            {
                Report ("Card %u (%s): Zero RPM is ON and could not be switched off (code %d).", index + 1, name, (int)res);
                g_errors++;
            }
        }
    }

    fan->pVtbl->Release (fan);
    ifc->pVtbl->Release (ifc);
}

static void Run (void)
{
    ADLX_RESULT res = ADLXHelper_Initialize ();
    if (ADLX_FAILED (res))
    {
        Report ("Could not talk to the AMD driver (code %d). Is AMD Software: Adrenalin Edition installed and is an AMD graphics card in use?", (int)res);
        g_errors++;
        return;
    }

    IADLXSystem* sys = ADLXHelper_GetSystemServices ();
    IADLXGPUTuningServices* tuning = NULL;
    IADLXGPUList* gpus = NULL;

    res = sys->pVtbl->GetGPUTuningServices (sys, &tuning);
    if (ADLX_FAILED (res) || tuning == NULL)
    {
        Report ("The AMD driver did not give access to tuning settings (code %d).", (int)res);
        g_errors++;
    }
    else
    {
        res = sys->pVtbl->GetGPUs (sys, &gpus);
        if (ADLX_FAILED (res) || gpus == NULL)
        {
            Report ("Could not list AMD graphics cards (code %d).", (int)res);
            g_errors++;
        }
        else
        {
            adlx_uint count = gpus->pVtbl->Size (gpus);
            if (count == 0)
            {
                Report ("No AMD graphics card found.");
                g_errors++;
            }
            for (adlx_uint i = 0; i < count; i++)
            {
                IADLXGPU* gpu = NULL;
                res = gpus->pVtbl->At_GPUList (gpus, i, &gpu);
                if (ADLX_FAILED (res) || gpu == NULL)
                {
                    Report ("Card %u: could not be opened (code %d).", i + 1, (int)res);
                    g_errors++;
                    continue;
                }
                HandleGpu (tuning, gpu, i);
                gpu->pVtbl->Release (gpu);
            }
        }
    }

    if (gpus != NULL) gpus->pVtbl->Release (gpus);
    if (tuning != NULL) tuning->pVtbl->Release (tuning);
    ADLXHelper_Terminate ();
}

int WINAPI WinMain (HINSTANCE inst, HINSTANCE prev, LPSTR cmdLine, int showCmd)
{
    (void)inst; (void)prev; (void)showCmd;
    int show = cmdLine != NULL && strstr (cmdLine, "--show") != NULL;

    Run ();

    // Only write to the log when something happened, so it stays short.
    if (g_changed > 0 || g_errors > 0 || show)
        WriteLog ();

    if (show)
        MessageBoxA (NULL, g_report, "Zero RPM Off",
                     MB_OK | (g_errors > 0 ? MB_ICONWARNING : MB_ICONINFORMATION));

    return g_errors > 0 ? 1 : 0;
}
