/* Checks that a display which connects after the Wine session started still
 * gets Retina mode. Needs RetinaMode=y before the session starts.
 *
 * winemac.drv keeps each display's starting mode in a volatile registry key.
 * Removing the entries and sending the driver's own display-change call leaves
 * the session as it is when a new display has just connected; the real display
 * mode is never touched. */
#include <windows.h>
#include <stdio.h>

#define CALL_DISPLAY_MODE_CHANGED 6 /* NtUserCallNoParam_DisplayModeChanged, wine/include/ntuser.h */

static const char initial_modes[] = "Software\\Wine\\Mac Driver\\Initial Display Mode";

static int count_entries( HKEY key )
{
    DWORD count = 0;
    RegQueryInfoKeyA( key, NULL, NULL, NULL, &count, NULL, NULL, NULL, NULL, NULL, NULL, NULL );
    return count;
}

int main(void)
{
    ULONG_PTR (WINAPI *pNtUserCallNoParam)(ULONG);
    DEVMODEA before = { .dmSize = sizeof(before) }, after = { .dmSize = sizeof(after) };
    char name[64];
    HKEY key;
    BOOL ok;

    pNtUserCallNoParam = (void *)GetProcAddress( LoadLibraryA( "win32u.dll" ), "NtUserCallNoParam" );
    SetProcessDPIAware();
    GetDesktopWindow();
    if (!pNtUserCallNoParam || !EnumDisplaySettingsA( NULL, ENUM_CURRENT_SETTINGS, &before ) ||
        RegOpenKeyExA( HKEY_LOCAL_MACHINE, initial_modes, 0, KEY_ALL_ACCESS, &key ) || !count_entries( key ))
    {
        printf( "DISPLAYS FAIL: setup\n" );
        return 1;
    }

    while (!RegEnumKeyA( key, 0, name, sizeof(name) ))
        if (RegDeleteKeyA( key, name )) { printf( "DISPLAYS FAIL: delete %s\n", name ); return 1; }

    pNtUserCallNoParam( CALL_DISPLAY_MODE_CHANGED );
    EnumDisplaySettingsA( NULL, ENUM_CURRENT_SETTINGS, &after );

    ok = count_entries( key ) > 0 && before.dmPelsWidth == after.dmPelsWidth &&
         before.dmPelsHeight == after.dmPelsHeight;
    printf( "DISPLAYS %s: %lux%lu before, %lux%lu after the display change, %d recorded\n",
            ok ? "PASS" : "FAIL", before.dmPelsWidth, before.dmPelsHeight,
            after.dmPelsWidth, after.dmPelsHeight, count_entries( key ) );
    RegCloseKey( key );
    return !ok;
}
